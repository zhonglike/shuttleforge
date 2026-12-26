// Shuttleforge M8-M11 advance, fortieth cut
// (2026-12-26, based on advance39). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, third round,
//      fresh class -- run_vbv_rotate3_fresh_encode()
//      is the advance29 rotation at index 11
//      (camera_fresh_rerender again, third round of
//      the four classes synthetic_static /
//      camera_motion / beach_v17 /
//      camera_fresh_rerender, after advance39's
//      index 10 beach_v17, closing the third round)
//      with tight_2p5m pinned (bitrate 2500000,
//      maxrate 2800000, bufsize 560000): the VBV
//      bound 3360000 exceeds the 3000000 window cap,
//      so guarantees_window_cap=false, written out
//      explicitly and dual-checked against both the
//      bound and the dry category summary
//      (advance29); a guarantees=true upgrade claim
//      or any other profile refuses by name
//      (GUARANTEES_UPGRADE_REFUSED, never upgraded).
//      Fresh-only: fresh_per_frame_rerender=true is
//      mandatory, the frame source must carry the
//      fresh_per_frame_rerender + synthetic +
//      not_advance26_tri_frames tokens, and derived
//      frames, a not_fresh token, a capture claim or
//      an advance26 tri-frame claim refuse by name
//      -- a per-frame re-render of a disclosed
//      synthetic CPU scene, never the advance26 tri
//      frames (reference only on every line).
//      Measured frame complexity is mandatory.
//      real_encode is explicit as in advance29-39
//      (true requires ffmpeg+libx264, false requires
//      observation_replay, either impersonation
//      refuses by name; the demo re-renders every
//      frame and runs the real ffmpeg encode, the
//      unit test replays an observation and says so,
//      real_encode=false). held = measured worst
//      sliding-1s window <= cap && PSNR >= floor; a
//      measured miss is held=false, not a refusal.
//      Legacy red 3031632 stays retained held=false
//      on every result, refusals included. Hardware
//      encode / real GPU NOT_VERIFIED.
//
//  M10+: advance39 eighteen-stage audit export
//      cross joined to a batch index export cross --
//      run_av_offset_svg_batch_multi3_batch_index_
//      cross() runs the advance39 chain (eighteen
//      stages), exports the batch index JSON to its
//      own directory (batch_index_export, read back
//      from disk), then crosses batch index x audit
//      export/entries (batch_index_audit_cross_
//      check): handed index bytes byte-equal to the
//      batch index, handed audit bytes byte-equal
//      to the audit export, entries field by field,
//      and the advance35 raw-artifacts cross-check
//      with no struct trusted for the JSON side
//      (exactly three mismatched localized
//      documents, mismatched=3, unaffected=2).
//      Twenty stages total. Any forged audit/index/
//      entry refuses by name with no lines, no
//      stages and no JSON (no half product); the
//      one-call run removes the index file it just
//      wrote if the cross-check refuses. Pure
//      file/data; real vsync / GPU / audio
//      NOT_VERIFIED.
//
//  AICL+: advance39 detail-merge event text joined
//      to the advance37 navigation sequence merge --
//      build_aicl_event_text_nav_merge() builds the
//      advance39 event text and the advance37 nav
//      sequence from the same step inputs, then
//      cross-checks them one-to-one: step/event
//      counts, sequence_hash, nav key/refusal/focus/
//      enter counts, every nav step (label/key/
//      focus before-after/expanded set/refusal)
//      against the inputs, and every event against
//      its nav step and the caller expected events
//      (event <-> text <-> nav step). The handed
//      nav sequence is also re-rendered from the
//      inputs and compared byte for byte. Output
//      text is the advance39 text verbatim plus one
//      nav line per step, a nav summary and an
//      a3_online_authorized=false footer last.
//      Missing / extra / duplicate / forged events
//      or nav steps refuse by name with no text.
//      AiPolicy is never widened, A3 online channel
//      still unauthorized (a3_online_authorized=
//      false, asserted offline in the demo:
//      online_allowed=false, authorize=
//      AiOnlineDenied), not done, no GUI.
//
//  M11+: advance39 full-segment chain verification
//      joined to the deterministic report tail --
//      render_import_batch_chain_full_deterministic_
//      tail() takes the advance39 chain-full result
//      plus the five chain segments and the
//      advance27 deterministic report, re-verifies
//      every segment (name/order, prev linkage,
//      payload, recomputed hash, final hash ==
//      chain_hash) through the advance31 verifier,
//      re-renders the advance39 text byte for byte,
//      crosses deterministic_hash / per-run hashes /
//      formal count against the deterministic
//      report, then appends the deterministic
//      report tail lines and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written out).
//      Tampering any segment, text, hash or footer
//      refuses by name with no text; the verify
//      overload cross-checks a handed-in text byte
//      for byte. The reports overload builds both
//      sides from the same workers={1,4} reports
//      (the demo produces them with the real
//      std::thread pool, twice, and asserts the
//      merged text and hash are identical across
//      rounds, formal=0). Pure text over caller
//      reports; real GPU NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance39.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, third round,
// camera_fresh_rerender class, tight_2p5m pinned,
// guarantees=false (bound 3360000 > cap 3000000),
// fresh-only, never the advance26 tri frames.
inline constexpr std::int64_t
    kVbvRotate3FreshBitrateBps = 2'500'000;
inline constexpr std::int64_t
    kVbvRotate3FreshMaxrateBps = 2'800'000;
inline constexpr std::int64_t
    kVbvRotate3FreshBufsizeBits = 560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotate3FreshBoundBps =
    kVbvRotate3FreshMaxrateBps +
    kVbvRotate3FreshBufsizeBits;
inline constexpr const char* kVbvRotate3FreshProfile =
    "tight_2p5m";
inline constexpr const char*
    kVbvRotate3FreshNotTriToken =
        "not_advance26_tri_frames";
inline constexpr const char*
    kVbvRotate3FreshNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate3FreshEncodeInput {
  VbvRotateEncodeObservation obs;
  // Fresh-only this cut: must stay true. A derived
  // claim (false) refuses by name; there is no
  // derived mode at rotation index 11.
  bool fresh_per_frame_rerender = true;
  // Measured frame complexity over complexity_pairs
  // consecutive frame pairs (mean|frame diff|+0.01,
  // the advance26 statistic). Mandatory, pairs ==
  // frames-1, 0.009 <= min <= mean <= peak <= 255.
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 0.0;
  std::int64_t complexity_pairs = 0;
};

struct VbvRotate3FreshEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 11
  std::string profile_name = kVbvRotate3FreshProfile;
  bool real_encode = false;
  bool fresh_per_frame_rerender = true;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000, and
  // an upgrade claim refuses instead of flipping it.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate3FreshBoundBps;
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 0.0;
  std::int64_t complexity_pairs = 0;
  bool complexity_measured = false;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Dry batch + camera_fresh_rerender spot-check
// observation at rotation index 11 (third round)
// and tight_2p5m. Profile/guarantees-upgrade/
// disclosure/replay shape refuses by name here;
// everything else (dry batch, category, encoder
// honesty, guarantees dual check against bound AND
// dry summary, held verdict) is the advance29
// layer at rotation index 11, wrapped by name.
inline VbvRotate3FreshEncode run_vbv_rotate3_fresh_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotate3FreshEncodeInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  const VbvRotateEncodeObservation& obs = in.obs;
  VbvRotate3FreshEncode out;
  out.real_encode = obs.real_encode;
  out.fresh_per_frame_rerender =
      in.fresh_per_frame_rerender;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rotate = VbvDryBatchRotateEncode{};
    out.held = false;
    out.window_within_cap = false;
    out.psnr_above_floor = false;
    out.guarantees_window_cap = false;
    out.complexity_mean = 0.0;
    out.complexity_peak = 0.0;
    out.complexity_min = 0.0;
    out.complexity_pairs = 0;
    out.complexity_measured = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "M9_ROTATE3_FRESH_ENCODE_";
  if (vbv_rotate_category(11) != kVbvFreshCameraCategory)
    return refuse(prefix + "ROTATION_DRIFT:index=11:selected=" +
                  vbv_rotate_category(11) +
                  ":expected=camera_fresh_rerender");
  if (obs.category != kVbvFreshCameraCategory)
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=11:selected="
                           "camera_fresh_rerender"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate3FreshBitrateBps ||
      obs.maxrate_bps != kVbvRotate3FreshMaxrateBps ||
      obs.bufsize_bits != kVbvRotate3FreshBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate3FreshProfile) +
                  ":bitrate_bps=" +
                  std::to_string(obs.bitrate_bps) +
                  ":maxrate_bps=" +
                  std::to_string(obs.maxrate_bps) +
                  ":bufsize_bits=" +
                  std::to_string(obs.bufsize_bits) +
                  ":window_cap_bps=" +
                  std::to_string(obs.window_cap_bps) +
                  ":expected=2500000/2800000/560000/3000000");
  if (obs.guarantees_window_cap)
    return refuse(prefix + "GUARANTEES_UPGRADE_REFUSED:"
                           "category=camera_fresh_rerender"
                           ":profile=tight_2p5m"
                           ":vbv_bound_bps=3360000"
                           ":window_cap_bps=3000000"
                           ":bound_exceeds_cap=true"
                           ":guarantees_window_cap=false"
                           ":guarantees_dual_checked="
                           "bound+dry_summary"
                           ":never_upgraded=true");
  if (obs.real_encode &&
      obs.encoder == "observation_replay")
    return refuse(prefix + "REPLAY_POSES_AS_REAL:"
                           "real_encode=true"
                           ":encoder=observation_replay"
                           ":a replayed observation never "
                           "poses as a real ffmpeg encode");
  if (!obs.real_encode &&
      (obs.encoder.find("ffmpeg") != std::string::npos ||
       obs.encoder.find("libx264") != std::string::npos))
    return refuse(prefix + "REAL_ENCODER_WITHOUT_REAL_"
                           "ENCODE:real_encode=false"
                           ":encoder=" +
                  obs.encoder +
                  ":expected=observation_replay");
  // Fresh-only disclosure. Impersonation (advance26
  // tri frames / capture) is named before a merely
  // missing token; negated tokens are disclosures.
  if (!in.fresh_per_frame_rerender)
    return refuse(prefix + "FRAME_SOURCE_NOT_FRESH:"
                           "fresh_per_frame_rerender=false"
                           ":rotation_index=11 is fresh-only"
                           ":derived frames never enter "
                           "the third-round fresh slot");
  const std::string& src = obs.frame_source;
  const bool has_not_tri =
      src.find(kVbvRotate3FreshNotTriToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate3FreshNotFreshToken) !=
      std::string::npos;
  const bool tri_claim =
      (src.find("advance26") != std::string::npos &&
       src.find("not_advance26") == std::string::npos) ||
      (src.find("tri_frames") != std::string::npos &&
       !has_not_tri) ||
      (src.find("tri_vulkan") != std::string::npos &&
       src.find("not_tri") == std::string::npos);
  if (tri_claim)
    return refuse(prefix + "FRAME_SOURCE_ADVANCE26_TRI_"
                           "CLAIM:frame_source=" +
                  src +
                  ":per-frame re-rendered synthetic "
                  "CPU scene frames never pose as the "
                  "advance26 tri frames");
  const bool capture_claim =
      (src.find("original_capture") != std::string::npos &&
       src.find("not_original_capture") ==
           std::string::npos) ||
      (src.find("camera_capture") != std::string::npos &&
       src.find("not_camera_capture") ==
           std::string::npos) ||
      src.find("real_capture") != std::string::npos ||
      src.find("original_frames") != std::string::npos;
  if (capture_claim)
    return refuse(prefix + "FRAME_SOURCE_CAPTURE_CLAIM:"
                           "frame_source=" +
                  src +
                  ":synthetic CPU per-frame re-render "
                  "never poses as a capture");
  if (has_not_fresh)
    return refuse(prefix + "FRAME_SOURCE_MODE_CONFLICT:"
                           "fresh_per_frame_rerender=true"
                           ":frame_source=" +
                  src + ":carries not_fresh token");
  if (src.find("derived") != std::string::npos &&
      src.find("not_derived") == std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_DERIVED_CONFLICT:"
                           "fresh_per_frame_rerender=true"
                           ":frame_source=" +
                  src);
  if (src.find("fresh_per_frame_rerender") ==
          std::string::npos ||
      src.find("synthetic") == std::string::npos ||
      src.find("cpu") == std::string::npos || !has_not_tri)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  src +
                  ":must carry fresh_per_frame_"
                  "rerender+synthetic+cpu+" +
                  kVbvRotate3FreshNotTriToken);
  const bool any_complexity = in.complexity_pairs != 0 ||
                              in.complexity_mean != 0.0 ||
                              in.complexity_peak != 0.0 ||
                              in.complexity_min != 0.0;
  if (!any_complexity)
    return refuse(prefix + "COMPLEXITY_MISSING:fresh mode "
                           "must measure frame complexity "
                           "(mean/peak/min, pairs=frames-1)");
  if (!std::isfinite(in.complexity_mean) ||
      !std::isfinite(in.complexity_peak) ||
      !std::isfinite(in.complexity_min) ||
      in.complexity_pairs != obs.frames - 1 ||
      in.complexity_min < 0.009 ||
      in.complexity_mean < in.complexity_min ||
      in.complexity_peak < in.complexity_mean ||
      in.complexity_peak > 255.0)
    return refuse(prefix + "COMPLEXITY_SHAPE_INVALID:mean=" +
                  fmt_fixed(in.complexity_mean, 4) +
                  ":peak=" +
                  fmt_fixed(in.complexity_peak, 4) +
                  ":min=" + fmt_fixed(in.complexity_min, 4) +
                  ":pairs=" +
                  std::to_string(in.complexity_pairs) +
                  ":frames=" + std::to_string(obs.frames) +
                  ":expected=pairs=frames-1,"
                  "0.009<=min<=mean<=peak<=255");

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 11, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != kVbvFreshCameraCategory ||
      rotate.rotation_index != 11 ||
      rotate.vbv_bound_bps != kVbvRotate3FreshBoundBps ||
      rotate.guarantees_window_cap ||
      rotate.legacy_failure_window_bps != 3'031'632 ||
      rotate.legacy_held || !rotate.legacy_retained)
    return refuse(prefix + "ROTATE_SHAPE:selected=" +
                  rotate.selected_category +
                  ":vbv_bound_bps=" +
                  std::to_string(rotate.vbv_bound_bps) +
                  ":guarantees_window_cap=" +
                  bool_name(rotate.guarantees_window_cap) +
                  ":expected=camera_fresh_rerender/"
                  "3360000/false");

  out.held = rotate.held;
  out.window_within_cap = rotate.window_within_cap;
  out.psnr_above_floor = rotate.psnr_above_floor;
  out.guarantees_window_cap = false;
  out.complexity_mean = in.complexity_mean;
  out.complexity_peak = in.complexity_peak;
  out.complexity_min = in.complexity_min;
  out.complexity_pairs = in.complexity_pairs;
  out.complexity_measured = true;
  out.lines = rotate.lines;
  out.rotate = std::move(rotate);
  out.lines.push_back(
      "M9_ROTATE3_FRESH_ENCODE rotation_index=11"
      " rotation_round=3"
      " selected_category=camera_fresh_rerender"
      " profile=tight_2p5m frame_source=" +
      obs.frame_source +
      " fresh_per_frame_rerender=true synthetic=true"
      " cpu_scene=true derived=false capture=false"
      " advance26_tri_frames=false"
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " bitrate_bps=2500000 maxrate_bps=2800000"
      " bufsize_bits=560000 vbv_bound_bps=3360000"
      " window_cap_bps=3000000 bound_exceeds_cap=true"
      " guarantees_window_cap=false"
      " guarantees_dual_checked=bound+dry_summary"
      " never_upgraded=true"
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
      " complexity_measured=true"
      " complexity_mean=" + fmt_fixed(in.complexity_mean, 4) +
      " complexity_peak=" + fmt_fixed(in.complexity_peak, 4) +
      " complexity_min=" + fmt_fixed(in.complexity_min, 4) +
      " complexity_pairs=" +
      std::to_string(in.complexity_pairs) +
      " reference_advance26_mean=" +
      fmt_fixed(kVbvFreshComplexityMean, 4) +
      " reference_advance26_peak=" +
      fmt_fixed(kVbvFreshComplexityPeak, 4) +
      " reference_advance26_window_bps=" +
      std::to_string(kVbvFreshWindowBps) +
      " reference_advance26_psnr_db=" +
      fmt_fixed(kVbvFreshPsnrDb, 2) +
      " reference_only=true"
      " held=" + bool_name(out.held) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.rotate.hash);
  h = hash_str(h, out.profile_name);
  h = hash_mix(h, 11u);  // rotation_index, third round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=false
  h = hash_mix(h, 4u);  // fresh_per_frame_rerender=true
  h = hash_double_milli(h, in.complexity_mean);
  h = hash_double_milli(h, in.complexity_peak);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance39 eighteen-stage audit export cross joined
// to a batch index export cross-check: batch index
// read back from disk, then index x audit/entries
// crossed from the raw bytes (twenty stages total).
struct AvOffsetSvgBatchMulti3BatchIndexCross {
  std::string error;  // "" when chain + index held
  AvOffsetSvgBatchMulti3AuditExportCross base;  // adv39
  AvOffsetSvgBatchMulti3AuditCrossCheck cross;  // adv35
  std::string audit_json;  // empty on refusal
  std::string index_json;  // empty on refusal
  // Pinned twenty-stage list on success (advance39
  // eighteen, then batch_index_export,
  // batch_index_audit_cross_check). Empty on refusal.
  std::vector<std::string> stages;
  std::int64_t document_count = 0;
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::int64_t hash_checked = 0;
  std::int64_t peak_checked = 0;
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;
  std::uint64_t audit_hash = 0;
  std::uint64_t index_hash = 0;
  std::uint64_t batch_hash = 0;
  std::string tamper_error;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
av_offset_svg_batch_multi3_batch_index_cross_stages() {
  static const std::vector<std::string> kStages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check_artifacts",
      "reverify",      "audit_json_export",
      "audit_json_cross_check", "batch_export",
      "batch_index_json", "batch_index_cross_check",
      "audit_export",  "audit_index_entries_cross_check",
      "batch_index_export",
      "batch_index_audit_cross_check"};
  return kStages;
}

// Held advance39 result + handed-in audit JSON,
// index JSON and entries -> byte equality against
// the audit export/batch index, entry-by-entry
// agreement, then the advance35 raw-artifacts
// cross-check. Any forged audit/index/entry
// refuses by name with no lines/stages/JSON.
inline AvOffsetSvgBatchMulti3BatchIndexCross
cross_check_av_offset_svg_batch_multi3_batch_index_cross(
    AvOffsetSvgBatchMulti3AuditExportCross base,
    const std::string& audit_json,
    const std::string& index_json,
    const std::vector<AvOffsetSvgBatchEntry>& entries) {
  using namespace advance17_detail;
  using advance20_detail::fmt_fixed;
  AvOffsetSvgBatchMulti3BatchIndexCross out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.cross = AvOffsetSvgBatchMulti3AuditCrossCheck{};
    out.audit_json.clear();
    out.index_json.clear();
    out.stages.clear();
    out.document_count = 0;
    out.localized_ids.clear();
    out.localized_index_positions.clear();
    out.tamper_offsets.clear();
    out.mismatched = 0;
    out.unaffected = 0;
    out.hash_checked = 0;
    out.peak_checked = 0;
    out.total_bytes = 0;
    out.verify_hash = 0;
    out.audit_hash = 0;
    out.index_hash = 0;
    out.batch_hash = 0;
    out.tamper_error.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "AUDIT_EXPORT_CROSS_REFUSED:" +
                  out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages !=
          av_offset_svg_batch_multi3_audit_export_cross_stages() ||
      out.base.mismatched != 3 ||
      out.base.localized_ids.size() != 3 ||
      out.base.document_count < 4 ||
      out.base.unaffected != out.base.document_count - 3)
    return refuse(prefix + "BASE_SHAPE:stages=" +
                  std::to_string(out.base.stages.size()) +
                  ":documents=" +
                  std::to_string(out.base.document_count) +
                  ":mismatched=" +
                  std::to_string(out.base.mismatched) +
                  ":expected=18 stages,documents>=4,"
                  "mismatched=3");
  if (audit_json.empty() || index_json.empty() ||
      entries.empty())
    return refuse(prefix + "ARTIFACT_EMPTY:audit_bytes=" +
                  std::to_string(audit_json.size()) +
                  ":index_bytes=" +
                  std::to_string(index_json.size()) +
                  ":entries=" + std::to_string(entries.size()));
  auto first_diff = [](const std::string& a,
                       const std::string& b) {
    std::size_t diff = 0;
    while (diff < a.size() && diff < b.size() &&
           a[diff] == b[diff])
      ++diff;
    return diff;
  };
  if (index_json != out.base.index_json)
    return refuse(prefix + "INDEX_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(index_json.size()) +
                  ":batch_index_bytes=" +
                  std::to_string(out.base.index_json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(first_diff(
                      index_json, out.base.index_json)));
  if (audit_json != out.base.audit_json)
    return refuse(prefix + "AUDIT_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(audit_json.size()) +
                  ":audit_export_bytes=" +
                  std::to_string(out.base.audit_json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(first_diff(
                      audit_json, out.base.audit_json)));
  if (static_cast<std::int64_t>(entries.size()) !=
      out.base.document_count)
    return refuse(prefix + "ENTRIES_SHAPE:entries=" +
                  std::to_string(entries.size()) +
                  ":expected=" +
                  std::to_string(out.base.document_count));
  for (std::size_t i = 0; i < entries.size(); ++i) {
    const AvOffsetSvgBatchEntry& e = entries[i];
    const AvOffsetSvgBatchEntry& c =
        out.base.base.batch.entries[i];
    if (e.id != c.id || e.file_name != c.file_name ||
        e.bytes != c.bytes || e.hash != c.hash ||
        fmt_fixed(e.peak_ms, 3) != fmt_fixed(c.peak_ms, 3) ||
        fmt_fixed(e.peak_t_s, 3) != fmt_fixed(c.peak_t_s, 3) ||
        e.peak_bucket_index != c.peak_bucket_index ||
        e.label != c.label)
      return refuse(prefix + "ENTRY_DISAGREE:slot=" +
                    std::to_string(i) + ":id=" + e.id +
                    ":file=" + e.file_name +
                    ":bytes=" + std::to_string(e.bytes) +
                    ":hash=" + advance21_detail::hex64(e.hash) +
                    ":expected=" + c.id + "/" + c.file_name +
                    "/" + std::to_string(c.bytes) + "/" +
                    advance21_detail::hex64(c.hash));
  }
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = audit_json;
  artifacts.index_json = index_json;
  artifacts.entries = entries;
  artifacts.expected_verify_hash = out.base.verify_hash;
  AvOffsetSvgBatchMulti3AuditCrossCheck cross =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          artifacts);
  if (!cross.ok())
    return refuse(prefix + "AUDIT_ARTIFACTS_REFUSED:" +
                  cross.error);
  if (cross.document_count != out.base.document_count ||
      cross.mismatched != 3 ||
      cross.unaffected != out.base.unaffected ||
      cross.localized_ids != out.base.localized_ids ||
      cross.localized_index_positions !=
          out.base.localized_index_positions ||
      cross.tamper_offsets != out.base.tamper_offsets ||
      cross.total_bytes != out.base.total_bytes ||
      cross.verify_hash != out.base.verify_hash ||
      cross.audit_hash != out.base.audit_hash ||
      cross.index_hash != out.base.index_hash ||
      cross.hash_checked != out.base.document_count ||
      cross.peak_checked != out.base.document_count)
    return refuse(prefix + "CROSS_SHAPE:documents=" +
                  std::to_string(cross.document_count) +
                  ":mismatched=" +
                  std::to_string(cross.mismatched) +
                  ":hash_checked=" +
                  std::to_string(cross.hash_checked) +
                  ":peak_checked=" +
                  std::to_string(cross.peak_checked) +
                  ":expected=" +
                  std::to_string(out.base.document_count) +
                  "/3/all/all");

  out.cross = cross;
  out.audit_json = audit_json;
  out.index_json = index_json;
  out.stages =
      av_offset_svg_batch_multi3_batch_index_cross_stages();
  out.document_count = out.base.document_count;
  out.localized_ids = out.base.localized_ids;
  out.localized_index_positions =
      out.base.localized_index_positions;
  out.tamper_offsets = out.base.tamper_offsets;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.hash_checked = cross.hash_checked;
  out.peak_checked = cross.peak_checked;
  out.total_bytes = out.base.total_bytes;
  out.verify_hash = out.base.verify_hash;
  out.audit_hash = out.base.audit_hash;
  out.index_hash = out.base.index_hash;
  out.batch_hash = out.base.batch_hash;
  out.tamper_error = out.base.tamper_error;
  for (const std::string& line : out.base.lines)
    out.lines.push_back(line);
  for (const std::string& line : cross.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS_STAGE "
        "stage=" +
        stage + " ok=true");
  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  std::string document_ids;
  for (const AvOffsetSvgBatchEntry& e : entries) {
    if (!document_ids.empty()) document_ids += ",";
    document_ids += e.id;
  }
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check,"
      "batch_export,batch_index_json,"
      "batch_index_cross_check,audit_export,"
      "audit_index_entries_cross_check,batch_index_export,"
      "batch_index_audit_cross_check"
      " document_ids=" +
      document_ids +
      " index_schema=" +
      std::string(kAvOffsetSvgBatchIndexSchema) +
      " index_bytes=" + std::to_string(out.index_json.size()) +
      " index_bytes_equal_batch=true"
      " audit_schema=" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      " audit_bytes=" + std::to_string(out.audit_json.size()) +
      " audit_bytes_equal_export=true"
      " entries_checked=" + std::to_string(entries.size()) +
      " hash_checked=" + std::to_string(out.hash_checked) +
      " peak_checked=" + std::to_string(out.peak_checked) +
      " localized_ids=" + join_ids(out.localized_ids) +
      " localized_index_positions=" +
      std::to_string(out.localized_index_positions[0]) + "," +
      std::to_string(out.localized_index_positions[1]) + "," +
      std::to_string(out.localized_index_positions[2]) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " total_bytes=" + std::to_string(out.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.verify_hash) +
      " audit_hash=" + advance21_detail::hex64(out.audit_hash) +
      " index_hash=" + advance21_detail::hex64(out.index_hash) +
      " batch_hash=" + advance21_detail::hex64(out.batch_hash) +
      " artifacts_trusted_structs=false"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.base.hash);
  h = hash_mix(h, cross.hash);
  h = hash_mix(h, out.audit_hash);
  h = hash_mix(h, out.index_hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full chain in one call: advance39 eighteen stages
// (chain/batch/audit dirs), then the batch index
// export into index_dir/index.json (never clobbering
// an existing file), read back and crossed against
// the audit export/entries. Any refusal leaves no
// lines/stages/JSON; the index file written by this
// call is removed if the cross-check refuses.
inline AvOffsetSvgBatchMulti3BatchIndexCross
run_av_offset_svg_batch_multi3_batch_index_cross(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& chain_dir,
    const std::filesystem::path& batch_dir,
    const std::filesystem::path& audit_dir,
    const std::filesystem::path& index_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_BATCH_INDEX_CROSS_";
  AvOffsetSvgBatchMulti3AuditExportCross base =
      run_av_offset_svg_batch_multi3_audit_export_cross(
          items, chain_dir, batch_dir, audit_dir, cfg);
  if (!base.ok()) {
    AvOffsetSvgBatchMulti3BatchIndexCross out;
    out.error = prefix + "AUDIT_EXPORT_CROSS_REFUSED:" +
                base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path index_path =
      index_dir / "index.json";
  std::error_code ec;
  if (std::filesystem::exists(index_path, ec)) {
    AvOffsetSvgBatchMulti3BatchIndexCross out;
    out.error = prefix + "BATCH_INDEX_EXPORT_TARGET_EXISTS:"
                         "path=" +
                index_path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(index_dir, ec);
  {
    std::ofstream out_file(index_path,
                           std::ios::binary | std::ios::trunc);
    if (out_file) out_file << base.index_json;
    if (!out_file) {
      std::filesystem::remove(index_path, ec);
      AvOffsetSvgBatchMulti3BatchIndexCross out;
      out.error = prefix + "BATCH_INDEX_EXPORT_WRITE_FAILED:"
                           "path=" +
                  index_path.string();
      out.base = std::move(base);
      return out;
    }
  }
  std::string index_on_disk;
  {
    std::ifstream in(index_path, std::ios::binary);
    if (in)
      index_on_disk.assign(
          std::istreambuf_iterator<char>(in),
          std::istreambuf_iterator<char>());
    if (!in || index_on_disk.empty()) {
      std::filesystem::remove(index_path, ec);
      AvOffsetSvgBatchMulti3BatchIndexCross out;
      out.error = prefix + "BATCH_INDEX_READ_FAILED:path=" +
                  index_path.string();
      out.base = std::move(base);
      return out;
    }
  }
  const std::string audit_json = base.audit_json;
  const std::vector<AvOffsetSvgBatchEntry> entries =
      base.base.batch.entries;
  AvOffsetSvgBatchMulti3BatchIndexCross out =
      cross_check_av_offset_svg_batch_multi3_batch_index_cross(
          std::move(base), audit_json, index_on_disk, entries);
  if (!out.ok()) std::filesystem::remove(index_path, ec);
  return out;
}

// ============================ AICL+ =========================
// Advance39 detail-merge event text joined to the
// advance37 navigation sequence merge: events in
// the text correspond one-to-one with nav steps,
// nav tail lines appended, a3 footer last.
struct AiclEventTextNavMergeConfig {
  int width = 100;
  bool ai_policy_widened = false;
};

struct AiclEventTextNavMerge {
  std::string error;  // "" when text and nav agree
  AiclDetailMergeEventText base;       // advance39
  AiclMergedTextNavSequence nav;       // advance37
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t at_end_refusals = 0;
  std::int64_t at_start_refusals = 0;
  std::int64_t no_next_error_refusals = 0;
  std::int64_t enter_refusals = 0;
  std::uint64_t sequence_hash = 0;
  // Advance39 text verbatim + one nav line per step
  // + nav summary + a3 footer last, every line
  // exactly cfg.width. Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t nav_line_count = 0;  // advance37 lines
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance39 event text against
// one held advance37 nav sequence over the same
// step inputs. Any missing / extra / duplicate /
// forged event, nav step or text byte refuses by
// name with no text and no lines.
inline AiclEventTextNavMerge
cross_check_aicl_event_text_nav_merge(
    const AiclDetailMergeEventText& base,
    const AiclMergedTextNavSequence& nav,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventTextNavMergeConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclEventTextNavMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    AiclDetailMergeEventText fresh_base;
    out.base = std::move(fresh_base);
    out.nav = AiclMergedTextNavSequence{};
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.key_steps = 0;
    out.refusal_steps = 0;
    out.focus_moves = 0;
    out.enter_toggles = 0;
    out.at_end_refusals = 0;
    out.at_start_refusals = 0;
    out.no_next_error_refusals = 0;
    out.enter_refusals = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.nav_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_EVENT_TEXT_NAV_MERGE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:event text nav "
                  "merge never widens AiPolicy (A3 "
                  "unauthorized)");
  if (cfg.width < kAiclPanelExpandedMarkerMinWidth ||
      cfg.width > kAiclPanelExpandedMarkerMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kAiclPanelExpandedMarkerMinWidth) +
                  ".." +
                  std::to_string(
                      kAiclPanelExpandedMarkerMaxWidth));
  if (!base.ok())
    return refuse(prefix + "EVENT_TEXT_REFUSED:" + base.error);
  if (!nav.ok())
    return refuse(prefix + "NAV_SEQUENCE_REFUSED:" + nav.error);
  if (base.ai_policy_widened || base.a3_online_authorized ||
      nav.ai_policy_widened || nav.a3_online_authorized ||
      nav.nav.ai_policy_widened ||
      nav.nav.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  if (steps < 2 || base.step_count != steps ||
      nav.step_count != steps ||
      nav.nav.step_count != steps ||
      static_cast<std::int64_t>(nav.nav.steps.size()) !=
          steps ||
      base.event_count != nav.event_count ||
      base.sequence_hash != nav.sequence_hash ||
      base.detail_merge.key_steps != nav.key_steps ||
      base.detail_merge.refusal_steps != nav.refusal_steps ||
      base.detail_merge.focus_moves != nav.focus_moves ||
      base.detail_merge.enter_toggles != nav.enter_toggles)
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":base_steps=" +
                  std::to_string(base.step_count) +
                  ":nav_steps=" +
                  std::to_string(nav.step_count) +
                  ":base_events=" +
                  std::to_string(base.event_count) +
                  ":nav_events=" +
                  std::to_string(nav.event_count) +
                  ":sequence_hash_equal=" +
                  advance20_detail::bool_name(
                      base.sequence_hash == nav.sequence_hash));
  if (base.hash != advance20_detail::fnv1a(base.text))
    return refuse(prefix + "EVENT_TEXT_HASH_DISAGREE:declared=" +
                  advance21_detail::hex64(base.hash));
  // Re-render the nav sequence from the inputs: a
  // forged nav text/count/hash refuses here.
  AiclMergedTextNavSequenceConfig nav_cfg;
  nav_cfg.width = cfg.width;
  nav_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclMergedTextNavSequence expected_nav =
      build_aicl_merged_text_nav_sequence(inputs, nav_cfg);
  if (!expected_nav.ok())
    return refuse(prefix + "NAV_RERENDER_REFUSED:" +
                  expected_nav.error);
  if (nav.text != expected_nav.text ||
      nav.hash != expected_nav.hash ||
      nav.line_count != expected_nav.line_count ||
      nav.key_steps != expected_nav.key_steps ||
      nav.refusal_steps != expected_nav.refusal_steps ||
      nav.focus_moves != expected_nav.focus_moves ||
      nav.enter_toggles != expected_nav.enter_toggles ||
      nav.at_end_refusals != expected_nav.at_end_refusals ||
      nav.at_start_refusals !=
          expected_nav.at_start_refusals ||
      nav.no_next_error_refusals !=
          expected_nav.no_next_error_refusals ||
      nav.enter_refusals != expected_nav.enter_refusals)
    return refuse(prefix + "NAV_TEXT_DISAGREE:handed_bytes=" +
                  std::to_string(nav.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected_nav.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(nav.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected_nav.hash));
  // The nav sequence embedded in the advance39
  // detail merge must be this same sequence.
  const AiclMergedTextNavSequence& embedded =
      base.detail_merge.nav_sequence;
  if (embedded.text != nav.text || embedded.hash != nav.hash ||
      embedded.step_count != nav.step_count ||
      embedded.event_count != nav.event_count ||
      embedded.sequence_hash != nav.sequence_hash)
    return refuse(prefix + "NAV_EMBEDDED_DISAGREE:embedded_"
                           "hash=" +
                  advance21_detail::hex64(embedded.hash) +
                  ":nav_hash=" +
                  advance21_detail::hex64(nav.hash));

  // Per-step one-to-one: nav step <-> input <->
  // expected events <-> event-text events.
  const std::vector<AiclDetailDiffMergedEvent>& events =
      base.event_text.merge.events;
  std::set<std::string> seen_events;
  std::vector<std::string> tail;
  std::size_t cursor = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedStepInput& in = inputs[i].merged;
    const AiclMarkerKeyboardNavStep& step = nav.nav.steps[i];
    const std::string at = ":step=" + in.nav.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + in.nav.key;
    if (step.label != in.nav.label || step.key != in.nav.key ||
        step.focused_before != in.nav.focused_before ||
        step.focused_after != in.nav.focused_after ||
        step.expanded_ids != in.nav.expected_expanded_ids ||
        step.refusal_error != in.nav.refusal_error ||
        step.refused != !in.nav.refusal_error.empty() ||
        base.event_text.steps[i].label != in.nav.label ||
        base.event_text.steps[i].key != in.nav.key)
      return refuse(prefix + "NAV_STEP_DISAGREE" + at +
                    ":nav=" + step.label + "/" + step.key +
                    ":focus=" + step.focused_before + ">" +
                    step.focused_after +
                    ":refusal=" + step.refusal_error);
    std::vector<std::string> step_verbatim;
    while (cursor < events.size() &&
           events[cursor].step_index ==
               static_cast<std::int64_t>(i)) {
      const AiclDetailDiffMergedEvent& e = events[cursor];
      if (!seen_events
               .insert(std::to_string(e.step_index) + ":" +
                       e.event)
               .second)
        return refuse(prefix + "EVENT_DUPLICATE" + at +
                      ":seq=" + std::to_string(e.sequence) +
                      ":event=" + e.event);
      if (e.sequence != static_cast<std::int64_t>(cursor) + 1 ||
          e.step_label != step.label || e.key != step.key)
        return refuse(prefix + "EVENT_NAV_DISAGREE" + at +
                      ":seq=" + std::to_string(e.sequence) +
                      ":event_step=" + e.step_label +
                      ":nav_step=" + step.label);
      step_verbatim.push_back(e.event);
      ++cursor;
    }
    if (step_verbatim != inputs[i].expected_events)
      return refuse(prefix + "EXPECTED_EVENTS_DISAGREE" + at +
                    ":events=" +
                    std::to_string(step_verbatim.size()) +
                    ":expected=" +
                    std::to_string(inputs[i].expected_events.size()));
    tail.push_back(
        "nav i=" + std::to_string(i) + " " + step.label +
        " key=" + step.key + " focus=" +
        (step.focused_before.empty() ? std::string("none")
                                     : step.focused_before) +
        ">" + step.focused_after +
        " exp=" + std::to_string(step.expanded_ids.size()) +
        " ref=" + (step.refused ? "1" : "0") +
        " ev=" + std::to_string(step_verbatim.size()));
  }
  if (cursor != events.size())
    return refuse(prefix + "EVENT_STEP_UNRENDERED:rendered=" +
                  std::to_string(cursor) +
                  ":events=" + std::to_string(events.size()));

  tail.push_back("nav_merge steps=" + std::to_string(steps) +
                 " events=" + std::to_string(events.size()) +
                 " key=" + std::to_string(nav.key_steps) +
                 " refusal=" +
                 std::to_string(nav.refusal_steps) +
                 " focus_moves=" +
                 std::to_string(nav.focus_moves) +
                 " enter=" +
                 std::to_string(nav.enter_toggles));
  tail.push_back(
      "event_text_nav_merge_one_to_one "
      "a3_online_authorized=false gui=false");
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::string text = base.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.base = base;
  out.nav = nav;
  out.step_count = steps;
  out.event_count = base.event_count;
  out.detail_steps = base.detail_steps;
  out.detail_blocks = base.detail_blocks;
  out.max_expanded = base.max_expanded;
  out.key_steps = nav.key_steps;
  out.refusal_steps = nav.refusal_steps;
  out.focus_moves = nav.focus_moves;
  out.enter_toggles = nav.enter_toggles;
  out.at_end_refusals = nav.at_end_refusals;
  out.at_start_refusals = nav.at_start_refusals;
  out.no_next_error_refusals = nav.no_next_error_refusals;
  out.enter_refusals = nav.enter_refusals;
  out.sequence_hash = base.sequence_hash;
  out.text = text;
  out.base_line_count = base.line_count;
  out.nav_line_count = nav.line_count;
  out.line_count = base.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  for (const std::string& line : nav.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_EVENT_TEXT_NAV_MERGE steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " key_steps=" + std::to_string(out.key_steps) +
      " refusal_steps=" + std::to_string(out.refusal_steps) +
      " focus_moves=" + std::to_string(out.focus_moves) +
      " enter_toggles=" + std::to_string(out.enter_toggles) +
      " at_end_refusals=" +
      std::to_string(out.at_end_refusals) +
      " at_start_refusals=" +
      std::to_string(out.at_start_refusals) +
      " no_next_error_refusals=" +
      std::to_string(out.no_next_error_refusals) +
      " enter_refusals=" + std::to_string(out.enter_refusals) +
      " width=" + std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " nav_lines=" + std::to_string(out.nav_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence=event_text_nav_merge_one_to_one"
      " missing_extra_duplicate_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance39 event text
// and the advance37 nav sequence from the same
// inputs (same width), then cross-check them.
inline AiclEventTextNavMerge build_aicl_event_text_nav_merge(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventTextNavMergeConfig& cfg = {}) {
  const std::string prefix = "AICL_EVENT_TEXT_NAV_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    AiclEventTextNavMerge out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:event text nav merge "
        "never widens AiPolicy (A3 unauthorized)");
  AiclDetailMergeEventTextConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclDetailMergeEventText base =
      build_aicl_detail_merge_event_text(inputs, base_cfg);
  if (!base.ok())
    return refuse("EVENT_TEXT_REFUSED:" + base.error);
  AiclMergedTextNavSequenceConfig nav_cfg;
  nav_cfg.width = cfg.width;
  nav_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclMergedTextNavSequence nav =
      build_aicl_merged_text_nav_sequence(inputs, nav_cfg);
  if (!nav.ok())
    return refuse("NAV_SEQUENCE_REFUSED:" + nav.error);
  return cross_check_aicl_event_text_nav_merge(base, nav,
                                               inputs, cfg);
}

// ============================ M11+ ==========================
// Advance39 full-segment chain verification joined
// to the deterministic report tail: advance39 text
// verbatim, deterministic tail lines, formal footer
// last.
struct ImportBatchChainFullDeterministicTailConfig {
  int width = 100;
  int formal_assets_present = 0;  // asserted 0
  bool toy_fixture_not_formal = true;
};

struct ImportBatchChainFullDeterministicTail {
  std::string error;  // "" when chain + tail held
  ImportBatchConsoleMergeChainFull base;  // advance39
  ImportBatchDeterministicReport deterministic;  // adv27
  std::vector<ImportBatchHashChainSegment> segments;
  ImportBatchHashChainVerification verification;  // adv31
  std::string text;  // empty on refusal
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t base_line_count = 0;
  std::int64_t segment_count = 0;  // 5 on success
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

// Full-segment re-verification first, then the
// deterministic tail. Any tampered segment, text,
// hash or formal claim refuses by name, no text.
inline ImportBatchChainFullDeterministicTail
render_import_batch_chain_full_deterministic_tail(
    const ImportBatchConsoleMergeChainFull& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchDeterministicReport& deterministic,
    const ImportBatchChainFullDeterministicTailConfig& cfg =
        {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchChainFullDeterministicTail out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    ImportBatchConsoleMergeChainFull fresh_base;
    out.base = std::move(fresh_base);
    out.deterministic = ImportBatchDeterministicReport{};
    out.segments.clear();
    out.verification = ImportBatchHashChainVerification{};
    out.text.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.base_line_count = 0;
    out.segment_count = 0;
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
      "IMPORT_BATCH_CHAIN_FULL_DETERMINISTIC_TAIL_";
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
  if (!base.ok())
    return refuse(prefix + "CHAIN_FULL_REFUSED:" + base.error);
  if (!deterministic.ok())
    return refuse(prefix + "DETERMINISTIC_REPORT_REFUSED:" +
                  deterministic.error);
  if (base.formal_assets_present != 0 ||
      !base.toy_fixture_not_formal ||
      base.segment_count != 5 || base.chain_hash == 0 ||
      base.segments.size() != 5 ||
      deterministic.formal_assets_present != 0 ||
      deterministic.report.formal_assets_present != 0 ||
      !deterministic.deterministic ||
      !deterministic.per_run_hashes_equal ||
      deterministic.per_run_deterministic_hashes.size() != 2)
    return refuse(prefix + "BASE_SHAPE:segments=" +
                  std::to_string(base.segment_count) +
                  ":formal_assets_present=" +
                  std::to_string(base.formal_assets_present) +
                  ":deterministic_formal=" +
                  std::to_string(
                      deterministic.formal_assets_present) +
                  ":per_run=" +
                  std::to_string(
                      deterministic
                          .per_run_deterministic_hashes.size()) +
                  ":expected=5/0/0/2");
  if (deterministic.deterministic_hash !=
          base.deterministic_hash ||
      deterministic.deterministic_hash !=
          advance20_detail::fnv1a(
              deterministic.deterministic_text) ||
      deterministic.per_run_deterministic_hashes[0] !=
          deterministic.per_run_deterministic_hashes[1] ||
      !base.deterministic_verdict ||
      !base.per_run_hashes_equal)
    return refuse(prefix + "DETERMINISTIC_HASH_DISAGREE:"
                           "deterministic_hash=" +
                  advance21_detail::hex64(
                      deterministic.deterministic_hash) +
                  ":chain_deterministic_hash=" +
                  advance21_detail::hex64(
                      base.deterministic_hash) +
                  ":per_run_equal=" +
                  bool_name(deterministic.per_run_hashes_equal));
  const std::vector<std::string>& names =
      import_batch_hash_chain_segment_names();
  if (segments.size() != 5)
    return refuse(prefix + "SEGMENT_COUNT:segments=" +
                  std::to_string(segments.size()) +
                  ":expected=5");
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const ImportBatchHashChainSegment& held = base.segments[i];
    if (seg.name != names[i] || seg.name != held.name ||
        seg.payload != held.payload ||
        seg.prev_hash != held.prev_hash ||
        seg.hash != held.hash)
      return refuse(prefix + "SEGMENT_DISAGREE:segment=" +
                    std::to_string(i) + ":name=" + seg.name +
                    ":expected=" + names[i] +
                    ":prev_hash=" +
                    advance21_detail::hex64(seg.prev_hash) +
                    ":hash=" + advance21_detail::hex64(seg.hash) +
                    ":held_hash=" +
                    advance21_detail::hex64(held.hash));
    if (i > 0 && seg.prev_hash != segments[i - 1].hash)
      return refuse(prefix + "SEGMENT_LINK_DISAGREE:segment=" +
                    std::to_string(i) + ":name=" + seg.name +
                    ":prev_hash=" +
                    advance21_detail::hex64(seg.prev_hash) +
                    ":expected=" +
                    advance21_detail::hex64(
                        segments[i - 1].hash));
  }
  const ImportBatchHashChainVerification verification =
      verify_import_batch_hash_chain_segments(segments,
                                             base.chain_hash);
  if (!verification.ok() || !verification.verified ||
      verification.segment_count != 5 ||
      verification.chain_hash != base.chain_hash)
    return refuse(prefix + "CHAIN_VERIFY_REFUSED:" +
                  verification.error);
  // Re-render the advance39 chain-full text and
  // compare byte for byte.
  ImportBatchConsoleMergeChainFullConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal = cfg.toy_fixture_not_formal;
  const ImportBatchConsoleMergeChainFull expected =
      render_import_batch_console_merge_chain_full(
          base.merged, segments, base_cfg);
  if (!expected.ok())
    return refuse(prefix + "CHAIN_FULL_RERENDER_REFUSED:" +
                  expected.error);
  if (base.text != expected.text || base.hash != expected.hash ||
      base.footer_line != expected.footer_line ||
      base.line_count != expected.line_count)
    return refuse(prefix + "CHAIN_FULL_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(base.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(base.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected.hash));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::vector<std::string> tail;
  tail.push_back(
      "deterministic_tail det=" +
      advance21_detail::hex64(base.deterministic_hash) +
      " report=" + advance21_detail::hex64(base.report_hash) +
      " per_run_equal=true");
  tail.push_back(
      "deterministic_tail per_run1=" +
      advance21_detail::hex64(
          deterministic.per_run_deterministic_hashes[0]) +
      " per_run4=" +
      advance21_detail::hex64(
          deterministic.per_run_deterministic_hashes[1]));
  tail.push_back("deterministic_tail segments=5 chain_hash=" +
                 advance21_detail::hex64(base.chain_hash) +
                 " verified=true");
  const std::string footer_line =
      "chain_full_deterministic_tail segments=5 "
      "toy_fixture_not_formal=true formal_assets_present=0";
  tail.push_back(footer_line);
  std::string text = base.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.base = base;
  out.deterministic = deterministic;
  out.segments = segments;
  out.verification = verification;
  out.text = text;
  out.footer_line = footer_line;
  out.base_line_count = base.line_count;
  out.line_count = base.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.segment_count = 5;
  out.chain_hash = base.chain_hash;
  out.deterministic_hash = base.deterministic_hash;
  out.report_hash = base.report_hash;
  out.merged_hash = base.merged_hash;
  out.console_hash = base.console_hash;
  out.per_run_deterministic_hashes =
      deterministic.per_run_deterministic_hashes;
  out.deterministic_verdict = base.deterministic_verdict;
  out.per_run_hashes_equal = base.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : base.lines)
    out.lines.push_back(line);
  for (const std::string& line : deterministic.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_CHAIN_FULL_DETERMINISTIC_TAIL segments=5"
      " segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5"
      " deterministic_tail=true width=" +
      std::to_string(cfg.width) +
      " base_lines=" + std::to_string(out.base_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " chain_hash_reverified=true"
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

// Verify one handed-in text against the advance39
// chain-full + segments + deterministic report:
// re-render and compare byte for byte. A forged
// tail line or footer refuses by name, no text.
inline ImportBatchChainFullDeterministicTail
verify_import_batch_chain_full_deterministic_tail_text(
    const ImportBatchConsoleMergeChainFull& base,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchDeterministicReport& deterministic,
    const std::string& handed_text,
    const ImportBatchChainFullDeterministicTailConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_FULL_DETERMINISTIC_TAIL_";
  ImportBatchChainFullDeterministicTail expected =
      render_import_batch_chain_full_deterministic_tail(
          base, segments, deterministic, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchChainFullDeterministicTail out;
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

// Reports overload: build the advance39 chain-full
// and the deterministic report from the same
// workers={1,4} reports. Any other worker set
// refuses by name with no text.
inline ImportBatchChainFullDeterministicTail
render_import_batch_chain_full_deterministic_tail(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchChainFullDeterministicTailConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_FULL_DETERMINISTIC_TAIL_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchChainFullDeterministicTail out;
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
  ImportBatchConsoleMergeChainFullConfig base_cfg;
  base_cfg.width = cfg.width;
  base_cfg.formal_assets_present = cfg.formal_assets_present;
  base_cfg.toy_fixture_not_formal = cfg.toy_fixture_not_formal;
  const ImportBatchConsoleMergeChainFull base =
      render_import_batch_console_merge_chain_full(
          reports, worker_counts, base_cfg);
  if (!base.ok())
    return refuse("CHAIN_FULL_REFUSED:" + base.error);
  ImportBatchVerdictProgressDeterminismReportConfig det_cfg;
  det_cfg.width = cfg.width;
  const ImportBatchDeterministicReport deterministic =
      render_import_batch_deterministic_report(
          reports, worker_counts, det_cfg);
  if (!deterministic.ok())
    return refuse("DETERMINISTIC_REPORT_REFUSED:" +
                  deterministic.error);
  return render_import_batch_chain_full_deterministic_tail(
      base, base.segments, deterministic, cfg);
}

}  // namespace wf::milestone
