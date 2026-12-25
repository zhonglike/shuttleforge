// Shuttleforge M8-M11 advance, twenty-ninth cut
// (2026-12-26, based on advance28). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: dry batch + rotating spot-check encode --
//      run_vbv_dry_batch_rotate_encode() first replays
//      the advance28 four-category dry batch (no
//      encode/render there), then selects ONE
//      category by rotation_index % 4 (fixed order
//      synthetic_static / camera_motion / beach_v17 /
//      camera_fresh_rerender; index 0 is the cheapest,
//      synthetic_static) and judges one encode
//      observation for exactly that category: strict
//      VBV profile (bitrate/maxrate/bufsize, bound =
//      maxrate+bufsize), measured worst sliding-1s
//      window vs cap, PSNR vs floor, held =
//      window<=cap && psnr>=floor (a measured miss is
//      a held=false verdict, not a refusal; illegal
//      shape is a named refusal). guarantees_window_
//      cap must agree both with the VBV bound and
//      with the dry category summary -- the false
//      categories (camera_motion,
//      camera_fresh_rerender) are written out
//      explicitly and never upgraded. Frame source
//      disclosure is required verbatim (must name
//      itself derived/synthetic; an undisclosed
//      source refuses). real_encode is explicit:
//      true requires an ffmpeg/libx264 encoder name,
//      false requires encoder=observation_replay, so
//      a replay can never pose as a real encode (the
//      demo runs the real ffmpeg encode; the unit
//      test replays an observation and says so).
//      Legacy red 3031632 stays retained held=false
//      on every result, refusals included. Hardware
//      encode / real GPU NOT_VERIFIED.
//
//  M10+: audit cross-check full chain --
//      run_av_offset_svg_batch_audit_cross_check_
//      chain() runs the whole chain over one output
//      directory: batch export (+ index JSON on disk
//      byte-identical to the export report) ->
//      verify_clean -> document tamper ->
//      verify_refused (named HASH_MISMATCH) ->
//      tamper localization (exactly one mismatched
//      document, named) -> document restore ->
//      verify_restored -> audit JSON (advance27) ->
//      audit x index cross-check (advance28) ->
//      fresh re-verify of the directory on disk,
//      whose hash/documents/total must agree with
//      the restored verification and the cross-check
//      rows. (Audit JSON and cross-check necessarily
//      come after localization: the audit describes
//      the tamper.) Any stage outside its expected
//      named outcome refuses by name naming the
//      stage, with lines empty. Pure file/data; real
//      vsync/GPU/audio NOT_VERIFIED.
//
//  AICL+: expanded-marker poll sequence --
//      build_aicl_expanded_marker_poll_sequence()
//      renders one advance28 expanded-marker panel
//      text per poll/key step (caller-labelled, e.g.
//      healthy -> broken -> Enter-expanded ->
//      healed-pruned) and asserts each step's
//      marker sequence ([v]/[>] per row, panel
//      order, concatenated) and expanded id set
//      against the caller's expectation; a mismatch,
//      duplicate label, refused snapshot or widened
//      AiPolicy claim refuses by name naming the
//      step, with no partial sequence. The demo
//      drives it from real .aicl files through the
//      real poll/toggle path. AiPolicy is never
//      widened, A3 online channel still
//      unauthorized (a3_online_authorized=false),
//      not done, no GUI.
//
//  M11+: dual text over a thread batch --
//      render_import_batch_dual_text_thread_batch()
//      takes the workers=1 and workers=4 progress
//      reports of one toy batch (the demo produces
//      them with the real std::thread pool), renders
//      the advance27 deterministic report and the
//      advance28 full|deterministic dual text, and
//      cross-checks canonical_hash equality across
//      the two worker counts plus per-run
//      deterministic hashes. Differing runs render
//      deterministic=false / canonical_equal=false,
//      never softened; a nonzero formal count or a
//      worker set other than {1,4} refuses by name
//      with no text, and the dual footer last line
//      carries formal_assets_present=0. Pure text
//      over caller reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance28.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Dry batch + rotating spot-check encode observation.
inline constexpr std::int64_t kVbvRotateWindowCapBps =
    3'000'000;

// Fixed rotation order; "" for a negative index.
inline std::string vbv_rotate_category(
    std::int64_t rotation_index) {
  if (rotation_index < 0) return "";
  static const char* kOrder[4] = {
      "synthetic_static", "camera_motion", "beach_v17",
      kVbvFreshCameraCategory};
  return kOrder[rotation_index % 4];
}

struct VbvRotateEncodeObservation {
  std::string category;  // must be the rotated category
  // Verbatim frame provenance; must disclose itself
  // as derived/synthetic (never an implied capture).
  std::string frame_source;
  // Explicit: true only for a real ffmpeg encode run
  // by the caller; false = observation replay.
  bool real_encode = false;
  std::string encoder;  // ffmpeg...libx264 / replay
  std::int64_t bitrate_bps = 0;
  std::int64_t maxrate_bps = 0;
  std::int64_t bufsize_bits = 0;
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  std::int64_t measured_window_bps = 0;  // worst 1s
  std::int64_t measured_avg_bps = 0;
  double measured_psnr_db = 0.0;
  double psnr_floor_db = 30.0;
  std::int64_t frames = 0;
  std::int64_t width = 0;
  std::int64_t height = 0;
  std::int64_t fps = 0;
  bool guarantees_window_cap = false;
};

struct VbvDryBatchRotateEncode {
  std::string error;  // "" when judged (held or not)
  VbvFourCategoryDryBatch dry;
  std::int64_t rotation_index = -1;
  std::string selected_category;
  bool real_encode = false;
  std::int64_t encode_runs = 0;  // 1 iff real_encode
  std::int64_t render_runs = 0;  // never renders here
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  bool held = false;
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = 0;  // maxrate + bufsize
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Dry batch first, then judge one spot-check encode
// observation for the rotated category. See the cut
// header for exactly what is refused vs judged.
inline VbvDryBatchRotateEncode
run_vbv_dry_batch_rotate_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    std::int64_t rotation_index,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvDryBatchRotateEncode out;
  out.rotation_index = rotation_index;
  out.real_encode = obs.real_encode;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.dry = VbvFourCategoryDryBatch{};
    out.selected_category.clear();
    out.encode_runs = 0;
    out.render_runs = 0;
    out.window_within_cap = false;
    out.psnr_above_floor = false;
    out.held = false;
    out.guarantees_window_cap = false;
    out.vbv_bound_bps = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M9_DRY_BATCH_ROTATE_ENCODE_";
  const std::string selected =
      vbv_rotate_category(rotation_index);
  if (selected.empty())
    return refuse(prefix + "ROTATION_INDEX_INVALID:index=" +
                  std::to_string(rotation_index) +
                  ":expected>=0");
  VbvFourCategoryDryBatch dry =
      run_vbv_four_category_dry_batch(dry_inputs);
  if (!dry.ok())
    return refuse(prefix + "DRY_BATCH_REFUSED:" + dry.error);
  if (!dry.passed || dry.encode_runs != 0 ||
      dry.render_runs != 0 || !dry.dry_run)
    return refuse(prefix + "DRY_BATCH_SHAPE:passed=" +
                  bool_name(dry.passed) +
                  ":dry_encode_runs=" +
                  std::to_string(dry.encode_runs));
  if (dry.legacy_failure_window_bps != 3'031'632 ||
      dry.legacy_held || !dry.legacy_retained)
    return refuse(prefix + "LEGACY_DRIFT:legacy_failure_"
                           "window_bps=" +
                  std::to_string(
                      dry.legacy_failure_window_bps) +
                  ":expected=3031632/false/true");

  if (obs.category != selected)
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=" +
                  std::to_string(rotation_index) +
                  ":selected=" + selected +
                  ":observation=" + obs.category);
  if (obs.frame_source.empty() ||
      obs.frame_source.size() > 200 ||
      advance22_detail::has_control_char(obs.frame_source) ||
      obs.frame_source.find(' ') != std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_INVALID:frame_"
                           "source=" +
                  obs.frame_source);
  if (obs.frame_source.find("derived") ==
          std::string::npos &&
      obs.frame_source.find("synthetic") ==
          std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  obs.frame_source +
                  ":must name itself derived/synthetic");
  if (obs.real_encode) {
    if (obs.encoder.find("ffmpeg") == std::string::npos ||
        obs.encoder.find("libx264") == std::string::npos ||
        advance22_detail::has_control_char(obs.encoder))
      return refuse(prefix + "ENCODER_UNEXPECTED:real_"
                             "encode=true:encoder=" +
                    obs.encoder +
                    ":expected=ffmpeg+libx264");
  } else if (obs.encoder != "observation_replay") {
    return refuse(prefix + "ENCODER_UNEXPECTED:real_"
                           "encode=false:encoder=" +
                  obs.encoder +
                  ":expected=observation_replay");
  }
  if (obs.bitrate_bps <= 0 || obs.maxrate_bps <= 0 ||
      obs.bufsize_bits <= 0 || obs.window_cap_bps <= 0 ||
      obs.maxrate_bps < obs.bitrate_bps)
    return refuse(prefix + "VBV_PROFILE_INVALID:bitrate=" +
                  std::to_string(obs.bitrate_bps) +
                  ":maxrate=" +
                  std::to_string(obs.maxrate_bps) +
                  ":bufsize=" +
                  std::to_string(obs.bufsize_bits) +
                  ":cap=" +
                  std::to_string(obs.window_cap_bps));
  if (obs.measured_window_bps <= 0 ||
      obs.measured_avg_bps <= 0 || obs.frames < 24 ||
      obs.width <= 0 || obs.height <= 0 ||
      obs.width % 2 != 0 || obs.height % 2 != 0 ||
      obs.fps <= 0 || obs.fps > 60)
    return refuse(prefix + "OBSERVATION_INVALID:window=" +
                  std::to_string(obs.measured_window_bps) +
                  ":avg=" +
                  std::to_string(obs.measured_avg_bps) +
                  ":frames=" + std::to_string(obs.frames) +
                  ":size=" + std::to_string(obs.width) + "x" +
                  std::to_string(obs.height) +
                  ":fps=" + std::to_string(obs.fps));
  if (!std::isfinite(obs.measured_psnr_db) ||
      !std::isfinite(obs.psnr_floor_db) ||
      obs.measured_psnr_db <= 0.0 ||
      obs.measured_psnr_db > 80.0 ||
      obs.psnr_floor_db <= 0.0 || obs.psnr_floor_db > 60.0)
    return refuse(prefix + "PSNR_INVALID:measured_psnr_db=" +
                  fmt_fixed(obs.measured_psnr_db, 2) +
                  ":psnr_floor_db=" +
                  fmt_fixed(obs.psnr_floor_db, 2));

  const std::int64_t bound =
      obs.maxrate_bps + obs.bufsize_bits;
  const bool bound_guarantees = bound <= obs.window_cap_bps;
  if (obs.guarantees_window_cap != bound_guarantees)
    return refuse(prefix + "GUARANTEES_MISMATCH:category=" +
                  selected + ":guarantees_window_cap=" +
                  bool_name(obs.guarantees_window_cap) +
                  ":vbv_bound_bps=" + std::to_string(bound) +
                  ":window_cap_bps=" +
                  std::to_string(obs.window_cap_bps) +
                  ":bound_guarantees=" +
                  bool_name(bound_guarantees));
  // The dry summary is the category's guarantee
  // record: a spot-check profile may not upgrade a
  // guarantees=false category, nor downgrade a true
  // one silently.
  const VbvFourCategoryDryCategorySummary* summary =
      nullptr;
  for (const VbvFourCategoryDryCategorySummary& s :
       dry.category_summaries)
    if (s.category == selected) summary = &s;
  if (summary == nullptr || summary->runs <= 0 ||
      summary->held != summary->runs)
    return refuse(prefix + "DRY_CATEGORY_SHAPE:category=" +
                  selected);
  const bool dry_guarantees =
      summary->guarantees_true == summary->runs;
  const bool dry_no_guarantee =
      summary->guarantees_false == summary->runs;
  if (!dry_guarantees && !dry_no_guarantee)
    return refuse(prefix + "DRY_GUARANTEES_MIXED:category=" +
                  selected + ":guarantees_true=" +
                  std::to_string(summary->guarantees_true) +
                  ":guarantees_false=" +
                  std::to_string(summary->guarantees_false));
  if (obs.guarantees_window_cap != dry_guarantees)
    return refuse(prefix + "GUARANTEES_CATEGORY_MISMATCH:"
                           "category=" +
                  selected + ":guarantees_window_cap=" +
                  bool_name(obs.guarantees_window_cap) +
                  ":dry_guarantees_window_cap=" +
                  bool_name(dry_guarantees) +
                  ":never upgraded");

  out.dry = std::move(dry);
  out.selected_category = selected;
  out.encode_runs = obs.real_encode ? 1 : 0;
  out.render_runs = 0;
  out.window_within_cap =
      obs.measured_window_bps <= obs.window_cap_bps;
  out.psnr_above_floor =
      obs.measured_psnr_db >= obs.psnr_floor_db;
  out.held = out.window_within_cap && out.psnr_above_floor;
  out.guarantees_window_cap = obs.guarantees_window_cap;
  out.vbv_bound_bps = bound;
  for (const std::string& line : out.dry.lines)
    out.lines.push_back(line);
  // False categories written out, never upgraded.
  for (const VbvFourCategoryDryCategorySummary& s :
       out.dry.category_summaries)
    if (s.guarantees_false == s.runs && s.runs > 0)
      out.lines.push_back(
          "M9_DRY_BATCH_ROTATE_GUARANTEES category=" +
          s.category + " guarantees_window_cap=false");
  out.lines.push_back(
      "M9_DRY_BATCH_ROTATE_ENCODE rotation_index=" +
      std::to_string(rotation_index) +
      " selected_category=" + selected +
      " frame_source=" + obs.frame_source +
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " encode_runs=" + std::to_string(out.encode_runs) +
      " dry_encode_runs=0 render_runs=0" +
      " bitrate_bps=" + std::to_string(obs.bitrate_bps) +
      " maxrate_bps=" + std::to_string(obs.maxrate_bps) +
      " bufsize_bits=" + std::to_string(obs.bufsize_bits) +
      " vbv_bound_bps=" + std::to_string(bound) +
      " measured_window_bps=" +
      std::to_string(obs.measured_window_bps) +
      " window_cap_bps=" +
      std::to_string(obs.window_cap_bps) +
      " window_within_cap=" +
      bool_name(out.window_within_cap) +
      " measured_psnr_db=" +
      fmt_fixed(obs.measured_psnr_db, 2) +
      " psnr_floor_db=" + fmt_fixed(obs.psnr_floor_db, 2) +
      " psnr_above_floor=" +
      bool_name(out.psnr_above_floor) +
      " measured_avg_bps=" +
      std::to_string(obs.measured_avg_bps) +
      " frames=" + std::to_string(obs.frames) +
      " size=" + std::to_string(obs.width) + "x" +
      std::to_string(obs.height) +
      " fps=" + std::to_string(obs.fps) +
      " guarantees_window_cap=" +
      bool_name(obs.guarantees_window_cap) +
      " held=" + bool_name(out.held) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.dry.hash);
  h = hash_mix(h, static_cast<std::uint64_t>(rotation_index));
  h = hash_str(h, selected);
  h = hash_str(h, obs.frame_source);
  h = hash_mix(h, obs.real_encode ? 1u : 2u);
  h = hash_mix(
      h, static_cast<std::uint64_t>(obs.measured_window_bps));
  h = hash_double_milli(h, obs.measured_psnr_db);
  h = hash_mix(h, out.held ? 3u : 4u);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Audit cross-check full chain over one directory.
struct AvOffsetSvgBatchAuditCrossCheckChain {
  std::string error;  // "" when the whole chain held
  AvOffsetSvgBatchTamperLocalizationSequence sequence;
  AvOffsetSvgBatchTamperAuditJson audit;
  AvOffsetSvgBatchAuditIndexCrossCheck cross;
  AvOffsetSvgBatchVerification reverified;
  // Execution order, fixed on success.
  std::vector<std::string> stages;
  std::int64_t document_count = 0;
  std::string localized_id;
  std::int64_t localized_index_position = -1;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Export -> index -> verify_clean -> tamper ->
// verify_refused -> localize -> restore ->
// verify_restored -> audit JSON -> cross-check ->
// re-verify. Any stage outside its expected named
// outcome refuses by name naming the stage; the
// exported files stay in place for inspection (the
// tampered document is restored by the sequence
// layer whenever it was touched).
inline AvOffsetSvgBatchAuditCrossCheckChain
run_av_offset_svg_batch_audit_cross_check_chain(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchTamperLocalizationConfig& cfg) {
  using namespace advance17_detail;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchAuditCrossCheckChain out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.stages.clear();
    out.document_count = 0;
    out.localized_id.clear();
    out.localized_index_position = -1;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_AUDIT_CROSS_CHECK_CHAIN_";
  if (cfg.tamper_id.empty())
    return refuse(prefix + "TAMPER_ID_EMPTY");
  if (items.size() < 2)
    return refuse(prefix + "TOO_FEW_DOCUMENTS:documents=" +
                  std::to_string(items.size()) +
                  ":minimum=2");

  out.sequence =
      run_av_offset_svg_batch_tamper_localization_sequence(
          items, output_dir, cfg);
  if (!out.sequence.ok())
    return refuse(prefix + "SEQUENCE_REFUSED:" +
                  out.sequence.error);
  const AvOffsetSvgBatchTamperLocalizationSequence& seq =
      out.sequence;
  const std::vector<std::string> want_seq_stages = {
      "export",       "verify_clean", "document_tamper",
      "verify_refused", "localized",  "document_restore",
      "verify_restored"};
  if (seq.stages != want_seq_stages)
    return refuse(prefix + "SEQUENCE_STAGES_UNEXPECTED:"
                           "stages=" +
                  std::to_string(seq.stages.size()));
  if (seq.localized_id != cfg.tamper_id ||
      seq.mismatched_ids.size() != 1 ||
      seq.mismatched_ids.front() != cfg.tamper_id)
    return refuse(prefix + "LOCALIZED_UNEXPECTED:tamper_id=" +
                  cfg.tamper_id + ":localized_id=" +
                  seq.localized_id);
  // Index on disk must be the exact exported bytes.
  {
    std::ifstream in(output_dir / cfg.export_cfg.index_file_name,
                     std::ios::binary);
    if (!in)
      return refuse(prefix + "INDEX_READ_FAILED:index=" +
                    cfg.export_cfg.index_file_name);
    const std::string disk(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    if (disk != seq.exported.index_json)
      return refuse(prefix + "INDEX_BYTES_MISMATCH:index=" +
                    cfg.export_cfg.index_file_name +
                    ":export_bytes=" +
                    std::to_string(seq.exported.index_json.size()) +
                    ":disk_bytes=" +
                    std::to_string(disk.size()));
  }

  out.audit =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  if (!out.audit.ok())
    return refuse(prefix + "AUDIT_JSON_REFUSED:" +
                  out.audit.error);
  out.cross = cross_check_av_offset_svg_batch_audit_index(
      out.audit, seq.exported);
  if (!out.cross.ok())
    return refuse(prefix + "CROSS_CHECK_REFUSED:" +
                  out.cross.error);
  if (out.cross.localized_id != cfg.tamper_id ||
      out.cross.mismatched != 1 ||
      out.cross.document_count !=
          static_cast<std::int64_t>(items.size()))
    return refuse(prefix + "CROSS_CHECK_SHAPE:localized_id=" +
                  out.cross.localized_id + ":mismatched=" +
                  std::to_string(out.cross.mismatched) +
                  ":documents=" +
                  std::to_string(out.cross.document_count));

  // Fresh re-verify of the directory as it stands
  // after restore: must agree with the sequence's
  // restored verification and the cross-check rows.
  out.reverified = verify_av_offset_svg_batch(
      output_dir, cfg.verify_cfg);
  if (!out.reverified.ok())
    return refuse(prefix + "REVERIFY_REFUSED:" +
                  out.reverified.error);
  if (out.reverified.hash != seq.restored.hash ||
      out.reverified.hash != seq.clean.hash ||
      out.reverified.total_bytes != seq.exported.total_bytes ||
      out.reverified.documents.size() !=
          out.cross.rows.size())
    return refuse(prefix + "REVERIFY_DRIFT:reverified_hash=" +
                  advance21_detail::hex64(out.reverified.hash) +
                  ":restored_hash=" +
                  advance21_detail::hex64(seq.restored.hash) +
                  ":clean_hash=" +
                  advance21_detail::hex64(seq.clean.hash));
  for (std::size_t i = 0; i < out.cross.rows.size(); ++i) {
    const AvOffsetSvgBatchAuditIndexCrossCheckRow& row =
        out.cross.rows[i];
    const AvOffsetSvgBatchVerifiedDocument& doc =
        out.reverified.documents[i];
    if (row.id != doc.id || row.hash != doc.hash ||
        row.bytes != doc.bytes ||
        row.peak_bucket_index != doc.peak_bucket_index)
      return refuse(prefix + "REVERIFY_ROW_MISMATCH:index=" +
                    std::to_string(i) + ":id=" + row.id +
                    ":reverified_id=" + doc.id);
  }

  out.stages = {"export",       "index",
                "verify_clean", "document_tamper",
                "verify_refused", "tamper_localized",
                "document_restore", "verify_restored",
                "audit_json",   "cross_check",
                "reverify"};
  out.document_count = out.cross.document_count;
  out.localized_id = out.cross.localized_id;
  out.localized_index_position =
      out.cross.localized_index_position;
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_AUDIT_CROSS_CHECK_CHAIN_STAGE stage=" +
        stage + " ok=true");
  for (const std::string& line : seq.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.audit.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.cross.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "M10_SVG_BATCH_AUDIT_CROSS_CHECK_CHAIN documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " localized_id=" + out.localized_id +
      " localized_index_position=" +
      std::to_string(out.localized_index_position) +
      " mismatched=1 unaffected=" +
      std::to_string(out.cross.unaffected) +
      " tamper_error=" + seq.tamper_error +
      " audit_hash=" +
      advance21_detail::hex64(out.audit.hash) +
      " cross_hash=" +
      advance21_detail::hex64(out.cross.hash) +
      " reverify_hash=" +
      advance21_detail::hex64(out.reverified.hash) +
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, seq.hash);
  h = hash_mix(h, out.audit.hash);
  h = hash_mix(h, out.cross.hash);
  h = hash_mix(h, out.reverified.hash);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Expanded-marker poll sequence.
struct AiclExpandedMarkerPollStepInput {
  std::string label;  // unique, named in refusals
  std::vector<AiclPanelRow> rows;
  std::string selected_id;
  std::string focused_id;
  std::vector<std::string> expanded_ids;
  // Caller expectation, panel order; compared
  // exactly against the rendered expanded set.
  std::vector<std::string> expected_expanded_ids;
  // Caller expectation: [v]/[>] per row concatenated
  // in panel order, e.g. "[>][v][>]". Empty = derive
  // only (still recorded and hashed).
  std::string expected_marker_sequence;
  AiclPanelExpansionDiff diff;
};

struct AiclExpandedMarkerPollStep {
  std::string label;
  AiclPanelExpandedMarkerText marker_text;
  std::string marker_sequence;  // [v]/[>] panel order
  std::vector<std::string> expanded_ids;  // panel order
};

struct AiclExpandedMarkerPollSequenceConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclExpandedMarkerPollSequence {
  std::string error;  // "" when every step asserted
  std::vector<AiclExpandedMarkerPollStep> steps;
  std::int64_t step_count = 0;
  std::vector<std::string> marker_sequences;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Render + assert one marker snapshot per step.
// All-or-nothing: the first refusing/mismatching
// step refuses the whole sequence by name (step
// label + index + inner error / expected vs actual)
// and no partial sequence is returned.
inline AiclExpandedMarkerPollSequence
build_aicl_expanded_marker_poll_sequence(
    const std::vector<AiclExpandedMarkerPollStepInput>&
        inputs,
    const AiclExpandedMarkerPollSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  AiclExpandedMarkerPollSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.steps.clear();
    out.step_count = 0;
    out.marker_sequences.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_EXPANDED_MARKER_POLL_SEQUENCE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:marker poll sequence "
                  "never widens AiPolicy (A3 unauthorized)");
  if (inputs.size() < 2)
    return refuse(prefix + "TOO_FEW_STEPS:steps=" +
                  std::to_string(inputs.size()) +
                  ":minimum=2");
  if (inputs.size() > 64)
    return refuse(prefix + "TOO_MANY_STEPS:steps=" +
                  std::to_string(inputs.size()) + ":max=64");
  std::set<std::string> labels;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclExpandedMarkerPollStepInput& in = inputs[i];
    const std::string at = ":step=" + in.label +
                           ":index=" + std::to_string(i);
    if (in.label.empty() || in.label.size() > 64 ||
        advance22_detail::has_control_char(in.label) ||
        in.label.find(' ') != std::string::npos)
      return refuse(prefix + "LABEL_INVALID:index=" +
                    std::to_string(i) + ":label=" + in.label);
    if (!labels.insert(in.label).second)
      return refuse(prefix + "LABEL_DUPLICATE:label=" +
                    in.label);
    AiclPanelExpandedMarkerConfig marker_cfg;
    marker_cfg.width = cfg.width;
    AiclPanelExpandedMarkerText text =
        render_aicl_panel_expanded_marker_text(
            in.rows, in.selected_id, in.focused_id,
            in.expanded_ids, in.diff, marker_cfg);
    if (!text.ok())
      return refuse(prefix + "STEP_REFUSED" + at + ":" +
                    text.error);
    if (text.ai_policy_widened || text.a3_online_authorized)
      return refuse(prefix + "AI_POLICY_WIDENED" + at +
                    ":ai_policy_widened=" +
                    bool_name(text.ai_policy_widened) +
                    " a3_online_authorized=" +
                    bool_name(text.a3_online_authorized) +
                    ":expected=false/false");
    if (text.expanded_ids != in.expected_expanded_ids) {
      std::string want;
      std::string got;
      for (const std::string& id : in.expected_expanded_ids)
        want += (want.empty() ? "" : ",") + id;
      for (const std::string& id : text.expanded_ids)
        got += (got.empty() ? "" : ",") + id;
      return refuse(prefix + "EXPANDED_MISMATCH" + at +
                    ":expected=" +
                    (want.empty() ? "none" : want) +
                    ":actual=" +
                    (got.empty() ? "none" : got));
    }
    std::string sequence;
    for (const AiclPanelExpandedMarkerRow& m : text.markers)
      sequence += m.marker;
    if (sequence.size() != text.markers.size() * 3)
      return refuse(prefix + "MARKER_SEQUENCE_SHAPE" + at);
    // The panel text itself must carry every marker:
    // row lines start with the marker, in order.
    {
      std::size_t pos = 0;
      for (const AiclPanelExpandedMarkerRow& m :
           text.markers) {
        const std::string needle = "\n" + m.marker + " ";
        const std::size_t found = text.text.find(needle, pos);
        if (found == std::string::npos)
          return refuse(prefix + "MARKER_NOT_IN_TEXT" + at +
                        ":id=" + m.id +
                        ":marker=" + m.marker);
        pos = found + needle.size();
      }
    }
    if (!in.expected_marker_sequence.empty() &&
        in.expected_marker_sequence != sequence)
      return refuse(prefix + "MARKER_SEQUENCE_MISMATCH" + at +
                    ":expected=" +
                    in.expected_marker_sequence +
                    ":actual=" + sequence);
    AiclExpandedMarkerPollStep step;
    step.label = in.label;
    step.marker_sequence = sequence;
    step.expanded_ids = text.expanded_ids;
    step.marker_text = std::move(text);
    out.marker_sequences.push_back(sequence);
    out.lines.push_back(
        "AICL_EXPANDED_MARKER_POLL_STEP step=" + in.label +
        " index=" + std::to_string(i) +
        " rows=" +
        std::to_string(step.marker_text.row_count) +
        " expanded=" +
        std::to_string(step.marker_text.expanded_count) +
        " collapsed=" +
        std::to_string(step.marker_text.collapsed_count) +
        " marker_sequence=" + sequence +
        " diff_expansion_changes=" +
        std::to_string(
            step.marker_text.diff_expansion_changes) +
        " ai_policy_widened=false"
        " a3_online_authorized=false hash=" +
        advance21_detail::hex64(step.marker_text.hash));
    out.steps.push_back(std::move(step));
  }
  out.step_count = static_cast<std::int64_t>(inputs.size());
  out.lines.push_back(
      "AICL_EXPANDED_MARKER_POLL_SEQUENCE steps=" +
      std::to_string(out.step_count) +
      " markers=[v]=expanded,[>]=collapsed"
      " ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  std::uint64_t h = kHashSeed;
  for (const AiclExpandedMarkerPollStep& step : out.steps) {
    h = hash_str(h, step.label);
    h = hash_str(h, step.marker_sequence);
    h = hash_mix(h, step.marker_text.hash);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Dual text over a workers=1/4 thread batch.
struct ImportBatchDualTextThreadBatch {
  std::string error;  // "" when the dual text rendered
  ImportBatchDeterministicReport deterministic_report;
  ImportBatchDeterministicDualText dual;
  std::vector<int> worker_counts;  // exactly {1,4}
  std::vector<std::uint64_t> canonical_hashes;  // per run
  std::uint64_t canonical_hash = 0;  // first run's
  bool canonical_equal = false;
  bool deterministic = false;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Reports overload: advance27 deterministic report,
// advance28 dual text, then canonical-hash equality
// across workers=1/4. Differing runs are a
// deterministic=false verdict with text; formal
// nonzero / wrong worker set refuse with no text.
inline ImportBatchDualTextThreadBatch
render_import_batch_dual_text_thread_batch(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressDeterminismReportConfig&
        report_cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {},
    const ImportBatchDeterministicDualTextConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  ImportBatchDualTextThreadBatch out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.deterministic_report =
        ImportBatchDeterministicReport{};
    out.dual = ImportBatchDeterministicDualText{};
    out.worker_counts.clear();
    out.canonical_hashes.clear();
    out.canonical_hash = 0;
    out.canonical_equal = false;
    out.deterministic = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_DUAL_TEXT_THREAD_BATCH_";
  if (worker_counts != std::vector<int>({1, 4}) ||
      reports.size() != 2)
    return refuse(prefix + "WORKERS_1_4_REQUIRED:reports=" +
                  std::to_string(reports.size()) +
                  ":worker_counts=" +
                  std::to_string(worker_counts.size()) +
                  ":expected=workers1,4");
  for (std::size_t i = 0; i < reports.size(); ++i)
    if (reports[i].formal_assets_present != 0)
      return refuse(prefix + "FORMAL_ASSETS_PRESENT:run=" +
                    std::to_string(i) + ":workers=" +
                    std::to_string(worker_counts[i]) +
                    ":formal_assets_present=" +
                    std::to_string(
                        reports[i].formal_assets_present) +
                    ":expected=0");

  ImportBatchDeterministicReport det =
      render_import_batch_deterministic_report(
          reports, worker_counts, report_cfg, canonical_cfg);
  if (!det.ok())
    return refuse(prefix + "DETERMINISTIC_REPORT_REFUSED:" +
                  det.error);
  if (det.formal_assets_present != 0 ||
      det.report.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:"
                           "deterministic_report=" +
                  std::to_string(det.formal_assets_present) +
                  ":report=" +
                  std::to_string(
                      det.report.formal_assets_present) +
                  ":expected=0");
  ImportBatchDeterministicDualText dual =
      render_import_batch_deterministic_dual_text(det, cfg);
  if (!dual.ok())
    return refuse(prefix + "DUAL_TEXT_REFUSED:" + dual.error);
  if (dual.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:dual=" +
                  std::to_string(dual.formal_assets_present) +
                  ":expected=0");
  if (det.report.canonical_hashes.size() != 2)
    return refuse(prefix + "CANONICAL_HASH_SHAPE:hashes=" +
                  std::to_string(
                      det.report.canonical_hashes.size()) +
                  ":expected=2");
  // Dual footer is the last line and carries formal=0.
  const std::vector<std::string> dual_lines =
      advance26_detail::split_fixed_lines(dual.text);
  if (dual_lines.empty() ||
      dual_lines.back().rfind("formal_assets_present=0 ", 0) !=
          0)
    return refuse(prefix + "FOOTER_DRIFT:last_line=\"" +
                  (dual_lines.empty() ? std::string()
                                      : dual_lines.back()) +
                  "\"");

  out.canonical_hashes = det.report.canonical_hashes;
  out.canonical_hash = out.canonical_hashes.front();
  out.canonical_equal =
      out.canonical_hashes[0] == out.canonical_hashes[1];
  out.deterministic = det.deterministic && dual.deterministic;
  if (out.canonical_equal != det.report.hashes_equal)
    return refuse(prefix + "CANONICAL_EQUALITY_DRIFT:"
                           "canonical_equal=" +
                  bool_name(out.canonical_equal) +
                  ":report_hashes_equal=" +
                  bool_name(det.report.hashes_equal));
  out.worker_counts = worker_counts;
  out.deterministic_report = std::move(det);
  out.dual = std::move(dual);
  out.formal_assets_present = 0;
  for (const std::string& line :
       out.deterministic_report.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.dual.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "M11_DUAL_TEXT_THREAD_BATCH workers=1,4"
      " canonical_hash_workers1=" +
      advance21_detail::hex64(out.canonical_hashes[0]) +
      " canonical_hash_workers4=" +
      advance21_detail::hex64(out.canonical_hashes[1]) +
      " canonical_hash=" +
      advance21_detail::hex64(out.canonical_hash) +
      " canonical_equal=" + bool_name(out.canonical_equal) +
      " deterministic=" + bool_name(out.deterministic) +
      " dual_hash=" + advance21_detail::hex64(out.dual.hash) +
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.canonical_hashes[0]);
  h = hash_mix(h, out.canonical_hashes[1]);
  h = hash_mix(h, out.dual.hash);
  h = hash_mix(h, out.deterministic ? 1u : 2u);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
