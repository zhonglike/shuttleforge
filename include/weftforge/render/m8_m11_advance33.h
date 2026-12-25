// Shuttleforge M8-M11 advance, thirty-third cut
// (2026-12-26, based on advance32). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, second round,
//      synthetic class -- run_vbv_rotate2_synthetic_
//      encode() is the advance29 rotation at index 4
//      (synthetic_static again, opening the second
//      round of the four classes) with the profile
//      pinned to default_2m (bitrate 2000000,
//      maxrate 2400000, bufsize 600000): the VBV
//      bound 3000000 equals the 3000000 window cap,
//      so guarantees_window_cap is true, written
//      out explicitly and dual-checked against both
//      the bound and the dry category summary
//      (advance29); a guarantees=false claim or any
//      other profile refuses by name. The frame
//      source must disclose itself synthetic AND
//      derived AND carry the not_original_capture
//      token: this cut's frames are derived from a
//      synthetic still, never an original capture,
//      never a camera capture and never a fresh
//      per-frame re-render; a capture claim, a fresh
//      claim or a missing disclosure token refuses
//      by name. real_encode is explicit as in
//      advance29-32 (true requires ffmpeg+libx264,
//      false requires observation_replay; the demo
//      runs the real ffmpeg encode over derived
//      synthetic frames, the unit test replays an
//      observation and says so). held = measured
//      worst sliding-1s window <= cap && PSNR >=
//      floor; a measured miss is a held=false
//      verdict, not a refusal (the guarantee is
//      about the VBV bound, the verdict is about
//      the measured window). Legacy red 3031632
//      stays retained held=false on every result,
//      refusals included. Hardware encode / real
//      GPU NOT_VERIFIED.
//
//  M10+: cross-check joined to the batch export
//      full chain -- run_av_offset_svg_batch_cross_
//      check_batch_chain() runs the whole chain in
//      one call: export -> index -> verify_clean ->
//      document_tamper_x2 -> verify_refused ->
//      tamper_localized_x2 -> document_restore_x2
//      -> verify_restored -> reverify (advance30),
//      then the advance31 multi-localized audit
//      JSON (audit_multi), then the advance32 audit
//      x index cross-check (cross_check), then a
//      final on-disk reverify of the restored
//      directory (reverify_after_cross_check, hash
//      must equal the clean hash). Restore stays
//      before the audit/cross-check stages on
//      purpose: the advance31 audit renderer only
//      accepts a chain whose restored/reverified
//      hashes already agree with the clean hash,
//      and tampered bytes are never left on disk
//      while artifacts are cross-checked. Cross
//      fields (localized ids/positions/offsets,
//      mismatched/unaffected, total bytes, verify
//      hash) must agree across chain, audit and
//      cross-check or the whole chain refuses by
//      name with no lines/stages (no half chain).
//      Forged audit/index artifacts refuse through
//      the advance32 cross-check by name. Pure
//      file/data; real vsync / GPU / audio
//      NOT_VERIFIED.
//
//  AICL+: detail-transition + panel-diff unified
//      event stream -- build_aicl_detail_diff_
//      event_merge() runs the advance32 nav+detail
//      merged prune sequence and merges, per step,
//      its derived detail-transition events
//      (ENTER_EXPAND / ENTER_COLLAPSE /
//      ENTER_TOGGLE_PRUNED) with the advance27
//      panel expansion-diff events carried on that
//      step (expansion_changes) into one ordered
//      stream: step order first, detail-transition
//      order inside a step, global sequence numbers
//      strictly increasing. The same verbatim event
//      named by both sources dedups into one entry
//      (sources=both); a step without a diff
//      contributes detail-only entries. Conflicts
//      refuse by name with no partial stream: same
//      step+kind+id with different verbatim text,
//      same step+id under a different kind, a
//      diff-only event (the diff names a transition
//      the detail layer did not derive), a
//      duplicated diff event, or matched diff
//      events out of detail order. At least one
//      deduped (both-source) event is required, so
//      the merge is never a relabelled single
//      stream. The demo drives it from real .aicl
//      files (three packages). AiPolicy is never
//      widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo), not done, no
//      GUI.
//
//  M11+: chain console rows + deterministic
//      report merged text -- render_import_batch_
//      chain_deterministic_merged() merges the
//      advance32 hash-chain console verify rows
//      ([1/3] section, five fixed-width segment
//      rows after re-verifying the linkage) and
//      the advance27 deterministic report
//      ([2/3] section, live order excluded) into
//      one fixed-width text, then a [3/3] merged
//      verdict carrying chain_hash and
//      deterministic_hash, a merged_hash line
//      (FNV-1a over every line before it, scope
//      written out), and a formal_assets_present=0
//      footer as the last line. Section order,
//      line width, both artifact hashes and the
//      deterministic/per-run-hash agreement are
//      re-checked here; a tampered console row, a
//      forged deterministic text/hash, a nonzero
//      formal count or a worker set other than
//      {1,4} refuses by name with no text. The
//      reports overload builds both artifacts from
//      the same workers={1,4} reports (the demo
//      produces them with the real std::thread
//      pool, twice, and asserts the merged text is
//      identical across rounds) and additionally
//      cross-checks canonical hash and
//      deterministic verdict between the chain and
//      the report. formal_assets_present=0 rides
//      the header and footer. Pure text over caller
//      reports; real GPU NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance32.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, second round,
// synthetic_static class, default_2m pinned,
// guarantees=true.
inline constexpr std::int64_t
    kVbvRotate2SyntheticBitrateBps = 2'000'000;
inline constexpr std::int64_t
    kVbvRotate2SyntheticMaxrateBps = 2'400'000;
inline constexpr std::int64_t
    kVbvRotate2SyntheticBufsizeBits = 600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotate2SyntheticBoundBps =
    kVbvRotate2SyntheticMaxrateBps +
    kVbvRotate2SyntheticBufsizeBits;
inline constexpr const char* kVbvRotate2SyntheticProfile =
    "default_2m";
inline constexpr const char*
    kVbvRotate2SyntheticNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate2SyntheticNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate2SyntheticEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 4
  std::string profile_name = kVbvRotate2SyntheticProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always true on a judged result: bound == cap.
  // False only on refusal (no verdict at all).
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate2SyntheticBoundBps;
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Dry batch + synthetic_static spot-check
// observation at rotation index 4 (second round)
// and default_2m. Profile/guarantees/disclosure
// shape refuses by name here; everything else (dry
// batch, category, encoder honesty, guarantees
// dual check against bound AND dry summary, held
// verdict) is the advance29 layer at rotation
// index 4, wrapped by name.
inline VbvRotate2SyntheticEncode
run_vbv_rotate2_synthetic_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate2SyntheticEncode out;
  out.real_encode = obs.real_encode;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rotate = VbvDryBatchRotateEncode{};
    out.held = false;
    out.window_within_cap = false;
    out.psnr_above_floor = false;
    out.guarantees_window_cap = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "M9_ROTATE2_SYNTHETIC_ENCODE_";
  if (vbv_rotate_category(4) != "synthetic_static")
    return refuse(prefix + "ROTATION_DRIFT:index=4:selected=" +
                  vbv_rotate_category(4) +
                  ":expected=synthetic_static");
  if (obs.category != "synthetic_static")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=4:selected="
                           "synthetic_static:observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate2SyntheticBitrateBps ||
      obs.maxrate_bps != kVbvRotate2SyntheticMaxrateBps ||
      obs.bufsize_bits != kVbvRotate2SyntheticBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate2SyntheticProfile) +
                  ":bitrate_bps=" +
                  std::to_string(obs.bitrate_bps) +
                  ":maxrate_bps=" +
                  std::to_string(obs.maxrate_bps) +
                  ":bufsize_bits=" +
                  std::to_string(obs.bufsize_bits) +
                  ":window_cap_bps=" +
                  std::to_string(obs.window_cap_bps) +
                  ":expected=2000000/2400000/600000/3000000");
  if (!obs.guarantees_window_cap)
    return refuse(prefix + "GUARANTEES_MUST_BE_TRUE:"
                           "category=synthetic_static"
                           ":profile=default_2m"
                           ":vbv_bound_bps=3000000"
                           ":window_cap_bps=3000000"
                           ":bound_within_cap=true"
                           ":guarantees_window_cap=true");
  // Frame disclosure: synthetic + derived +
  // not_original_capture, never a capture claim,
  // never a fresh-rerender claim. Impersonation
  // (capture/fresh claim) is named before a merely
  // missing token.
  const std::string& src = obs.frame_source;
  const bool has_not_capture =
      src.find(kVbvRotate2SyntheticNotCaptureToken) !=
      std::string::npos;
  const bool capture_claim =
      (src.find("original_capture") != std::string::npos &&
       !has_not_capture) ||
      src.find("camera_capture") != std::string::npos ||
      src.find("real_capture") != std::string::npos ||
      src.find("original_frames") != std::string::npos;
  if (capture_claim)
    return refuse(prefix + "FRAME_SOURCE_CAPTURE_CLAIM:"
                           "frame_source=" +
                  src +
                  ":derived synthetic frames never pose "
                  "as an original capture");
  if (src.find("per_frame_rerender") != std::string::npos &&
      src.find(kVbvRotate2SyntheticNotFreshToken) ==
          std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_FRESH_CLAIM:frame_"
                           "source=" +
                  src +
                  ":this cut is derived/synthetic, never "
                  "a fresh per-frame re-render");
  if (src.find("synthetic") == std::string::npos ||
      src.find("derived") == std::string::npos ||
      !has_not_capture)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  src +
                  ":must carry synthetic+derived+" +
                  kVbvRotate2SyntheticNotCaptureToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 4, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "synthetic_static" ||
      rotate.rotation_index != 4 ||
      rotate.vbv_bound_bps != kVbvRotate2SyntheticBoundBps ||
      !rotate.guarantees_window_cap ||
      rotate.legacy_failure_window_bps != 3'031'632 ||
      rotate.legacy_held || !rotate.legacy_retained)
    return refuse(prefix + "ROTATE_SHAPE:selected=" +
                  rotate.selected_category +
                  ":vbv_bound_bps=" +
                  std::to_string(rotate.vbv_bound_bps) +
                  ":guarantees_window_cap=" +
                  bool_name(rotate.guarantees_window_cap) +
                  ":expected=synthetic_static/3000000/true");

  out.held = rotate.held;
  out.window_within_cap = rotate.window_within_cap;
  out.psnr_above_floor = rotate.psnr_above_floor;
  out.guarantees_window_cap = true;
  out.lines = rotate.lines;
  out.rotate = std::move(rotate);
  out.lines.push_back(
      "M9_ROTATE2_SYNTHETIC_ENCODE rotation_index=4"
      " rotation_round=2"
      " selected_category=synthetic_static"
      " profile=default_2m frame_source=" +
      obs.frame_source +
      " synthetic=true derived=true"
      " original_capture=false"
      " fresh_per_frame_rerender=false"
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " bitrate_bps=2000000 maxrate_bps=2400000"
      " bufsize_bits=600000 vbv_bound_bps=3000000"
      " window_cap_bps=3000000 bound_within_cap=true"
      " guarantees_window_cap=true"
      " measured_window_bps=" +
      std::to_string(obs.measured_window_bps) +
      " window_within_cap=" +
      bool_name(out.window_within_cap) +
      " measured_psnr_db=" +
      fmt_fixed(obs.measured_psnr_db, 2) +
      " psnr_floor_db=" + fmt_fixed(obs.psnr_floor_db, 2) +
      " psnr_above_floor=" +
      bool_name(out.psnr_above_floor) +
      " measured_avg_bps=" +
      std::to_string(obs.measured_avg_bps) +
      " frames=" + std::to_string(obs.frames) + " size=" +
      std::to_string(obs.width) + "x" +
      std::to_string(obs.height) +
      " fps=" + std::to_string(obs.fps) +
      " held=" + bool_name(out.held) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.rotate.hash);
  h = hash_str(h, out.profile_name);
  h = hash_mix(h, 4u);  // rotation_index, second round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Cross-check joined to the batch export full chain.
struct AvOffsetSvgBatchCrossCheckBatchChain {
  std::string error;  // "" when the whole chain held
  AvOffsetSvgBatchTwoTamperChain chain;  // advance30
  AvOffsetSvgBatchTwoTamperAuditJson audit;  // advance31
  AvOffsetSvgBatchMultiLocalizedCrossCheck cross;  // adv32
  // Final on-disk verification of the restored
  // directory, run after the cross-check.
  AvOffsetSvgBatchVerification reverified_after_cross_check;
  // Execution order, fixed on success: the nine
  // advance30 stages, then audit_multi, cross_check
  // and reverify_after_cross_check.
  std::vector<std::string> stages;
  std::int64_t document_count = 0;
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t mismatched = 0;   // 2 on success
  std::int64_t unaffected = 0;   // documents - 2
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;  // == clean hash
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Export -> index -> verify -> tamper x2 -> localize
// x2 -> restore x2 -> reverify (advance30 chain),
// then audit_multi (advance31), cross_check
// (advance32) and a final reverify of the restored
// directory, all in one call over one directory.
// Any stage outside its expected named outcome, or
// any cross-field disagreement between chain /
// audit / cross-check, refuses by name with no
// lines and no stages (no half chain); the
// directory is left restored whenever the advance30
// chain touched it.
inline AvOffsetSvgBatchCrossCheckBatchChain
run_av_offset_svg_batch_cross_check_batch_chain(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchTwoTamperConfig& cfg) {
  using namespace advance17_detail;
  AvOffsetSvgBatchCrossCheckBatchChain out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.stages.clear();
    out.document_count = 0;
    out.localized_ids.clear();
    out.localized_index_positions.clear();
    out.tamper_offsets.clear();
    out.mismatched = 0;
    out.unaffected = 0;
    out.total_bytes = 0;
    out.verify_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_CROSS_CHECK_BATCH_CHAIN_";
  out.chain = run_av_offset_svg_batch_two_tamper_localization_chain(items, output_dir, cfg);
  if (!out.chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" +
                  out.chain.error);
  const std::vector<std::string> want_chain_stages = {
      "export",       "index",
      "verify_clean", "document_tamper_x2",
      "verify_refused", "tamper_localized_x2",
      "document_restore_x2", "verify_restored",
      "reverify"};
  if (out.chain.stages != want_chain_stages ||
      out.chain.document_count < 3 ||
      out.chain.localized_ids.size() != 2 ||
      out.chain.mismatched != 2 ||
      out.chain.unaffected != out.chain.document_count - 2 ||
      !out.chain.clean.ok() || !out.chain.restored.ok() ||
      !out.chain.reverified.ok() ||
      out.chain.clean.hash != out.chain.restored.hash ||
      out.chain.clean.hash != out.chain.reverified.hash)
    return refuse(prefix + "CHAIN_SHAPE:documents=" +
                  std::to_string(out.chain.document_count) +
                  ":stages=" +
                  std::to_string(out.chain.stages.size()) +
                  ":mismatched=" +
                  std::to_string(out.chain.mismatched));

  out.audit =
      render_av_offset_svg_batch_two_tamper_audit_json(
          out.chain);
  if (!out.audit.ok())
    return refuse(prefix + "AUDIT_MULTI_REFUSED:" +
                  out.audit.error);
  out.cross =
      cross_check_av_offset_svg_batch_multi_localized_audit_index(out.audit, out.chain.exported);
  if (!out.cross.ok())
    return refuse(prefix + "CROSS_CHECK_REFUSED:" +
                  out.cross.error);

  // Cross-field agreement: chain vs audit vs
  // cross-check must name the same two localized
  // documents, counts, bytes and verify hash.
  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  std::vector<std::string> audit_ids;
  std::vector<std::int64_t> audit_positions;
  std::vector<std::int64_t> audit_offsets;
  for (const AvOffsetSvgBatchLocalizedEntry& e :
       out.audit.localized) {
    audit_ids.push_back(e.id);
    audit_positions.push_back(e.index_position);
    audit_offsets.push_back(e.tamper_offset);
  }
  if (audit_ids != out.chain.localized_ids ||
      audit_positions !=
          out.chain.localized_index_positions ||
      audit_offsets != out.chain.tamper_offsets ||
      out.cross.localized_ids != out.chain.localized_ids ||
      out.cross.localized_index_positions !=
          out.chain.localized_index_positions ||
      out.cross.tamper_offsets != out.chain.tamper_offsets)
    return refuse(prefix + "LOCALIZED_DISAGREE:chain=" +
                  join_ids(out.chain.localized_ids) +
                  ":audit=" + join_ids(audit_ids) +
                  ":cross=" +
                  join_ids(out.cross.localized_ids));
  if (out.audit.document_count != out.chain.document_count ||
      out.cross.document_count != out.chain.document_count ||
      out.audit.mismatched != 2 || out.cross.mismatched != 2 ||
      out.audit.unaffected != out.chain.unaffected ||
      out.cross.unaffected != out.chain.unaffected ||
      out.cross.hash_checked != out.chain.document_count ||
      out.cross.peak_checked != out.chain.document_count ||
      out.cross.total_bytes !=
          out.chain.exported.total_bytes ||
      out.cross.verify_hash != out.chain.clean.hash)
    return refuse(prefix + "COUNT_DISAGREE:documents=" +
                  std::to_string(out.chain.document_count) +
                  ":audit_documents=" +
                  std::to_string(out.audit.document_count) +
                  ":cross_documents=" +
                  std::to_string(out.cross.document_count) +
                  ":cross_total_bytes=" +
                  std::to_string(out.cross.total_bytes) +
                  ":export_total_bytes=" +
                  std::to_string(
                      out.chain.exported.total_bytes) +
                  ":cross_verify_hash=" +
                  advance21_detail::hex64(
                      out.cross.verify_hash) +
                  ":clean_hash=" +
                  advance21_detail::hex64(
                      out.chain.clean.hash));

  // Final reverify: the restored directory on disk,
  // after the cross-check, still verifies clean
  // with the clean hash.
  out.reverified_after_cross_check =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.reverified_after_cross_check.ok())
    return refuse(prefix + "REVERIFY_AFTER_CROSS_CHECK_"
                           "REFUSED:" +
                  out.reverified_after_cross_check.error);
  if (out.reverified_after_cross_check.hash !=
          out.chain.clean.hash ||
      out.reverified_after_cross_check.total_bytes !=
          out.chain.exported.total_bytes ||
      static_cast<std::int64_t>(
          out.reverified_after_cross_check.documents
              .size()) != out.chain.document_count)
    return refuse(prefix + "REVERIFY_AFTER_CROSS_CHECK_"
                           "DRIFT:reverified_hash=" +
                  advance21_detail::hex64(
                      out.reverified_after_cross_check
                          .hash) +
                  ":clean_hash=" +
                  advance21_detail::hex64(
                      out.chain.clean.hash));

  out.stages = want_chain_stages;
  out.stages.push_back("audit_multi");
  out.stages.push_back("cross_check");
  out.stages.push_back("reverify_after_cross_check");
  out.document_count = out.chain.document_count;
  out.localized_ids = out.chain.localized_ids;
  out.localized_index_positions =
      out.chain.localized_index_positions;
  out.tamper_offsets = out.chain.tamper_offsets;
  out.mismatched = out.chain.mismatched;
  out.unaffected = out.chain.unaffected;
  out.total_bytes = out.chain.exported.total_bytes;
  out.verify_hash = out.chain.clean.hash;
  for (const std::string& line : out.chain.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.audit.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.cross.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_CROSS_CHECK_BATCH_CHAIN_STAGE "
        "stage=" +
        stage + " ok=true");
  out.lines.push_back(
      "M10_SVG_BATCH_CROSS_CHECK_BATCH_CHAIN documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " localized_count=2 localized_ids=" +
      join_ids(out.localized_ids) +
      " localized_index_positions=" +
      std::to_string(out.localized_index_positions[0]) + "," +
      std::to_string(out.localized_index_positions[1]) +
      " tamper_offsets=" +
      std::to_string(out.tamper_offsets[0]) + "," +
      std::to_string(out.tamper_offsets[1]) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " hash_checked=" + std::to_string(out.cross.hash_checked) +
      " peak_checked=" + std::to_string(out.cross.peak_checked) +
      " total_bytes=" + std::to_string(out.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.verify_hash) +
      " audit_hash=" + advance21_detail::hex64(out.audit.hash) +
      " cross_hash=" + advance21_detail::hex64(out.cross.hash) +
      " reverified_after_cross_check=true"
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.chain.hash);
  h = hash_mix(h, out.audit.hash);
  h = hash_mix(h, out.cross.hash);
  h = hash_mix(h, out.reverified_after_cross_check.hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Detail-transition + panel-diff unified event stream.
struct AiclDetailDiffMergedEvent {
  std::int64_t sequence = 0;  // 1-based, strictly rising
  std::int64_t step_index = -1;
  std::string step_label;
  std::string key;
  std::string kind;  // ENTER_EXPAND / ENTER_COLLAPSE /
                     // ENTER_TOGGLE_PRUNED
  std::string id;
  std::string event;  // verbatim, both sources agree
  // "both" (deduped) or "detail_transition" (the
  // step carried no advance27 diff). A diff-only
  // event is a conflict refusal, never an entry.
  std::string sources;
  std::int64_t detail_position = -1;  // within step
  std::int64_t diff_position = -1;    // within step, -1
                                      // when detail-only
};

struct AiclDetailDiffEventMerge {
  std::string error;  // "" when the stream merged
  AiclNavDetailMergedPruneSequence prune;  // advance32
  std::vector<AiclDetailDiffMergedEvent> events;
  std::int64_t step_count = 0;
  std::int64_t detail_events = 0;  // advance32 derived
  std::int64_t diff_events = 0;    // advance27 carried
  std::int64_t deduped_events = 0;   // named by both
  std::int64_t detail_only_events = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  // Header plus two fixed-width lines per unified
  // event (provenance, then verbatim event); empty
  // on refusal. A line that would truncate refuses
  // by name instead.
  std::string text;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Advance32 merged prune sequence first, then merge
// each step's derived detail-transition events with
// the advance27 expansion-diff events carried on
// that step (nav.diff.expansion_changes; a step
// whose diff hash is 0 carried no diff). Order:
// step order, then detail-transition order inside
// the step; matched diff positions must rise along
// that order. All-or-nothing: the first conflict
// refuses the whole stream by name (step + id +
// both verbatim texts), no partial events/text.
inline AiclDetailDiffEventMerge
build_aicl_detail_diff_event_merge(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclNavDetailMergedSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclDetailDiffEventMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.prune = AiclNavDetailMergedPruneSequence{};
    out.events.clear();
    out.step_count = 0;
    out.detail_events = 0;
    out.diff_events = 0;
    out.deduped_events = 0;
    out.detail_only_events = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.text.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_DETAIL_DIFF_EVENT_MERGE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:event merge never "
                  "widens AiPolicy (A3 unauthorized)");
  AiclNavDetailMergedPruneSequence prune =
      build_aicl_nav_detail_merged_prune_sequence(inputs,
                                                  cfg);
  if (!prune.ok())
    return refuse(prefix + "PRUNE_SEQUENCE_REFUSED:" +
                  prune.error);
  if (prune.ai_policy_widened ||
      prune.a3_online_authorized ||
      prune.steps.size() != inputs.size())
    return refuse(prefix + "PRUNE_SEQUENCE_SHAPE:steps=" +
                  std::to_string(prune.steps.size()) +
                  ":inputs=" +
                  std::to_string(inputs.size()));

  // Parse "<kind>:<id>[:key=value...]" (ids contain
  // ':' themselves; trailing annotation segments
  // carry '='). Returns false on an unknown shape.
  auto parse_event = [](const std::string& event,
                        std::string& kind,
                        std::string& id) {
    static const char* kKinds[3] = {"ENTER_TOGGLE_PRUNED",
                                    "ENTER_COLLAPSE",
                                    "ENTER_EXPAND"};
    for (const char* k : kKinds) {
      const std::string head = std::string(k) + ":";
      if (event.rfind(head, 0) != 0) continue;
      kind = k;
      id = event.substr(head.size());
      for (;;) {
        const std::size_t colon = id.rfind(':');
        if (colon == std::string::npos) break;
        if (id.find('=', colon) == std::string::npos)
          break;
        id = id.substr(0, colon);
      }
      return !id.empty() &&
             !advance22_detail::has_control_char(id) &&
             !advance22_detail::has_control_char(event);
    }
    return false;
  };

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::string text;
  std::int64_t sequence = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedPruneStep& step =
        prune.steps[i];
    const AiclPanelExpansionDiff& diff =
        inputs[i].merged.nav.diff;
    const std::string at = ":step=" + step.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + step.key;
    const bool has_diff = diff.hash != 0;
    if (has_diff && !diff.ok())
      return refuse(prefix + "DIFF_REFUSED" + at +
                    ":diff_error=" + diff.error);
    if (diff.ai_policy_widened ||
        diff.a3_online_authorized)
      return refuse(prefix + "DIFF_POLICY_WIDENED" + at);

    // Diff events of this step, parsed and checked
    // for duplicates / unknown shapes first.
    struct DiffEvent {
      std::string kind;
      std::string id;
      std::string verbatim;
      std::int64_t position = -1;
      bool matched = false;
    };
    std::vector<DiffEvent> diff_events;
    if (has_diff) {
      std::set<std::string> seen;
      for (std::size_t d = 0;
           d < diff.expansion_changes.size(); ++d) {
        const AiclPanelExpansionChange& change =
            diff.expansion_changes[d];
        std::string kind;
        std::string id;
        if (!parse_event(change.event, kind, id))
          return refuse(prefix + "DIFF_EVENT_SHAPE" + at +
                        ":event=" + change.event);
        if (kind != change.cause || id != change.id)
          return refuse(prefix + "DIFF_EVENT_CONFLICT" + at +
                        ":id=" + change.id +
                        ":cause=" + change.cause +
                        ":event=" + change.event +
                        ":parsed_kind=" + kind +
                        ":parsed_id=" + id);
        if (!seen.insert(kind + ":" + id).second)
          return refuse(prefix + "DIFF_EVENT_DUPLICATE" +
                        at + ":event=" + change.event);
        DiffEvent de;
        de.kind = kind;
        de.id = id;
        de.verbatim = change.event;
        de.position = static_cast<std::int64_t>(d);
        diff_events.push_back(de);
      }
    }
    out.diff_events +=
        static_cast<std::int64_t>(diff_events.size());

    std::int64_t last_diff_position = -1;
    for (std::size_t e = 0; e < step.events.size(); ++e) {
      const std::string& event = step.events[e];
      std::string kind;
      std::string id;
      if (!parse_event(event, kind, id))
        return refuse(prefix + "DETAIL_EVENT_SHAPE" + at +
                      ":event=" + event);
      AiclDetailDiffMergedEvent merged;
      merged.sequence = ++sequence;
      merged.step_index = static_cast<std::int64_t>(i);
      merged.step_label = step.label;
      merged.key = step.key;
      merged.kind = kind;
      merged.id = id;
      merged.event = event;
      merged.detail_position = static_cast<std::int64_t>(e);
      DiffEvent* match = nullptr;
      for (DiffEvent& de : diff_events)
        if (de.id == id) match = &de;
      if (has_diff && match == nullptr)
        return refuse(prefix + "EVENT_DETAIL_ONLY_WITH_DIFF" +
                      at + ":id=" + id + ":event=" + event +
                      ":the carried advance27 diff does "
                      "not name this transition");
      if (match != nullptr) {
        if (match->kind != kind)
          return refuse(prefix + "EVENT_KIND_CONFLICT" + at +
                        ":id=" + id +
                        ":detail_event=" + event +
                        ":diff_event=" + match->verbatim);
        if (match->verbatim != event)
          return refuse(prefix + "EVENT_TEXT_CONFLICT" + at +
                        ":id=" + id +
                        ":detail_event=" + event +
                        ":diff_event=" + match->verbatim);
        if (match->position <= last_diff_position)
          return refuse(prefix + "EVENT_ORDER_CONFLICT" +
                        at + ":id=" + id +
                        ":diff_position=" +
                        std::to_string(match->position) +
                        ":previous_diff_position=" +
                        std::to_string(last_diff_position) +
                        ":matched diff events must rise "
                        "along detail order");
        last_diff_position = match->position;
        match->matched = true;
        merged.sources = "both";
        merged.diff_position = match->position;
        ++out.deduped_events;
      } else {
        merged.sources = "detail_transition";
        ++out.detail_only_events;
      }
      ++out.detail_events;
      if (kind == "ENTER_EXPAND") ++out.expand_events;
      if (kind == "ENTER_COLLAPSE") ++out.collapse_events;
      if (kind == "ENTER_TOGGLE_PRUNED") ++out.prune_events;
      out.events.push_back(merged);
    }
    for (const DiffEvent& de : diff_events)
      if (!de.matched)
        return refuse(prefix + "EVENT_DIFF_ONLY" + at +
                      ":id=" + de.id +
                      ":diff_event=" + de.verbatim +
                      ":the advance27 diff names a "
                      "transition the detail layer did "
                      "not derive");
  }
  if (out.deduped_events == 0)
    return refuse(prefix +
                  "NO_DEDUPED_EVENT:no step carried an "
                  "advance27 diff naming a derived "
                  "transition; a single-source stream "
                  "is not a merge");
  if (out.expand_events != prune.expand_events ||
      out.collapse_events != prune.collapse_events ||
      out.prune_events != prune.prune_events ||
      out.detail_events != out.expand_events +
                               out.collapse_events +
                               out.prune_events ||
      out.diff_events != out.deduped_events ||
      static_cast<std::int64_t>(out.events.size()) !=
          out.detail_events)
    return refuse(prefix + "EVENT_COUNT_SHAPE:detail=" +
                  std::to_string(out.detail_events) +
                  ":diff=" + std::to_string(out.diff_events) +
                  ":deduped=" +
                  std::to_string(out.deduped_events));

  const std::string header =
      "[DETAIL+DIFF EVENT STREAM] steps=" +
      std::to_string(inputs.size()) +
      " events=" + std::to_string(out.events.size()) +
      " deduped=" + std::to_string(out.deduped_events) +
      " detail_only=" +
      std::to_string(out.detail_only_events) +
      " a3_online_authorized=false";
  if (header.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                  header + "\":width=" +
                  std::to_string(cfg.width));
  text += fit_width(header, width);
  text += '\n';
  for (const AiclDetailDiffMergedEvent& e : out.events) {
    // Two fixed-width lines per event: provenance,
    // then the verbatim event (never truncated).
    const std::string provenance =
        "  seq=" + std::to_string(e.sequence) +
        " step=" + e.step_label + " key=" + e.key +
        " sources=" + e.sources;
    const std::string verbatim = "    event=" + e.event;
    if (provenance.size() > width ||
        verbatim.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:seq=" +
                    std::to_string(e.sequence) +
                    ":event=" + e.event + ":width=" +
                    std::to_string(cfg.width));
    text += fit_width(provenance, width);
    text += '\n';
    text += fit_width(verbatim, width);
    text += '\n';
    out.lines.push_back(
        "AICL_DETAIL_DIFF_MERGED_EVENT seq=" +
        std::to_string(e.sequence) +
        " step_index=" + std::to_string(e.step_index) +
        " step=" + e.step_label + " key=" + e.key +
        " kind=" + e.kind + " id=" + e.id +
        " sources=" + e.sources +
        " detail_position=" +
        std::to_string(e.detail_position) +
        " diff_position=" + std::to_string(e.diff_position) +
        " event=" + e.event);
  }
  out.step_count = static_cast<std::int64_t>(inputs.size());
  out.text = text;
  out.lines.push_back(
      "AICL_DETAIL_DIFF_EVENT_MERGE steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.events.size()) +
      " detail_events=" + std::to_string(out.detail_events) +
      " diff_events=" + std::to_string(out.diff_events) +
      " deduped_events=" +
      std::to_string(out.deduped_events) +
      " detail_only_events=" +
      std::to_string(out.detail_only_events) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " order=step_then_detail diff_order_checked=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  out.prune = std::move(prune);
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.prune.hash);
  for (const AiclDetailDiffMergedEvent& e : out.events) {
    h = hash_mix(h, static_cast<std::uint64_t>(e.sequence));
    h = hash_str(h, e.step_label);
    h = hash_str(h, e.event);
    h = hash_str(h, e.sources);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Chain console rows + deterministic report merged
// into one fixed-width text.
struct ImportBatchChainDeterministicMergedConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
};

struct ImportBatchChainDeterministicMerged {
  std::string error;  // "" when the merged text rendered
  ImportBatchHashChainConsole console;        // advance32
  ImportBatchDeterministicReport deterministic;  // adv27
  // Header + [1/3] console section + [2/3]
  // deterministic section + [3/3] verdict +
  // merged_hash line + formal footer (last line),
  // every line exactly cfg.width. Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t console_line_count = 0;  // 8: header +
                                        // columns + 5
                                        // rows + footer
  std::int64_t deterministic_line_count = 0;
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  // FNV-1a over every text line before the
  // merged_hash line (scope written in the text).
  std::uint64_t merged_hash = 0;
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Merge one advance32 console render and one
// advance27 deterministic report into a single
// text. Both artifacts are re-checked here (width,
// section shape, artifact hashes, footer,
// deterministic/per-run agreement); any forgery
// refuses by name with no text.
inline ImportBatchChainDeterministicMerged
render_import_batch_chain_deterministic_merged(
    const ImportBatchHashChainConsole& console,
    const ImportBatchDeterministicReport& deterministic,
    const ImportBatchChainDeterministicMergedConfig& cfg =
        {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchChainDeterministicMerged out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.console = ImportBatchHashChainConsole{};
    out.deterministic = ImportBatchDeterministicReport{};
    out.text.clear();
    out.line_count = 0;
    out.console_line_count = 0;
    out.deterministic_line_count = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.merged_hash = 0;
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_DETERMINISTIC_MERGED_";
  if (cfg.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:formal_"
                           "assets_present=" +
                  std::to_string(cfg.formal_assets_present) +
                  ":expected=0");
  if (cfg.width < kImportBatchHashChainConsoleMinWidth ||
      cfg.width > kImportBatchHashChainConsoleMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kImportBatchHashChainConsoleMinWidth) +
                  ".." +
                  std::to_string(
                      kImportBatchHashChainConsoleMaxWidth));
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" +
                  console.error);
  if (!deterministic.ok())
    return refuse(prefix + "DETERMINISTIC_REFUSED:" +
                  deterministic.error);
  if (console.formal_assets_present != 0 ||
      deterministic.formal_assets_present != 0 ||
      deterministic.report.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:console=" +
                  std::to_string(
                      console.formal_assets_present) +
                  ":deterministic=" +
                  std::to_string(
                      deterministic.formal_assets_present) +
                  ":expected=0");
  if (console.segment_count != 5 ||
      console.rows.size() != 5 || console.chain_hash == 0 ||
      !console.verification.verified)
    return refuse(prefix + "CONSOLE_SHAPE:segments=" +
                  std::to_string(console.segment_count) +
                  ":rows=" +
                  std::to_string(console.rows.size()));
  if (deterministic.deterministic_hash == 0 ||
      deterministic.deterministic_text.empty() ||
      deterministic.per_run_deterministic_hashes.size() !=
          2 ||
      deterministic.deterministic_line_count <= 0)
    return refuse(prefix + "DETERMINISTIC_SHAPE:lines=" +
                  std::to_string(
                      deterministic
                          .deterministic_line_count) +
                  ":per_run_hashes=" +
                  std::to_string(
                      deterministic
                          .per_run_deterministic_hashes
                          .size()));
  const bool per_run_equal =
      deterministic.per_run_deterministic_hashes[0] ==
      deterministic.per_run_deterministic_hashes[1];
  if (per_run_equal != deterministic.per_run_hashes_equal ||
      (deterministic.deterministic && !per_run_equal))
    return refuse(prefix + "DETERMINISM_INCONSISTENT:"
                           "deterministic=" +
                  bool_name(deterministic.deterministic) +
                  ":per_run_hashes_equal=" +
                  bool_name(
                      deterministic.per_run_hashes_equal) +
                  ":per_run_hashes_actually_equal=" +
                  bool_name(per_run_equal));

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> console_lines =
      advance26_detail::split_fixed_lines(console.text);
  const std::vector<std::string> det_lines =
      advance26_detail::split_fixed_lines(
          deterministic.deterministic_text);
  if (console_lines.size() != 8 ||
      static_cast<std::int64_t>(det_lines.size()) !=
          deterministic.deterministic_line_count)
    return refuse(prefix + "SECTION_LINE_COUNT:console=" +
                  std::to_string(console_lines.size()) +
                  ":deterministic=" +
                  std::to_string(det_lines.size()) +
                  ":declared_deterministic=" +
                  std::to_string(
                      deterministic
                          .deterministic_line_count) +
                  ":expected_console=8");
  for (const std::string& line : console_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "CONSOLE_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  for (const std::string& line : det_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix +
                    "DETERMINISTIC_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  // Console section shape: header, five segment rows
  // in chain order with OK links, footer carrying
  // the chain hash and formal=0.
  static const char* kSegmentNames[5] = {
      "genesis_canonical", "deterministic_report",
      "stream_counts", "terminal_table", "verdict_footer"};
  if (console_lines.front().rfind(
          "[HASH CHAIN CONSOLE VERIFY]", 0) != 0 ||
      console_lines.back().find("chain_verified=true") ==
          std::string::npos ||
      console_lines.back().find(
          advance21_detail::hex64(console.chain_hash)) ==
          std::string::npos ||
      console_lines.back().find(
          "formal_assets_present=0") == std::string::npos)
    return refuse(prefix + "CONSOLE_SECTION_SHAPE:header="
                  "\"" +
                  console_lines.front() + "\":footer=\"" +
                  console_lines.back() + "\"");
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string& row = console.rows[i];
    if (row != console_lines[i + 2] ||
        row.find(kSegmentNames[i]) == std::string::npos ||
        row.find(" OK ") == std::string::npos)
      return refuse(prefix + "CONSOLE_ROW_SHAPE:segment=" +
                    std::to_string(i) +
                    ":name=" + kSegmentNames[i] +
                    ":row=\"" + row + "\"");
  }
  if (console.hash != advance20_detail::fnv1a(console.text))
    return refuse(prefix + "CONSOLE_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(console.hash) +
                  ":fnv1a_text=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(console.text)));
  // Deterministic section shape: [1/3] then the
  // live-order exclusion marker, then [3/3], footer
  // formal=0 last inside the section.
  std::int64_t verdict_at = -1;
  std::int64_t progress_at = -1;
  std::int64_t determ_at = -1;
  for (std::size_t i = 0; i < det_lines.size(); ++i) {
    if (det_lines[i].rfind("[1/3 VERDICT]", 0) == 0)
      verdict_at = static_cast<std::int64_t>(i);
    if (det_lines[i].rfind(
            "[2/3 PROGRESS] excluded_from_deterministic_"
            "hash",
            0) == 0)
      progress_at = static_cast<std::int64_t>(i);
    if (det_lines[i].rfind("[3/3 DETERMINISM]", 0) == 0)
      determ_at = static_cast<std::int64_t>(i);
  }
  if (verdict_at < 0 || progress_at <= verdict_at ||
      determ_at <= progress_at ||
      det_lines.back().rfind("formal_assets_present=0 ",
                             0) != 0)
    return refuse(prefix + "DETERMINISTIC_SECTION_SHAPE:"
                           "verdict_at=" +
                  std::to_string(verdict_at) +
                  ":progress_excluded_at=" +
                  std::to_string(progress_at) +
                  ":determinism_at=" +
                  std::to_string(determ_at) + ":last_line=\"" +
                  det_lines.back() + "\"");
  if (deterministic.deterministic_hash !=
      advance20_detail::fnv1a(
          deterministic.deterministic_text))
    return refuse(prefix +
                  "DETERMINISTIC_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(
                      deterministic.deterministic_hash) +
                  ":fnv1a_text=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(
                          deterministic
                              .deterministic_text)));

  std::vector<std::string> merged;
  merged.push_back(fit_width(
      "[CHAIN+DETERMINISTIC MERGED] workers=1,4 "
      "sections=3 formal_assets_present=0",
      width));
  merged.push_back(fit_width(
      "[1/3 HASH CHAIN CONSOLE VERIFY] segments=5 "
      "link_ok=5 chain_hash=" +
          advance21_detail::hex64(console.chain_hash),
      width));
  for (const std::string& line : console_lines)
    merged.push_back(line);
  merged.push_back(fit_width(
      "[2/3 DETERMINISTIC REPORT] deterministic=" +
          std::string(bool_name(deterministic.deterministic)) +
          " deterministic_hash=" +
          advance21_detail::hex64(
              deterministic.deterministic_hash),
      width));
  for (const std::string& line : det_lines)
    merged.push_back(line);
  merged.push_back(fit_width(
      "[3/3 MERGED VERDICT] chain_hash=" +
          advance21_detail::hex64(console.chain_hash) +
          " deterministic_hash=" +
          advance21_detail::hex64(
              deterministic.deterministic_hash),
      width));
  // merged_hash covers every line above this point;
  // the scope is written on its own line so the
  // value is verifiable from the text alone.
  std::string preimage;
  for (const std::string& line : merged) {
    preimage += line;
    preimage += '\n';
  }
  const std::uint64_t merged_hash =
      advance20_detail::fnv1a(preimage);
  merged.push_back(fit_width(
      "merged_hash=" + advance21_detail::hex64(merged_hash) +
          " merged_hash_scope=lines_before_this_line"
          " deterministic=" +
          bool_name(deterministic.deterministic) +
          " per_run_hashes_equal=" +
          bool_name(per_run_equal),
      width));
  merged.push_back(fit_width(
      "formal_assets_present=0 real_gpu=NOT_VERIFIED",
      width));
  for (const std::string& line : merged)
    if (line.size() != width)
      return refuse(prefix + "MERGED_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":line=\"" + line + "\"");

  std::string text;
  for (const std::string& line : merged) {
    text += line;
    text += '\n';
  }
  out.console = console;
  out.deterministic = deterministic;
  out.text = text;
  out.line_count = static_cast<std::int64_t>(merged.size());
  out.console_line_count =
      static_cast<std::int64_t>(console_lines.size());
  out.deterministic_line_count =
      deterministic.deterministic_line_count;
  out.chain_hash = console.chain_hash;
  out.deterministic_hash = deterministic.deterministic_hash;
  out.merged_hash = merged_hash;
  out.deterministic_verdict = deterministic.deterministic;
  out.per_run_hashes_equal = per_run_equal;
  out.formal_assets_present = 0;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_CHAIN_DETERMINISTIC_MERGED workers=1,4"
      " sections=3 width=" +
      std::to_string(cfg.width) +
      " lines=" + std::to_string(out.line_count) +
      " console_lines=" +
      std::to_string(out.console_line_count) +
      " deterministic_lines=" +
      std::to_string(out.deterministic_line_count) +
      " segment_rows=5 link_ok=5 chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " merged_hash=" + advance21_detail::hex64(merged_hash) +
      " merged_hash_scope=lines_before_merged_hash_line"
      " text_hash=" + advance21_detail::hex64(out.hash) +
      " deterministic=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" + bool_name(per_run_equal) +
      " live_order_excluded=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Reports overload: build the advance31 chain, the
// advance32 console and the advance27 deterministic
// report from the same workers={1,4} reports, cross-
// check canonical hash + deterministic verdict
// between chain and report, then merge. Any other
// worker set refuses by name with no text.
inline ImportBatchChainDeterministicMerged
render_import_batch_chain_deterministic_merged(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchChainDeterministicMergedConfig& cfg =
        {}) {
  auto refuse = [](const std::string& error) {
    ImportBatchChainDeterministicMerged out;
    out.error = error;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_DETERMINISTIC_MERGED_";
  if (worker_counts != std::vector<int>({1, 4})) {
    std::string given;
    for (std::size_t i = 0; i < worker_counts.size(); ++i) {
      if (i > 0) given += ",";
      given += std::to_string(worker_counts[i]);
    }
    return refuse(prefix + "WORKERS_1_4_REQUIRED:given=" +
                  (given.empty() ? std::string("none")
                                 : given) +
                  ":expected=1,4");
  }
  if (cfg.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:formal_"
                           "assets_present=" +
                  std::to_string(cfg.formal_assets_present) +
                  ":expected=0");
  ImportBatchVerdictProgressDeterminismReportConfig
      report_cfg;
  report_cfg.width = cfg.width;
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          reports, worker_counts, report_cfg);
  if (!chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" + chain.error);
  if (chain.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:chain=" +
                  std::to_string(
                      chain.formal_assets_present) +
                  ":expected=0");
  ImportBatchHashChainConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  const ImportBatchHashChainConsole console =
      render_import_batch_hash_chain_console(chain,
                                            console_cfg);
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" +
                  console.error);
  const ImportBatchDeterministicReport deterministic =
      render_import_batch_deterministic_report(
          reports, worker_counts, report_cfg);
  if (!deterministic.ok())
    return refuse(prefix + "DETERMINISTIC_REFUSED:" +
                  deterministic.error);
  if (chain.canonical_hash !=
          deterministic.report.canonical_hash ||
      chain.deterministic != deterministic.deterministic ||
      console.chain_hash != chain.chain_hash)
    return refuse(prefix + "CHAIN_REPORT_DISAGREE:"
                           "chain_canonical_hash=" +
                  advance21_detail::hex64(
                      chain.canonical_hash) +
                  ":report_canonical_hash=" +
                  advance21_detail::hex64(
                      deterministic.report.canonical_hash) +
                  ":chain_deterministic=" +
                  advance20_detail::bool_name(
                      chain.deterministic) +
                  ":report_deterministic=" +
                  advance20_detail::bool_name(
                      deterministic.deterministic));
  return render_import_batch_chain_deterministic_merged(
      console, deterministic, cfg);
}

}  // namespace wf::milestone
