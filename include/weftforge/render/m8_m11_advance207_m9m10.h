// Shuttleforge M8-M11 advance, two-hundred-seventh
// cut, A group (M9+M10 only; AICL/M11 live in
// their own advance207 header) (2026-12-28, based
// on advance206). Wiring pieces only; M8
// v205/preset v203 is the tools/native guardrail
// part:
//
//  M9+: rotating spot-check encode, thirty-seventh
//      round, camera_fresh_rerender class at
//      rotation_index=147 (closing the thirty-seventh
//      round; advance204 opened it at index 144
//      synthetic_static, advance205 index 145
//      camera_motion, advance206 index 146
//      beach_v17) with default_2m pinned
//      (bitrate 2000000, maxrate 2400000, bufsize
//      600000): VBV bound 3000000 equals the
//      3000000 window cap, so
//      guarantees_window_cap=true for this
//      observation profile, bound-checked and
//      written out explicitly; a guarantees=false
//      downgrade claim or any other profile
//      (tight_2p5m included) refuses by name,
//      never downgraded. Honest caliber: the dry
//      four-category record for
//      camera_fresh_rerender stays
//      guarantees=false (its tight-profile
//      fixture), disclosed in every judged line
//      as dry_category_guarantees=false_disclosed;
//      guarantees here is bound-checked only and
//      never claimed dual-checked against the
//      dry summary (bound==cap is the only
//      dual-checked class, e.g. beach_v17 dry
//      guarantees=true; dry false classes are
//      never upgraded). Frame source is synthetic
//      CPU per-frame re-render, disclosed verbatim
//      (fresh_per_frame_rerender+synthetic+cpu+
//      not_advance26_tri_frames required): every
//      frame re-evaluated from the synthetic CPU
//      scene (sky/sun/clouds/sea/sand/rocks/grain,
//      thirty-seventh-round phase offset +329 in the
//      canvas cloud term, advancing per frame),
//      never derived, never a capture, never the
//      advance26 tri frames; derived / capture /
//      tri claims and an undisclosed source
//      refuse by name, as does either replay
//      impersonation. Frame complexity mandatory
//      (pairs=frames-1, mean abs per-channel
//      frame diff + 0.01; grain is per-frame, so
//      complexity is grain-heavy, disclosed).
//      real_encode is explicit (true requires
//      ffmpeg+libx264 strict VBV, false requires
//      observation_replay; this cut's real ffmpeg
//      strict-VBV encode (-b:v 2000k -maxrate
//      2400k -bufsize 600k -g 96 -keyint_min 96
//      -sc_threshold 0 -x264-params
//      vbv-maxrate=2400:vbv-bufsize=600:
//      nal-hrd=vbr) over fresh synthetic CPU
//      frames measured worst sliding-1s
//      (24-packet, pts-ordered) window 2086664
//      bps, avg 1637164 bps, PSNR 34.75 dB
//      (ffmpeg psnr average) at
//      640x360/96f/24fps, complexity mean 7.5913
//      peak 7.6603 min 7.5337 pairs 95,
//      held=true -- the unit test replays that
//      observation and says so, real_encode=
//      false). held = measured worst sliding-1s
//      window <= cap && PSNR >= floor; a measured
//      miss is held=false, not a refusal. Legacy
//      red 3031632 stays retained held=false on
//      every result, refusals included. Hardware
//      encode / real GPU NOT_VERIFIED.
//
//  M10+: advance206 three-hundred-fifty-two-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (three-hundred-
//      fifty-four stages) --
//      cross_check_advance207_m10_digest_export()
//      takes the held advance206 result plus
//      handed manifest bytes and crosses them:
//      base stages pinned to the advance206 list,
//      base manifest byte-equal to the
//      three-hundred-fifty-two-stage manifest
//      rebuilt from the held advance205 base,
//      mismatched=3 / unaffected=documents-3
//      (unaffected=2 on the five-document
//      fixture), then the handed bytes byte-equal
//      to the three-hundred-fifty-four-stage
//      manifest rebuilt from the held result
//      alone. The export overload writes the
//      manifest to its own directory (never
//      clobbering), reads it back and crosses; a
//      refusing cross-check removes the file it
//      just wrote. Any forged base/manifest
//      refuses by name with no lines, no stages
//      and no JSON (no half product). Pure
//      file/data; real vsync / GPU / audio
//      NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance206_m9m10.h"

namespace wf::milestone {



// ============================ M9+ ===========================
// Rotating spot-check encode, thirty-seventh round,
// camera_fresh_rerender class at rotation_index=147
// (closing the thirty-seventh round; advance204
// opened it at index 144 synthetic_static,
// advance205 index 145 camera_motion, advance206
// index 146 beach_v17),
// default_2m pinned,
// guarantees=true (bound 3000000 == cap 3000000),
// fresh-only, never the advance26 tri frames.
inline constexpr std::int64_t kVbvRotate37FreshIndex = 147;
inline constexpr std::int64_t kVbvRotate37FreshRound = 37;
inline constexpr std::int64_t
    kVbvRotate37FreshBitrateBps = 2'000'000;
inline constexpr std::int64_t
    kVbvRotate37FreshMaxrateBps = 2'400'000;
inline constexpr std::int64_t
    kVbvRotate37FreshBufsizeBits = 600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotate37FreshBoundBps =
    kVbvRotate37FreshMaxrateBps +
    kVbvRotate37FreshBufsizeBits;
inline constexpr const char* kVbvRotate37FreshProfile =
    "default_2m";
inline constexpr const char*
    kVbvRotate37FreshNotTriToken =
        "not_advance26_tri_frames";
inline constexpr const char*
    kVbvRotate37FreshNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate37FreshEncodeInput {
  VbvRotateEncodeObservation obs;
  // Fresh-only this cut: must stay true. A derived
  // claim (false) refuses by name; there is no
  // derived mode at rotation index 147.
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

struct VbvRotate37FreshEncode {
  std::string error;  // "" when judged (held or not)
  VbvFourCategoryDryBatch dry;  // dry batch record
  std::string profile_name = kVbvRotate37FreshProfile;
  std::int64_t rotation_index = kVbvRotate37FreshIndex;
  std::int64_t rotation_round = kVbvRotate37FreshRound;
  bool real_encode = false;
  bool fresh_per_frame_rerender = true;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // True on a judged result: bound == cap for
  // default_2m. False only on refusal. The dry
  // category record stays guarantees=false
  // (tight profile fixture), disclosed in lines;
  // guarantees here is bound-checked only, never
  // claimed dual-checked against the dry summary.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate37FreshBoundBps;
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
// observation at rotation index 147 (thirty-seventh
// round) and default_2m. Profile/guarantees-
// downgrade/disclosure/replay shape refuses by
// name here; the dry batch is replayed and its
// fresh-category guarantees=false record is
// disclosed, guarantees=true is bound-checked
// only (bound 3000000 == cap), held verdict
// computed from the observation.
inline VbvRotate37FreshEncode run_vbv_rotate37_fresh_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotate37FreshEncodeInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  const VbvRotateEncodeObservation& obs = in.obs;
  VbvRotate37FreshEncode out;
  out.real_encode = obs.real_encode;
  out.fresh_per_frame_rerender =
      in.fresh_per_frame_rerender;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    VbvFourCategoryDryBatch fresh_dry;
    out.dry = std::move(fresh_dry);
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
    // Legacy red stays retained even on refusal.
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE37_FRESH_ENCODE_";
  if (vbv_rotate_category(147) != kVbvFreshCameraCategory)
    return refuse(prefix + "ROTATION_DRIFT:index=147:selected=" +
                  vbv_rotate_category(147) +
                  ":expected=camera_fresh_rerender");
  if (obs.category != kVbvFreshCameraCategory)
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=147:selected="
                           "camera_fresh_rerender"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate37FreshBitrateBps ||
      obs.maxrate_bps != kVbvRotate37FreshMaxrateBps ||
      obs.bufsize_bits != kVbvRotate37FreshBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate37FreshProfile) +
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
                           "category=camera_fresh_rerender"
                           ":profile=default_2m"
                           ":vbv_bound_bps=3000000"
                           ":window_cap_bps=3000000"
                           ":bound_equals_cap=true"
                           ":guarantees_window_cap=true"
                           ":guarantees_checked=bound_only"
                           ":dry_category_guarantees="
                           "false_disclosed"
                           ":never_downgraded=true");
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
                           ":rotation_index=147 is fresh-only"
                           ":derived frames never enter "
                           "the thirty-seventh-round fresh slot");
  const std::string& src = obs.frame_source;
  const bool has_not_tri =
      src.find(kVbvRotate37FreshNotTriToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate37FreshNotFreshToken) !=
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
                  kVbvRotate37FreshNotTriToken);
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

  if (obs.measured_window_bps <= 0 ||
      obs.measured_avg_bps <= 0 || obs.frames < 24 ||
      obs.width <= 0 || obs.height <= 0 ||
      obs.width % 2 != 0 || obs.height % 2 != 0 ||
      obs.fps <= 0 || obs.fps > 60 ||
      !std::isfinite(obs.measured_psnr_db) ||
      obs.measured_psnr_db <= 0.0 ||
      obs.measured_psnr_db > 80.0 ||
      obs.psnr_floor_db <= 0.0 || obs.psnr_floor_db > 60.0)
    return refuse(prefix + "OBSERVATION_INVALID:window=" +
                  std::to_string(obs.measured_window_bps) +
                  ":avg=" +
                  std::to_string(obs.measured_avg_bps) +
                  ":frames=" + std::to_string(obs.frames));
  VbvFourCategoryDryBatch dry =
      run_vbv_four_category_dry_batch(dry_inputs);
  if (!dry.ok())
    return refuse(prefix + "DRY_BATCH_REFUSED:" + dry.error);
  const VbvFourCategoryDryCategorySummary* summary =
      nullptr;
  for (const VbvFourCategoryDryCategorySummary& sm :
       dry.category_summaries)
    if (sm.category == kVbvFreshCameraCategory)
      summary = &sm;
  if (!dry.passed || dry.encode_runs != 0 ||
      dry.render_runs != 0 || !dry.dry_run ||
      dry.legacy_failure_window_bps != 3'031'632 ||
      dry.legacy_held || !dry.legacy_retained ||
      summary == nullptr || summary->runs <= 0 ||
      summary->held != summary->runs ||
      summary->guarantees_false != summary->runs)
    return refuse(prefix + "DRY_SHAPE:passed=" +
                  bool_name(dry.passed) +
                  ":dry_category_guarantees=false"
                  ":expected=held dry batch, fresh "
                  "category guarantees_false==runs");
  out.window_within_cap =
      obs.measured_window_bps <= obs.window_cap_bps;
  out.psnr_above_floor =
      obs.measured_psnr_db >= obs.psnr_floor_db;
  out.held = out.window_within_cap && out.psnr_above_floor;
  out.guarantees_window_cap = true;
  out.complexity_mean = in.complexity_mean;
  out.complexity_peak = in.complexity_peak;
  out.complexity_min = in.complexity_min;
  out.complexity_pairs = in.complexity_pairs;
  out.complexity_measured = true;
  out.lines = dry.lines;
  out.dry = std::move(dry);
  out.lines.push_back(
      "M9_ROTATE37_FRESH_ENCODE rotation_index=147"
      " rotation_round=37"
      " selected_category=camera_fresh_rerender"
      " profile=default_2m frame_source=" +
      obs.frame_source +
      " fresh_per_frame_rerender=true synthetic=true"
      " cpu_scene=true derived=false capture=false"
      " advance26_tri_frames=false"
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " bitrate_bps=2000000 maxrate_bps=2400000"
      " bufsize_bits=600000 vbv_bound_bps=3000000"
      " window_cap_bps=3000000 bound_equals_cap=true"
      " guarantees_window_cap=true"
      " guarantees_checked=bound_only"
      " dry_category_guarantees=false_disclosed never_downgraded=true"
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
  h = hash_mix(h, out.dry.hash);
  h = hash_str(h, out.profile_name);
  h = hash_mix(h, 147u);  // rotation_index, thirty-seventh round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true (bound-checked)
  h = hash_mix(h, 4u);  // fresh_per_frame_rerender=true
  h = hash_double_milli(h, in.complexity_mean);
  h = hash_double_milli(h, in.complexity_peak);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}



// ============================ M10+ ==========================
// Advance207: advance206 three-hundred-fifty-two
// stages + summary-audit digest chain read-back /
// cross-check = three-hundred-fifty-four stages.
// Clean short names (advance76 on).

inline constexpr const char* kAdvance207M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance207_v1";

struct Advance207M10Result {
  std::string error;  // "" when chain + digest held
  Advance206M10Result base;  // 352 stages
  std::string manifest_json;       // 354-stage
  std::string prev_manifest_json;  // advance206
  std::vector<std::string> stages;  // 354 on success
  std::int64_t document_count = 0;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::uint64_t chain_hash = 0;
  std::uint64_t prev_chain_hash = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
advance207_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance206_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance207_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance207_cross_check");
    return stages;
  }();
  return kStages;
}

// Three-hundred-forty-six-stage manifest rebuilt
// from the held advance206 result alone.
// localized_ids and total_bytes are carried
// verbatim from the held three-hundred-fifty-two-
// stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance207_m10_manifest(
    const Advance206M10Result& base) {
  const std::string& prev = base.manifest_json;
  const std::string ids_key = "\"localized_ids\": [";
  const std::size_t ids_at = prev.find(ids_key);
  const std::size_t ids_end =
      ids_at == std::string::npos
          ? std::string::npos
          : prev.find(']', ids_at + ids_key.size());
  const std::string bytes_key = "\"total_bytes\": ";
  const std::size_t bytes_at = prev.find(bytes_key);
  if (ids_at == std::string::npos ||
      ids_end == std::string::npos ||
      bytes_at == std::string::npos)
    return "";
  const std::string ids = prev.substr(
      ids_at + ids_key.size(),
      ids_end - ids_at - ids_key.size());
  std::size_t bytes_end = bytes_at + bytes_key.size();
  while (bytes_end < prev.size() &&
         prev[bytes_end] >= '0' && prev[bytes_end] <= '9')
    ++bytes_end;
  const std::string total_bytes = prev.substr(
      bytes_at + bytes_key.size(),
      bytes_end - bytes_at - bytes_key.size());
  if (total_bytes.empty()) return "";
  std::string json = "{\n  \"schema\": \"";
  json += kAdvance207M10Schema;
  json += "\",\n  \"stage_count\": 354,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance207_m10_stages();
  for (std::size_t i = 0; i < stages.size(); ++i) {
    if (i > 0) json += ", ";
    json += "\"" + stages[i] + "\"";
  }
  json += "],\n  \"document_count\": " +
          std::to_string(base.document_count) +
          ",\n  \"localized_ids\": [" + ids +
          "],\n  \"mismatched\": " +
          std::to_string(base.mismatched) +
          ",\n  \"unaffected\": " +
          std::to_string(base.unaffected) +
          ",\n  \"total_bytes\": " + total_bytes +
          ",\n  \"prev_chain_hash\": \"" +
          advance21_detail::hex64(base.chain_hash) +
          "\"\n}\n";
  return json;
}

inline Advance207M10Result
cross_check_advance207_m10_digest_export(
    Advance206M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance207M10Result out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.manifest_json.clear();
    out.prev_manifest_json.clear();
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
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages != advance206_m10_stages() ||
      out.base.mismatched != 3 ||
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
                  ":expected=352 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance206 manifest byte-matches the
  // manifest rebuilt from its held advance196
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance206_m10_manifest(out.base.base);
  if (out.base.manifest_json != rebuilt_prev) {
    std::size_t diff = 0;
    while (diff < out.base.manifest_json.size() &&
           diff < rebuilt_prev.size() &&
           out.base.manifest_json[diff] ==
               rebuilt_prev[diff])
      ++diff;
    return refuse(
        prefix +
        "PREV_MANIFEST_BYTES_DISAGREE:held_bytes=" +
        std::to_string(out.base.manifest_json.size()) +
        ":rebuilt_bytes=" +
        std::to_string(rebuilt_prev.size()) +
        ":first_diff_offset=" + std::to_string(diff));
  }
  if (manifest_json.empty())
    return refuse(prefix + "MANIFEST_EMPTY");
  const std::string manifest =
      build_advance207_m10_manifest(out.base);
  if (manifest.empty() || manifest_json != manifest) {
    std::size_t diff = 0;
    while (diff < manifest_json.size() &&
           diff < manifest.size() &&
           manifest_json[diff] == manifest[diff])
      ++diff;
    return refuse(
        prefix +
        "MANIFEST_BYTES_DISAGREE:handed_bytes=" +
        std::to_string(manifest_json.size()) +
        ":manifest_bytes=" +
        std::to_string(manifest.size()) +
        ":first_diff_offset=" + std::to_string(diff));
  }
  out.manifest_json = manifest;
  out.prev_manifest_json = out.base.manifest_json;
  out.stages = advance207_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=354 documents=" +
      std::to_string(out.document_count) +
      " mismatched=3 unaffected=" +
      std::to_string(out.unaffected) + " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " prev_chain_hash=" +
      advance21_detail::hex64(out.prev_chain_hash) +
      " summary_audit_digest_readback=true"
      " summary_audit_digest_cross_check=true"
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

// Export overload: three-hundred-fifty-two-stage
// manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance207M10Result export_advance207_m10_digest(
    Advance206M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance207M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance207.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance207_m10_manifest(base);
    if (!file) {
      std::filesystem::remove(path, ec);
      out.error = prefix + "WRITE_FAILED:path=" + path.string();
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
      out.error = prefix + "READ_FAILED:path=" + path.string();
      out.base = std::move(base);
      return out;
    }
  }
  out = cross_check_advance207_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}
}  // namespace wf::milestone
