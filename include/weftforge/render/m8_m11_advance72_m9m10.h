// Shuttleforge M8-M11 advance, seventy-second cut,
// C group (M9+M10 only; AICL/M11 live in their own
// advance72 header) (2026-12-26, based on
// advance71). Wiring pieces only; M8 v70/preset
// v68 is the tools/native guardrail part:
//
//  M9+: rotating spot-check encode, tenth round,
//      camera_fresh_rerender class at
//      rotation_index=39 (closing the tenth
//      round; advance69 index 36 synthetic_static,
//      advance70 index 37 camera_motion,
//      advance71 index 38 beach_v17) with
//      tight_2p5m pinned (bitrate 2500000,
//      maxrate 2800000, bufsize 560000): VBV
//      bound 3360000 exceeds the 3000000 window
//      cap, so guarantees_window_cap=false,
//      written out explicitly and dual-checked
//      against bound and dry category summary
//      (advance29); a guarantees=true upgrade or
//      any other profile (default_2m included)
//      refuses by name, never upgraded. Frame
//      source is synthetic CPU per-frame
//      re-render, disclosed verbatim
//      (fresh_per_frame_rerender+synthetic+cpu+
//      not_advance26_tri_frames required): every
//      frame re-evaluated from the synthetic CPU
//      scene (sky/sun/clouds/sea/sand/rocks/grain,
//      tenth-round phase), never derived, never
//      a capture, never the advance26 tri frames;
//      derived / capture / tri claims and an
//      undisclosed source refuse by name, as does
//      either replay impersonation. Frame
//      complexity mandatory (pairs=frames-1,
//      mean abs per-channel frame diff; grain is
//      per-frame, so complexity is grain-heavy,
//      disclosed). real_encode is explicit (true
//      requires ffmpeg+libx264 strict VBV, false
//      requires observation_replay; this cut's
//      real ffmpeg strict-VBV encode (-b:v 2500k
//      -maxrate 2800k -bufsize 560k -x264-params
//      vbv-maxrate=2800:vbv-bufsize=560:
//      nal-hrd=vbr) over fresh synthetic CPU
//      frames measured worst sliding-1s
//      (24-packet) window 2294056 bps, avg
//      1887928 bps, PSNR 42.13 dB (ffmpeg psnr
//      average) at 640x360/96f/24fps, complexity
//      mean 3.2510 peak 3.6314 min 3.1623 pairs
//      95, held=true -- the unit test replays that
//      observation and says so, real_encode=false).
//      held = measured worst sliding-1s window <=
//      cap && PSNR >= floor; a measured miss is
//      held=false, not a refusal. Legacy red
//      3031632 stays retained held=false on every
//      result, refusals included. Hardware encode
//      / real GPU NOT_VERIFIED.
//
//  M10+: advance71 eighty-two-stage chain joined
//      to a summary-audit digest chain read-back
//      layer (eighty-four stages) --
//      cross_check_..._summary_audit_digest..._
//      audit_export() takes the held advance71
//      result plus handed manifest bytes and
//      crosses them: base stages pinned to the
//      advance71 list, base manifest byte-equal
//      to the eighty-two-stage manifest rebuilt
//      from the held advance70 base,
//      mismatched=3 / unaffected=documents-3,
//      then the handed bytes byte-equal to the
//      eighty-four-stage manifest rebuilt from
//      the held result alone. The export overload
//      writes the manifest to its own directory
//      (never clobbering), reads it back and
//      crosses; a refusing cross-check removes
//      the file it just wrote. Any forged
//      base/manifest refuses by name with no
//      lines, no stages and no JSON (no half
//      product). Pure file/data; real vsync /
//      GPU / audio NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance71_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, tenth round,
// camera_fresh_rerender class (closing the tenth round),
// tight_2p5m pinned,
// guarantees=false (bound 3360000 > cap 3000000),
// fresh-only, never the advance26 tri frames.
inline constexpr std::int64_t kVbvRotate10FreshIndex = 39;
inline constexpr std::int64_t kVbvRotate10FreshRound = 10;
inline constexpr std::int64_t
    kVbvRotate10FreshBitrateBps = 2'500'000;
inline constexpr std::int64_t
    kVbvRotate10FreshMaxrateBps = 2'800'000;
inline constexpr std::int64_t
    kVbvRotate10FreshBufsizeBits = 560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotate10FreshBoundBps =
    kVbvRotate10FreshMaxrateBps +
    kVbvRotate10FreshBufsizeBits;
inline constexpr const char* kVbvRotate10FreshProfile =
    "tight_2p5m";
inline constexpr const char*
    kVbvRotate10FreshNotTriToken =
        "not_advance26_tri_frames";
inline constexpr const char*
    kVbvRotate10FreshNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate10FreshEncodeInput {
  VbvRotateEncodeObservation obs;
  // Fresh-only this cut: must stay true. A derived
  // claim (false) refuses by name; there is no
  // derived mode at rotation index 39.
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

struct VbvRotate10FreshEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 39
  std::string profile_name = kVbvRotate10FreshProfile;
  std::int64_t rotation_index = kVbvRotate10FreshIndex;
  std::int64_t rotation_round = kVbvRotate10FreshRound;
  bool real_encode = false;
  bool fresh_per_frame_rerender = true;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000, and
  // an upgrade claim refuses instead of flipping it.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate10FreshBoundBps;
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
// observation at rotation index 39 (tenth round)
// and tight_2p5m. Profile/guarantees-upgrade/
// disclosure/replay shape refuses by name here;
// everything else (dry batch, category, encoder
// honesty, guarantees dual check against bound AND
// dry summary, held verdict) is the advance29
// layer at rotation index 39, wrapped by name.
inline VbvRotate10FreshEncode run_vbv_rotate10_fresh_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotate10FreshEncodeInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  const VbvRotateEncodeObservation& obs = in.obs;
  VbvRotate10FreshEncode out;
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
  const std::string prefix = "M9_ROTATE10_FRESH_ENCODE_";
  if (vbv_rotate_category(39) != kVbvFreshCameraCategory)
    return refuse(prefix + "ROTATION_DRIFT:index=39:selected=" +
                  vbv_rotate_category(39) +
                  ":expected=camera_fresh_rerender");
  if (obs.category != kVbvFreshCameraCategory)
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=39:selected="
                           "camera_fresh_rerender"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate10FreshBitrateBps ||
      obs.maxrate_bps != kVbvRotate10FreshMaxrateBps ||
      obs.bufsize_bits != kVbvRotate10FreshBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate10FreshProfile) +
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
                           ":rotation_index=39 is fresh-only"
                           ":derived frames never enter "
                           "the tenth-round fresh slot");
  const std::string& src = obs.frame_source;
  const bool has_not_tri =
      src.find(kVbvRotate10FreshNotTriToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate10FreshNotFreshToken) !=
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
                  kVbvRotate10FreshNotTriToken);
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
      run_vbv_dry_batch_rotate_encode(dry_inputs, 39, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != kVbvFreshCameraCategory ||
      rotate.rotation_index != 39 ||
      rotate.vbv_bound_bps != kVbvRotate10FreshBoundBps ||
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
      "M9_ROTATE10_FRESH_ENCODE rotation_index=39"
      " rotation_round=10"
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
  h = hash_mix(h, 39u);  // rotation_index, tenth round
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
// Advance71 eighty-two stages + summary-audit-
// digest chain read-back / cross-check =
// eighty-four stages.
inline constexpr const char*
    kAvOffsetSvgBatchBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditSchema =
        "wf_av_offset_svg_batch_batch_index_audit_export_full_"
        "summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_v1";

struct AvOffsetSvgBatchMulti3EightyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport {
  std::string error;  // "" when chain + audit held
  // Held advance71 result (eighty-two stages).
  AvOffsetSvgBatchMulti3EightyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
      base;
  std::string summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json;  // 84-stage
  std::string prev_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json;  // adv71
  std::vector<std::string> stages;  // 84 on success
  std::int64_t document_count = 0;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::uint64_t chain_hash = 0;       // FNV-1a of audit
  std::uint64_t prev_chain_hash = 0;  // advance71 chain_hash
  std::vector<std::string> lines;     // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        av_offset_svg_batch_multi3_eighty_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_digest_"
        "audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_digest_"
        "audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_cross_check");
    return stages;
  }();
  return kStages;
}

// Seventy-eight-stage summary-audit-digest chain
// manifest rebuilt from the held advance71
// result alone.
inline std::string
build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_manifest(
    const AvOffsetSvgBatchMulti3EightyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport&
        base) {
  std::string json = "{\n  \"schema\": \"";
  json +=
      kAvOffsetSvgBatchBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditSchema;
  json += "\",\n  \"stage_count\": 84,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export_stages();
  for (std::size_t i = 0; i < stages.size(); ++i) {
    if (i > 0) json += ", ";
    json += "\"" + stages[i] + "\"";
  }
  json += "],\n  \"document_count\": " +
          std::to_string(base.document_count) +
          ",\n  \"localized_ids\": [";
  for (std::size_t i = 0; i < base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.localized_ids.size();
       ++i) {
    if (i > 0) json += ", ";
    json += "\"" + base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.localized_ids[i] + "\"";
  }
  json += "],\n  \"mismatched\": " +
          std::to_string(base.mismatched) +
          ",\n  \"unaffected\": " +
          std::to_string(base.unaffected) +
          ",\n  \"total_bytes\": " +
          std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.total_bytes) +
          ",\n  \"prev_chain_hash\": \"" +
          advance21_detail::hex64(base.chain_hash) +
          "\"\n}\n";
  return json;
}

inline AvOffsetSvgBatchMulti3EightyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
cross_check_av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
    AvOffsetSvgBatchMulti3EightyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
        base,
    const std::string& summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json) {
  using namespace advance17_detail;
  AvOffsetSvgBatchMulti3EightyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
      out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.clear();
    out.prev_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json.clear();
    out.stages.clear();
    out.document_count = 0;
    out.mismatched = 0;
    out.unaffected = 0;
    out.chain_hash = 0;
    out.prev_chain_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_EIGHTY_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages !=
          av_offset_svg_batch_multi3_eighty_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export_stages() ||
      out.base.mismatched != 3 ||
      out.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.localized_ids.size() != 3 ||
      out.base.document_count < 4 ||
      out.base.unaffected != out.base.document_count - 3)
    return refuse(prefix + "BASE_SHAPE:stages=" +
                  std::to_string(out.base.stages.size()) +
                  ":documents=" +
                  std::to_string(out.base.document_count) +
                  ":mismatched=" +
                  std::to_string(out.base.mismatched) +
                  ":unaffected=" +
                  std::to_string(out.base.unaffected) +
                  ":expected=82 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance71 manifest byte-matches the
  // manifest rebuilt from its held advance70
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_manifest(
          out.base.base);
  if (out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json != rebuilt_prev) {
    std::size_t diff = 0;
    while (diff < out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json.size() &&
           diff < rebuilt_prev.size() &&
           out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json[diff] == rebuilt_prev[diff])
      ++diff;
    return refuse(prefix +
                  "PREV_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_BYTES_DISAGREE:held_bytes=" +
                  std::to_string(out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json.size()) +
                  ":rebuilt_bytes=" +
                  std::to_string(rebuilt_prev.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  if (summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.empty())
    return refuse(prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EMPTY");
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_manifest(
          out.base);
  if (summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json != manifest) {
    std::size_t diff = 0;
    while (diff < summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.size() &&
           diff < manifest.size() &&
           summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json[diff] == manifest[diff])
      ++diff;
    return refuse(prefix +
                  "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_BYTES_DISAGREE:handed_bytes=" +
                  std::to_string(summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.size()) +
                  ":manifest_bytes=" +
                  std::to_string(manifest.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  out.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json = manifest;
  out.prev_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json = out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json;
  out.stages =
      av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_EIGHTY_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_EXPORT stages=84 documents=" +
      std::to_string(out.document_count) + " mismatched=3"
      " unaffected=" +
      std::to_string(out.unaffected) + " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " prev_chain_hash=" +
      advance21_detail::hex64(out.prev_chain_hash) +
      " summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_readback=true"
      " summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_cross_check=true"
      " artifacts_trusted_structs=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.base.hash);
  h = hash_mix(h, out.chain_hash);
  h = hash_mix(h, out.prev_chain_hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Export overload: summary-audit-digest chain
// manifest into its
// own directory (never clobbering), read back,
// crossed. A refusing cross-check removes the file
// just written.
inline AvOffsetSvgBatchMulti3EightyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
export_av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
    AvOffsetSvgBatchMulti3EightyStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
        base,
    const std::filesystem::path& summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_dir) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_EIGHTY_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EXPORT_";
  AvOffsetSvgBatchMulti3EightyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
      out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  // Short export name (208th cut B group): the
  // original 152+ char name plus the long temp
  // dir crossed Windows MAX_PATH at advance71
  // (reverify7 failures=4); advance76+ already
  // use this digest_chain_advanceN form.
  const std::filesystem::path path =
      summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_dir /
      "digest_chain_advance72.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_TARGET_EXISTS:path=" +
                path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file)
      file << build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_digest_audit_digest_audit_manifest(
          base);
    if (!file) {
      std::filesystem::remove(path, ec);
      out.error = prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_WRITE_FAILED:path=" +
                  path.string();
      out.base = std::move(base);
      return out;
    }
  }
  std::string on_disk;
  {
    std::ifstream in(path, std::ios::binary);
    if (in)
      on_disk.assign(std::istreambuf_iterator<char>(in),
                     std::istreambuf_iterator<char>());
    if (!in || on_disk.empty()) {
      std::filesystem::remove(path, ec);
      out.error = prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_READ_FAILED:path=" +
                  path.string();
      out.base = std::move(base);
      return out;
    }
  }
  out = cross_check_av_offset_svg_batch_multi3_eighty_two_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
