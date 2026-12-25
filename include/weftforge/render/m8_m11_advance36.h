// Shuttleforge M8-M11 advance, thirty-sixth cut
// (2026-12-26, based on advance35). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, second round,
//      fresh class -- run_vbv_rotate2_fresh_encode()
//      is the advance29 rotation at index 7
//      (camera_fresh_rerender again, second round of
//      the four classes synthetic_static /
//      camera_motion / beach_v17 /
//      camera_fresh_rerender, after advance35's
//      index 6 beach_v17, closing the second round)
//      with tight_2p5m pinned (bitrate 2500000,
//      maxrate 2800000, bufsize 560000): the VBV
//      bound 3360000 exceeds the 3000000 window cap,
//      so guarantees_window_cap=false, written out
//      explicitly and dual-checked against both the
//      bound and the dry category summary
//      (advance29); a guarantees=true upgrade claim
//      or any other profile refuses by name
//      (GUARANTEES_UPGRADE_REFUSED, never upgraded).
//      This cut is fresh-only: the structured claim
//      fresh_per_frame_rerender=true is mandatory,
//      the frame source must carry the
//      fresh_per_frame_rerender + synthetic +
//      not_advance26_tri_frames tokens, and derived
//      frames, a not_fresh token, a capture claim or
//      an advance26 tri-frame claim refuse by name
//      -- these frames are a per-frame re-render of
//      a disclosed synthetic CPU scene, never the
//      advance26 tri frames (those ride every line
//      as reference only: mean=3.3811 peak=4.2077
//      window=2677960 PSNR=37.87, never as this
//      run's numbers). Measured frame complexity
//      (mean/peak/min over frames-1 pairs, the
//      advance26 statistic) is mandatory.
//      real_encode is explicit as in advance29-35
//      (true requires ffmpeg+libx264, false requires
//      observation_replay, either impersonation
//      refuses by name; the demo re-renders every
//      frame of its synthetic scene and runs the
//      real ffmpeg encode, the unit test replays an
//      observation and says so, real_encode=false).
//      held = measured worst sliding-1s window <=
//      cap && PSNR >= floor; a measured miss is a
//      held=false verdict, not a refusal. Legacy red
//      3031632 stays retained held=false on every
//      result, refusals included. Hardware encode /
//      real GPU NOT_VERIFIED.
//
//  M10+: multi3 artifacts cross-check joined to the
//      full chain -- run_av_offset_svg_batch_
//      multi3_cross_fullchain() runs the advance34
//      full chain (export -> index -> verify_clean
//      -> tamper_x3 -> verify_refused ->
//      localized_x3 -> restore_x3 ->
//      verify_restored -> audit_multi -> cross_check
//      -> reverify), then crosses the raw artifacts
//      (audit_multi(3) JSON x export index JSON x
//      entries) through the advance35 artifact
//      cross-check with no struct trusted, checks
//      cross/full agreement field by field, and
//      re-verifies the restored directory on disk
//      once more after the cross (stage
//      cross_check_artifacts, then reverify; eleven
//      stages total). The from-full overload takes a
//      held advance34 result plus handed-in
//      artifacts, so a forged audit/index/entry
//      field refuses by name through the cross with
//      no lines and no stages (no half chain) and
//      the directory left restored. Pure file/data;
//      real vsync / GPU / audio NOT_VERIFIED.
//
//  AICL+: advance35 cross-check folded into the
//      event-stream text sequence as one fixed-
//      width merged text -- merge_aicl_cross_check_
//      event_text() runs the advance35 text x diff
//      cross-check first (any inconsistency refuses
//      by name, no text), then renders a single
//      fixed-width document: header, [1/2] the
//      cross-check text verbatim (per-step cross
//      rows, sequence_hash re-verified), [2/2] the
//      advance34 event-merge text sequence verbatim
//      (provenance + verbatim event line pairs), a
//      merged_hash line whose scope is every line
//      before it, and an a3_online_authorized=false
//      footer last. Cross/sequence counts and the
//      sequence hash must agree across both halves
//      or the merge refuses by name with no text.
//      The inputs overload builds the advance34
//      sequence first (the demo drives it from real
//      .aicl packages healthy -> broken rollback v1
//      -> healed v2). AiPolicy is never widened, A3
//      online channel still unauthorized
//      (a3_online_authorized=false, asserted offline
//      in the demo), not done, no GUI.
//
//  M11+: advance35 full-segment verification joined
//      to the advance34 console merged report as one
//      fixed-width text -- render_import_batch_full_
//      verify_console_merged_report() runs the
//      advance35 full verify first (tampering any
//      segment or report section refuses by name,
//      no text), then renders a single fixed-width
//      document: header, [1/2] the full-verify text
//      verbatim (five segment rows), [2/2] the
//      advance34 three-section console merged
//      report verbatim, a merged_hash line whose
//      scope is every line before it, and a
//      formal_assets_present=0 footer last (toy
//      fixture, never formal, written out). Verify/
//      report chain, deterministic and report hashes
//      must agree or the merge refuses by name with
//      no text; a nonzero formal count refuses by
//      name before anything renders. The reports
//      overload builds report + chain from the same
//      workers={1,4} reports (the demo produces them
//      with the real std::thread pool, twice, and
//      asserts the merged text and hash are
//      identical across rounds, formal=0). Pure text
//      over caller reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance35.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, second round,
// camera_fresh_rerender class, tight_2p5m pinned,
// guarantees=false (bound 3360000 > cap 3000000),
// fresh-only, never the advance26 tri frames.
inline constexpr std::int64_t
    kVbvRotate2FreshBitrateBps = 2'500'000;
inline constexpr std::int64_t
    kVbvRotate2FreshMaxrateBps = 2'800'000;
inline constexpr std::int64_t
    kVbvRotate2FreshBufsizeBits = 560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotate2FreshBoundBps =
    kVbvRotate2FreshMaxrateBps +
    kVbvRotate2FreshBufsizeBits;
inline constexpr const char* kVbvRotate2FreshProfile =
    "tight_2p5m";
inline constexpr const char*
    kVbvRotate2FreshNotTriToken =
        "not_advance26_tri_frames";
inline constexpr const char*
    kVbvRotate2FreshNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate2FreshEncodeInput {
  VbvRotateEncodeObservation obs;
  // Fresh-only this cut: must stay true. A derived
  // claim (false) refuses by name; there is no
  // derived mode at rotation index 7.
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

struct VbvRotate2FreshEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 7
  std::string profile_name = kVbvRotate2FreshProfile;
  bool real_encode = false;
  bool fresh_per_frame_rerender = true;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000, and
  // an upgrade claim refuses instead of flipping it.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate2FreshBoundBps;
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
// observation at rotation index 7 (second round)
// and tight_2p5m. Profile/guarantees-upgrade/
// disclosure/replay shape refuses by name here;
// everything else (dry batch, category, encoder
// honesty, guarantees dual check against bound AND
// dry summary, held verdict) is the advance29
// layer at rotation index 7, wrapped by name.
inline VbvRotate2FreshEncode run_vbv_rotate2_fresh_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotate2FreshEncodeInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  const VbvRotateEncodeObservation& obs = in.obs;
  VbvRotate2FreshEncode out;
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
  const std::string prefix = "M9_ROTATE2_FRESH_ENCODE_";
  if (vbv_rotate_category(7) != kVbvFreshCameraCategory)
    return refuse(prefix + "ROTATION_DRIFT:index=7:selected=" +
                  vbv_rotate_category(7) +
                  ":expected=camera_fresh_rerender");
  if (obs.category != kVbvFreshCameraCategory)
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=7:selected="
                           "camera_fresh_rerender"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate2FreshBitrateBps ||
      obs.maxrate_bps != kVbvRotate2FreshMaxrateBps ||
      obs.bufsize_bits != kVbvRotate2FreshBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate2FreshProfile) +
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
  // Replay impersonation, both directions, named
  // before the advance29 encoder check wraps it.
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
  // missing token. The negated tokens themselves
  // (not_advance26_tri_frames, not_capture,
  // not_derived) are disclosures, not claims.
  if (!in.fresh_per_frame_rerender)
    return refuse(prefix + "FRAME_SOURCE_NOT_FRESH:"
                           "fresh_per_frame_rerender=false"
                           ":rotation_index=7 is fresh-only"
                           ":derived frames never enter "
                           "the second-round fresh slot");
  const std::string& src = obs.frame_source;
  const bool has_not_tri =
      src.find(kVbvRotate2FreshNotTriToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate2FreshNotFreshToken) !=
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
                  "scene frames never pose as the "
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
                  ":synthetic per-frame re-render "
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
      !has_not_tri)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  src +
                  ":must carry fresh_per_frame_"
                  "rerender+synthetic+" +
                  kVbvRotate2FreshNotTriToken);
  // Complexity shape (advance26 statistic),
  // mandatory in fresh mode.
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
      run_vbv_dry_batch_rotate_encode(dry_inputs, 7, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != kVbvFreshCameraCategory ||
      rotate.rotation_index != 7 ||
      rotate.vbv_bound_bps != kVbvRotate2FreshBoundBps ||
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
      "M9_ROTATE2_FRESH_ENCODE rotation_index=7"
      " rotation_round=2"
      " selected_category=camera_fresh_rerender"
      " profile=tight_2p5m frame_source=" +
      obs.frame_source +
      " fresh_per_frame_rerender=true synthetic=true"
      " derived=false capture=false"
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
  h = hash_mix(h, 7u);  // rotation_index, second round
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
// Multi3 raw-artifact cross-check (advance35)
// joined to the advance34 full chain, then a final
// on-disk reverify after the cross.
struct AvOffsetSvgBatchMulti3CrossFullChain {
  std::string error;  // "" when the whole chain held
  AvOffsetSvgBatchFullChainMultiLocalized full;  // adv34
  AvOffsetSvgBatchMulti3AuditCrossCheck cross;   // adv35
  // Final on-disk verification of the restored
  // directory, run after the artifact cross-check.
  AvOffsetSvgBatchVerification reverified;
  // Pinned eleven-stage reporting list on success
  // (see stages function below). The advance34
  // chain's own cross_check + reverify also ran
  // inside full and are named in full.lines; this
  // layer's cross is the raw-artifact one and its
  // reverify is post-cross. Empty on refusal.
  std::vector<std::string> stages;
  std::int64_t document_count = 0;
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;  // == clean hash
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Pinned stage list for this layer (eleven): the
// eight three-tamper stages plus audit_multi,
// cross_check_artifacts (advance35 raw-artifact
// cross) and reverify (post-cross, on disk). The
// advance34 chain's own cross_check/reverify ran
// inside full and are named in full.lines.
inline const std::vector<std::string>&
av_offset_svg_batch_multi3_cross_fullchain_stages() {
  static const std::vector<std::string> kStages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check_artifacts",
      "reverify"};
  return kStages;
}

// Held advance34 full chain + handed-in raw
// artifacts -> advance35 cross -> agreement ->
// post-cross reverify. Any forged artifact field
// refuses by name through the cross with no lines
// and no stages (no half chain); the directory is
// only read here (reverify), never written.
inline AvOffsetSvgBatchMulti3CrossFullChain
cross_av_offset_svg_batch_multi3_fullchain_from_full(
    AvOffsetSvgBatchFullChainMultiLocalized full,
    const AvOffsetSvgBatchMulti3AuditArtifacts& artifacts,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchVerifyConfig& verify_cfg) {
  using namespace advance17_detail;
  AvOffsetSvgBatchMulti3CrossFullChain out;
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
      "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN_";
  if (!full.ok()) {
    out.full = std::move(full);
    return refuse(prefix + "FULL_CHAIN_REFUSED:" +
                  out.full.error);
  }
  out.full = std::move(full);
  if (artifacts.expected_verify_hash !=
      out.full.verify_hash)
    return refuse(prefix + "EXPECTED_VERIFY_HASH_DISAGREE:"
                           "artifacts=" +
                  advance21_detail::hex64(
                      artifacts.expected_verify_hash) +
                  ":full_chain=" +
                  advance21_detail::hex64(
                      out.full.verify_hash));
  out.cross =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          artifacts);
  if (!out.cross.ok())
    return refuse(prefix + "CROSS_REFUSED:" + out.cross.error);
  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  if (out.cross.document_count != out.full.document_count ||
      out.cross.localized_ids != out.full.localized_ids ||
      out.cross.localized_index_positions !=
          out.full.localized_index_positions ||
      out.cross.tamper_offsets != out.full.tamper_offsets ||
      out.cross.mismatched != 3 ||
      out.cross.mismatched != out.full.mismatched ||
      out.cross.unaffected != out.full.unaffected ||
      out.cross.hash_checked != out.full.document_count ||
      out.cross.peak_checked != out.full.document_count ||
      out.cross.total_bytes != out.full.total_bytes ||
      out.cross.verify_hash != out.full.verify_hash)
    return refuse(prefix + "CROSS_FULL_DISAGREE:documents=" +
                  std::to_string(out.full.document_count) +
                  ":cross_documents=" +
                  std::to_string(out.cross.document_count) +
                  ":localized=" +
                  join_ids(out.full.localized_ids) +
                  ":cross_localized=" +
                  join_ids(out.cross.localized_ids) +
                  ":cross_mismatched=" +
                  std::to_string(out.cross.mismatched) +
                  ":cross_total_bytes=" +
                  std::to_string(out.cross.total_bytes) +
                  ":full_total_bytes=" +
                  std::to_string(out.full.total_bytes) +
                  ":cross_verify_hash=" +
                  advance21_detail::hex64(
                      out.cross.verify_hash) +
                  ":full_verify_hash=" +
                  advance21_detail::hex64(
                      out.full.verify_hash));

  // Post-cross reverify: the restored directory on
  // disk still verifies clean with the clean hash.
  out.reverified =
      verify_av_offset_svg_batch(output_dir, verify_cfg);
  if (!out.reverified.ok())
    return refuse(prefix + "REVERIFY_REFUSED:" +
                  out.reverified.error);
  if (out.reverified.hash != out.full.verify_hash ||
      out.reverified.total_bytes != out.full.total_bytes ||
      static_cast<std::int64_t>(
          out.reverified.documents.size()) !=
          out.full.document_count)
    return refuse(prefix + "REVERIFY_DRIFT:reverified_hash=" +
                  advance21_detail::hex64(
                      out.reverified.hash) +
                  ":verify_hash=" +
                  advance21_detail::hex64(
                      out.full.verify_hash) +
                  ":reverified_total_bytes=" +
                  std::to_string(out.reverified.total_bytes) +
                  ":total_bytes=" +
                  std::to_string(out.full.total_bytes));

  out.stages =
      av_offset_svg_batch_multi3_cross_fullchain_stages();
  out.document_count = out.full.document_count;
  out.localized_ids = out.full.localized_ids;
  out.localized_index_positions =
      out.full.localized_index_positions;
  out.tamper_offsets = out.full.tamper_offsets;
  out.mismatched = out.full.mismatched;
  out.unaffected = out.full.unaffected;
  out.total_bytes = out.full.total_bytes;
  out.verify_hash = out.full.verify_hash;
  for (const std::string& line : out.full.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.cross.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN_STAGE stage=" +
        stage + " ok=true");
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify"
      " localized_count=3 localized_ids=" +
      join_ids(out.localized_ids) +
      " localized_index_positions=" +
      std::to_string(out.localized_index_positions[0]) + "," +
      std::to_string(out.localized_index_positions[1]) + "," +
      std::to_string(out.localized_index_positions[2]) +
      " tamper_offsets=" +
      std::to_string(out.tamper_offsets[0]) + "," +
      std::to_string(out.tamper_offsets[1]) + "," +
      std::to_string(out.tamper_offsets[2]) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " neighbours_match=true"
      " hash_checked=" + std::to_string(out.cross.hash_checked) +
      " peak_checked=" + std::to_string(out.cross.peak_checked) +
      " total_bytes=" + std::to_string(out.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.verify_hash) +
      " audit_hash=" +
      advance21_detail::hex64(out.cross.audit_hash) +
      " index_hash=" +
      advance21_detail::hex64(out.cross.index_hash) +
      " cross_hash=" + advance21_detail::hex64(out.cross.hash) +
      " artifacts_trusted_structs=false"
      " reverified=true post_cross_reverify=true"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.full.hash);
  h = hash_mix(h, out.cross.hash);
  h = hash_mix(h, out.reverified.hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full chain in one call: advance34 chain (export
// -> index -> verify -> tamper_x3 -> localized ->
// restore -> audit -> cross -> reverify inside),
// then the advance35 raw-artifact cross over that
// chain's own audit/index/entries, then the
// post-cross reverify. Any stage outside its
// expected named outcome refuses by name with no
// lines and no stages; the directory is left
// restored whenever the chain touched it.
inline AvOffsetSvgBatchMulti3CrossFullChain
run_av_offset_svg_batch_multi3_cross_fullchain(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          items, output_dir, cfg);
  if (!full.ok()) {
    AvOffsetSvgBatchMulti3CrossFullChain out;
    out.error = "M10_SVG_BATCH_MULTI3_CROSS_FULLCHAIN_"
                "FULL_CHAIN_REFUSED:" +
                full.error;
    out.full = std::move(full);
    return out;
  }
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = full.audit.json;
  artifacts.index_json = full.chain.exported.index_json;
  artifacts.entries = full.chain.exported.entries;
  artifacts.expected_verify_hash = full.verify_hash;
  return cross_av_offset_svg_batch_multi3_fullchain_from_full(
      std::move(full), artifacts, output_dir,
      cfg.verify_cfg);
}

// ============================ AICL+ =========================
// Advance35 cross-check folded into the advance34
// event-stream text sequence: one fixed-width
// merged document, cross rows first, event text
// verbatim second, merged_hash scope written out.
struct AiclCrossEventTextMergeConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclCrossEventTextMerge {
  std::string error;  // "" when cross and text merged
  AiclTextSequenceDiffCrossCheck cross;  // advance35
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t diff_events = 0;
  std::int64_t deduped_events = 0;
  std::int64_t detail_only_events = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::uint64_t sequence_hash = 0;  // re-verified
  // Header + [1/2] cross text verbatim + [2/2]
  // event text sequence verbatim + merged_hash
  // line + a3 footer last, every line exactly
  // cfg.width. Empty on refusal (no half merge).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t cross_line_count = 0;
  std::int64_t sequence_line_count = 0;
  // FNV-1a over every text line before the
  // merged_hash line (scope written in the text).
  std::uint64_t merged_hash = 0;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross first (advance35), then merge. Any cross
// inconsistency, count/hash disagreement between
// the two halves, or width drift refuses by name
// with no text and no lines.
inline AiclCrossEventTextMerge
merge_aicl_cross_check_event_text(
    const AiclEventMergeTextSequence& sequence,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclCrossEventTextMergeConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclCrossEventTextMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.cross = AiclTextSequenceDiffCrossCheck{};
    out.step_count = 0;
    out.event_count = 0;
    out.diff_events = 0;
    out.deduped_events = 0;
    out.detail_only_events = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.cross_line_count = 0;
    out.sequence_line_count = 0;
    out.merged_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_CROSS_EVENT_TEXT_MERGE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:cross/event text "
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
  if (!sequence.ok())
    return refuse(prefix + "SEQUENCE_REFUSED:" +
                  sequence.error);
  if (sequence.ai_policy_widened ||
      sequence.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  AiclTextSequenceDiffCrossConfig cross_cfg;
  cross_cfg.width = cfg.width;
  cross_cfg.ai_policy_widened = cfg.ai_policy_widened;
  AiclTextSequenceDiffCrossCheck cross =
      cross_check_aicl_text_sequence_diff_events(
          sequence, inputs, cross_cfg);
  if (!cross.ok())
    return refuse(prefix + "CROSS_REFUSED:" + cross.error);
  if (cross.ai_policy_widened ||
      cross.a3_online_authorized ||
      cross.step_count != sequence.step_count ||
      cross.event_count != sequence.event_count ||
      cross.deduped_events != sequence.deduped_events ||
      cross.detail_only_events !=
          sequence.detail_only_events ||
      cross.expand_events != sequence.expand_events ||
      cross.collapse_events != sequence.collapse_events ||
      cross.prune_events != sequence.prune_events ||
      cross.sequence_hash != sequence.sequence_hash ||
      cross.diff_events != cross.deduped_events)
    return refuse(prefix + "CROSS_SEQUENCE_DISAGREE:steps=" +
                  std::to_string(cross.step_count) + "/" +
                  std::to_string(sequence.step_count) +
                  ":events=" +
                  std::to_string(cross.event_count) + "/" +
                  std::to_string(sequence.event_count) +
                  ":sequence_hash=" +
                  advance21_detail::hex64(
                      cross.sequence_hash) +
                  "/" +
                  advance21_detail::hex64(
                      sequence.sequence_hash));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> cross_lines =
      advance26_detail::split_fixed_lines(cross.text);
  const std::vector<std::string> sequence_lines =
      advance26_detail::split_fixed_lines(sequence.text);
  if (static_cast<std::int64_t>(cross_lines.size()) !=
          cross.line_count ||
      static_cast<std::int64_t>(sequence_lines.size()) !=
          sequence.line_count ||
      cross_lines.empty() || sequence_lines.empty())
    return refuse(prefix + "TEXT_LINE_COUNT:cross=" +
                  std::to_string(cross_lines.size()) + "/" +
                  std::to_string(cross.line_count) +
                  ":sequence=" +
                  std::to_string(sequence_lines.size()) +
                  "/" +
                  std::to_string(sequence.line_count));
  for (const std::string& line : cross_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "CROSS_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  for (const std::string& line : sequence_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "SEQUENCE_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));

  std::vector<std::string> rendered;
  rendered.push_back(
      "[CROSS EVENT TEXT MERGE] steps=" +
      std::to_string(cross.step_count) +
      " events=" + std::to_string(cross.event_count) +
      " deduped=" + std::to_string(cross.deduped_events) +
      " detail_only=" +
      std::to_string(cross.detail_only_events) +
      " a3_online_authorized=false");
  rendered.push_back(
      "[1/2] TEXT X DIFF CROSS CHECK cross_lines=" +
      std::to_string(cross.line_count));
  for (const std::string& line : cross_lines)
    rendered.push_back(line);
  rendered.push_back(
      "[2/2] EVENT TEXT SEQUENCE sequence_lines=" +
      std::to_string(sequence.line_count));
  for (const std::string& line : sequence_lines)
    rendered.push_back(line);
  // merged_hash scope: every rendered line above.
  std::uint64_t merged_hash = advance20_detail::fnv1a("");
  {
    std::string scope;
    for (const std::string& line : rendered) {
      scope += fit_width(line, width);
      scope += '\n';
    }
    merged_hash = advance20_detail::fnv1a(scope);
  }
  rendered.push_back(
      "merged_hash=" + advance21_detail::hex64(merged_hash) +
      " scope=lines_before_merged_hash_line");
  rendered.push_back(
      "sequence_hash=" +
      advance21_detail::hex64(sequence.sequence_hash) +
      " cross_hash=" + advance21_detail::hex64(cross.hash));
  rendered.push_back(
      "ai_policy_widened=false a3_online_authorized=false"
      " gui=false real_gpu=NOT_VERIFIED");
  std::string text;
  for (const std::string& line : rendered) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.cross = std::move(cross);
  out.step_count = out.cross.step_count;
  out.event_count = out.cross.event_count;
  out.diff_events = out.cross.diff_events;
  out.deduped_events = out.cross.deduped_events;
  out.detail_only_events = out.cross.detail_only_events;
  out.expand_events = out.cross.expand_events;
  out.collapse_events = out.cross.collapse_events;
  out.prune_events = out.cross.prune_events;
  out.sequence_hash = out.cross.sequence_hash;
  out.text = text;
  out.line_count =
      static_cast<std::int64_t>(rendered.size());
  out.cross_line_count = out.cross.line_count;
  out.sequence_line_count = sequence.line_count;
  out.merged_hash = merged_hash;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : out.cross.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_CROSS_EVENT_TEXT_MERGE steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " diff_events=" + std::to_string(out.diff_events) +
      " deduped_events=" +
      std::to_string(out.deduped_events) +
      " detail_only_events=" +
      std::to_string(out.detail_only_events) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " width=" + std::to_string(cfg.width) +
      " cross_lines=" + std::to_string(out.cross_line_count) +
      " sequence_lines=" +
      std::to_string(out.sequence_line_count) +
      " merged_lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " sequence_hash_reverified=true"
      " merged_hash=" + advance21_detail::hex64(merged_hash) +
      " merged_hash_scope=lines_before_merged_hash_line"
      " correspondence=cross_event_text_one_to_one"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance34 text
// sequence first (same width), then cross + merge.
inline AiclCrossEventTextMerge
build_aicl_cross_event_text_merge(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclCrossEventTextMergeConfig& cfg = {}) {
  const std::string prefix = "AICL_CROSS_EVENT_TEXT_MERGE_";
  if (cfg.ai_policy_widened) {
    AiclCrossEventTextMerge out;
    out.error = prefix +
                "AI_POLICY_WIDENED:cross/event text "
                "merge never widens AiPolicy (A3 "
                "unauthorized)";
    return out;
  }
  AiclEventMergeTextSequenceConfig sequence_cfg;
  sequence_cfg.width = cfg.width;
  sequence_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclEventMergeTextSequence sequence =
      build_aicl_event_merge_text_sequence(inputs,
                                           sequence_cfg);
  if (!sequence.ok()) {
    AiclCrossEventTextMerge out;
    out.error = prefix + "SEQUENCE_REFUSED:" + sequence.error;
    return out;
  }
  return merge_aicl_cross_check_event_text(sequence, inputs,
                                           cfg);
}

// ============================ M11+ ==========================
// Advance35 full-segment verification joined to
// the advance34 console merged report: one fixed-
// width document, verify rows first, merged report
// verbatim second, merged_hash scope written out,
// formal_assets_present=0 footer last.
struct ImportBatchFullVerifyConsoleMergedReportConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
  // Caller must assert the batch is a toy fixture,
  // never a formal asset; written into the text.
  bool toy_fixture_not_formal = true;
};

struct ImportBatchFullVerifyConsoleMergedReport {
  std::string error;  // "" when verify+report merged
  ImportBatchMergedReportChainFullVerify verify;  // adv35
  ImportBatchMergedChainConsoleReport report;     // adv34
  // Header + [1/2] full-verify text verbatim +
  // [2/2] console merged report verbatim +
  // merged_hash line + formal footer last, every
  // line exactly cfg.width. Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t verify_line_count = 0;
  std::int64_t report_line_count = 0;
  std::int64_t segment_count = 0;  // 5 on success
  std::int64_t section_count = 0;  // 3 on success
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::uint64_t report_hash = 0;  // re-verified
  // FNV-1a over every text line before the
  // merged_hash line (scope written in the text).
  std::uint64_t merged_hash = 0;
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Full-verify first (advance35), then merge. Any
// tampered segment/section, verify/report hash
// disagreement, width drift or formal claim
// refuses by name with no text and no lines.
inline ImportBatchFullVerifyConsoleMergedReport
render_import_batch_full_verify_console_merged_report(
    const ImportBatchMergedChainConsoleReport& report,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchFullVerifyConsoleMergedReportConfig&
        cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchFullVerifyConsoleMergedReport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.verify = ImportBatchMergedReportChainFullVerify{};
    out.report = ImportBatchMergedChainConsoleReport{};
    out.text.clear();
    out.line_count = 0;
    out.verify_line_count = 0;
    out.report_line_count = 0;
    out.segment_count = 0;
    out.section_count = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.report_hash = 0;
    out.merged_hash = 0;
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_FULL_VERIFY_CONSOLE_MERGED_REPORT_";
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
  if (!report.ok())
    return refuse(prefix + "REPORT_REFUSED:" + report.error);
  if (report.formal_assets_present != 0 ||
      !report.toy_fixture_not_formal)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:report=" +
                  std::to_string(
                      report.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  bool_name(report.toy_fixture_not_formal) +
                  ":expected=0/true");
  ImportBatchMergedReportChainFullVerifyConfig verify_cfg;
  verify_cfg.width = cfg.width;
  verify_cfg.formal_assets_present =
      cfg.formal_assets_present;
  verify_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  ImportBatchMergedReportChainFullVerify verify =
      verify_import_batch_merged_report_chain_full(
          report, segments, verify_cfg);
  if (!verify.ok())
    return refuse(prefix + "FULL_VERIFY_REFUSED:" +
                  verify.error);
  if (verify.formal_assets_present != 0 ||
      !verify.toy_fixture_not_formal ||
      verify.segment_count != 5 ||
      verify.section_count != 3 ||
      verify.chain_hash != report.chain_hash ||
      verify.deterministic_hash !=
          report.deterministic_hash ||
      verify.report_hash != report.report_hash ||
      verify.merged_hash != report.merged_hash ||
      verify.deterministic_verdict !=
          report.deterministic_verdict ||
      verify.per_run_hashes_equal !=
          report.per_run_hashes_equal)
    return refuse(prefix + "VERIFY_REPORT_DISAGREE:segments=" +
                  std::to_string(verify.segment_count) +
                  ":sections=" +
                  std::to_string(verify.section_count) +
                  ":verify_chain_hash=" +
                  advance21_detail::hex64(verify.chain_hash) +
                  ":report_chain_hash=" +
                  advance21_detail::hex64(report.chain_hash) +
                  ":verify_report_hash=" +
                  advance21_detail::hex64(verify.report_hash) +
                  ":report_report_hash=" +
                  advance21_detail::hex64(report.report_hash) +
                  ":formal_assets_present=" +
                  std::to_string(verify.formal_assets_present));

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> verify_lines =
      advance26_detail::split_fixed_lines(verify.text);
  const std::vector<std::string> report_lines =
      advance26_detail::split_fixed_lines(report.text);
  if (static_cast<std::int64_t>(verify_lines.size()) !=
          verify.line_count ||
      static_cast<std::int64_t>(report_lines.size()) !=
          report.line_count ||
      verify_lines.empty() || report_lines.empty())
    return refuse(prefix + "TEXT_LINE_COUNT:verify=" +
                  std::to_string(verify_lines.size()) + "/" +
                  std::to_string(verify.line_count) +
                  ":report=" +
                  std::to_string(report_lines.size()) + "/" +
                  std::to_string(report.line_count));
  for (const std::string& line : verify_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "VERIFY_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  for (const std::string& line : report_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "REPORT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));

  std::vector<std::string> rendered;
  rendered.push_back(
      "[FULL VERIFY X MERGED REPORT] segments=5"
      " formal_assets_present=0"
      " toy_fixture_not_formal=true");
  rendered.push_back(
      "[1/2] FULL SEGMENT VERIFY verify_lines=" +
      std::to_string(verify.line_count));
  for (const std::string& line : verify_lines)
    rendered.push_back(line);
  rendered.push_back(
      "[2/2] CONSOLE MERGED REPORT report_lines=" +
      std::to_string(report.line_count));
  for (const std::string& line : report_lines)
    rendered.push_back(line);
  // merged_hash scope: every rendered line above.
  std::uint64_t merged_hash = advance20_detail::fnv1a("");
  {
    std::string scope;
    for (const std::string& line : rendered) {
      scope += fit_width(line, width);
      scope += '\n';
    }
    merged_hash = advance20_detail::fnv1a(scope);
  }
  rendered.push_back(
      "merged_hash=" + advance21_detail::hex64(merged_hash) +
      " scope=lines_before_merged_hash_line");
  rendered.push_back(
      "chain_hash=" +
      advance21_detail::hex64(report.chain_hash) +
      " report_hash=" +
      advance21_detail::hex64(report.report_hash));
  rendered.push_back(
      "formal_assets_present=0 toy_fixture_not_formal=true"
      " real_gpu=NOT_VERIFIED");
  std::string text;
  for (const std::string& line : rendered) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.verify = std::move(verify);
  out.report = report;
  out.text = text;
  out.line_count =
      static_cast<std::int64_t>(rendered.size());
  out.verify_line_count = out.verify.line_count;
  out.report_line_count = report.line_count;
  out.segment_count = out.verify.segment_count;
  out.section_count = out.verify.section_count;
  out.chain_hash = report.chain_hash;
  out.deterministic_hash = report.deterministic_hash;
  out.report_hash = report.report_hash;
  out.merged_hash = merged_hash;
  out.deterministic_verdict = report.deterministic_verdict;
  out.per_run_hashes_equal = report.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : out.verify.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_FULL_VERIFY_CONSOLE_MERGED_REPORT"
      " segments=" + std::to_string(out.segment_count) +
      " sections=" + std::to_string(out.section_count) +
      " width=" + std::to_string(cfg.width) +
      " verify_lines=" + std::to_string(out.verify_line_count) +
      " report_lines=" + std::to_string(out.report_line_count) +
      " merged_lines=" + std::to_string(out.line_count) +
      " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " report_hash=" +
      advance21_detail::hex64(out.report_hash) +
      " report_hash_reverified=true"
      " merged_hash=" + advance21_detail::hex64(merged_hash) +
      " merged_hash_scope=lines_before_merged_hash_line"
      " deterministic_verdict=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Reports overload: build the advance34 merged
// report and the advance31 hash chain from the
// same workers={1,4} reports, cross their chain
// hashes, then full-verify + merge. Any other
// worker set refuses by name with no text.
inline ImportBatchFullVerifyConsoleMergedReport
render_import_batch_full_verify_console_merged_report(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchFullVerifyConsoleMergedReportConfig&
        cfg = {}) {
  auto refuse = [](const std::string& error) {
    ImportBatchFullVerifyConsoleMergedReport out;
    out.error = error;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_FULL_VERIFY_CONSOLE_MERGED_REPORT_";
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
  if (!cfg.toy_fixture_not_formal)
    return refuse(prefix +
                  "TOY_FIXTURE_NOT_ASSERTED:toy fixture "
                  "(not formal) must be asserted by the "
                  "caller; formal_assets_present=0");
  ImportBatchMergedChainConsoleReportConfig report_cfg;
  report_cfg.width = cfg.width;
  report_cfg.formal_assets_present =
      cfg.formal_assets_present;
  report_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchMergedChainConsoleReport report =
      render_import_batch_merged_chain_console_report(
          reports, worker_counts, report_cfg);
  if (!report.ok())
    return refuse(prefix + "REPORT_REFUSED:" + report.error);
  ImportBatchVerdictProgressDeterminismReportConfig chain_cfg;
  chain_cfg.width = cfg.width;
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          reports, worker_counts, chain_cfg);
  if (!chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" + chain.error);
  if (chain.formal_assets_present != 0 ||
      chain.chain_hash != report.chain_hash ||
      chain.segments.size() != 5)
    return refuse(prefix + "CHAIN_REPORT_DISAGREE:chain_"
                           "hash=" +
                  advance21_detail::hex64(chain.chain_hash) +
                  ":report_chain_hash=" +
                  advance21_detail::hex64(report.chain_hash) +
                  ":segments=" +
                  std::to_string(chain.segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(chain.formal_assets_present));
  return render_import_batch_full_verify_console_merged_report(
      report, chain.segments, cfg);
}

}  // namespace wf::milestone
