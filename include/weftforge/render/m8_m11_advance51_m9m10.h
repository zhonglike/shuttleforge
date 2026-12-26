// Shuttleforge M8-M11 advance, fifty-first cut,
// B group (M9+M10 only; AICL/M11 live in their own
// advance51 header) (2026-12-26, based on
// advance50). Wiring pieces only; M8 untouched:
//
//  M9+: rotating spot-check encode, sixth round,
//      beach_v17 class --
//      run_vbv_rotate6_beach_encode() is the
//      advance29 rotation at index 22 (beach_v17
//      again, sixth round of the four classes
//      synthetic_static / camera_motion /
//      beach_v17 / camera_fresh_rerender, after
//      advance50's index 21 camera_motion) with
//      the profile pinned to default_2m (bitrate
//      2000000, maxrate 2400000, bufsize 600000):
//      the VBV bound 3000000 equals the 3000000
//      window cap, so guarantees_window_cap=true,
//      written out explicitly and dual-checked
//      against both the bound and the dry category
//      summary (advance29); downgrading it to false
//      or any other profile (tight_2p5m included)
//      refuses by name, never downgraded. Frame
//      source is synthetic + derived pan-crop,
//      disclosed verbatim: never a fresh per-frame
//      re-render, never an original capture, never
//      a camera capture, never the original
//      beach_v17 frames; capture / fresh claims
//      and an undisclosed source (synthetic+
//      derived+pan_crop+not_original_capture+
//      not_fresh_per_frame_rerender required)
//      refuse by name. real_encode is explicit as
//      in advance29-50 (true requires
//      ffmpeg+libx264 strict VBV, false requires
//      observation_replay, either impersonation
//      refuses by name; the demo runs the real
//      ffmpeg encode over derived pan-crop frames,
//      the unit test replays an observation and
//      says so, real_encode=false). held =
//      measured worst sliding-1s window <= cap &&
//      PSNR >= floor; a measured miss is a
//      held=false verdict, not a refusal. Legacy
//      red 3031632 stays retained held=false on
//      every result, refusals included. Hardware
//      encode / real GPU NOT_VERIFIED.
//
//  M10+: advance50 forty-stage batch index chain
//      export-full joined to an audit chain
//      export-full read-back layer --
//      run_av_offset_svg_batch_multi3_forty_stage_
//      audit_chain_export_full_export() runs the
//      advance50 chain (forty stages), exports
//      the audit chain export-full manifest JSON
//      (schema, the forty-two stage names,
//      documents, localized ids/positions,
//      mismatched/unaffected and the verify /
//      audit / index / batch / prev-chain hashes)
//      to its own directory
//      (audit_chain_export_full_readback, read
//      back from disk, never clobbering an
//      existing file), then crosses the read-back
//      manifest bytes x previous chain manifest
//      bytes x audit bytes x index bytes x entries
//      (audit_chain_export_full_cross_check):
//      handed manifest byte-equal to the manifest
//      rebuilt from the held advance50 result,
//      handed prev-chain bytes byte-equal to the
//      advance50 chain manifest, handed audit /
//      index bytes byte-equal to the audit / batch
//      index exports, entries field by field, and
//      the advance35 raw-artifacts cross-check
//      with no struct trusted for the JSON side
//      (exactly three mismatched localized
//      documents, mismatched=3, unaffected=2).
//      Forty-two stages total. Any forged
//      manifest/prev-chain/audit/index/entry
//      refuses by name with no lines, no stages
//      and no JSON (no half product); the one-call
//      run removes the manifest file it just wrote
//      if the cross-check refuses. Pure file/data;
//      real vsync / GPU / audio NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance50_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, sixth round,
// beach_v17 class, default_2m pinned,
// guarantees=true (bound 3000000 == cap 3000000).
inline constexpr std::int64_t
    kVbvRotate6BeachBitrateBps = 2'000'000;
inline constexpr std::int64_t
    kVbvRotate6BeachMaxrateBps = 2'400'000;
inline constexpr std::int64_t
    kVbvRotate6BeachBufsizeBits = 600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotate6BeachBoundBps =
    kVbvRotate6BeachMaxrateBps +
    kVbvRotate6BeachBufsizeBits;
inline constexpr const char* kVbvRotate6BeachProfile =
    "default_2m";
inline constexpr const char*
    kVbvRotate6BeachNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate6BeachNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate6BeachEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 22
  std::string profile_name = kVbvRotate6BeachProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always true on a judged result: bound == cap.
  // False only on refusal (no verdict at all).
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate6BeachBoundBps;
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

// Dry batch + beach_v17 spot-check observation at
// rotation index 22 (sixth round) and default_2m.
// Profile/guarantees-downgrade/disclosure/replay
// shape refuses by name here; everything else (dry
// batch, category, encoder honesty, guarantees
// dual check against bound AND dry summary, held
// verdict) is the advance29 layer at rotation
// index 22, wrapped by name.
inline VbvRotate6BeachEncode run_vbv_rotate6_beach_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate6BeachEncode out;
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
  const std::string prefix = "M9_ROTATE6_BEACH_ENCODE_";
  if (vbv_rotate_category(22) != "beach_v17")
    return refuse(prefix + "ROTATION_DRIFT:index=22:selected=" +
                  vbv_rotate_category(22) +
                  ":expected=beach_v17");
  if (obs.category != "beach_v17")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=22:selected=beach_v17"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate6BeachBitrateBps ||
      obs.maxrate_bps != kVbvRotate6BeachMaxrateBps ||
      obs.bufsize_bits != kVbvRotate6BeachBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate6BeachProfile) +
                  ":bitrate_bps=" +
                  std::to_string(obs.bitrate_bps) +
                  ":maxrate_bps=" +
                  std::to_string(obs.maxrate_bps) +
                  ":bufsize_bits=" +
                  std::to_string(obs.bufsize_bits) +
                  ":window_cap_bps=" +
                  std::to_string(obs.window_cap_bps) +
                  ":expected=2000000/2400000/600000/3000000"
                  ":tight_2p5m_refused=true");
  if (!obs.guarantees_window_cap)
    return refuse(prefix + "GUARANTEES_MUST_BE_TRUE:"
                           "category=beach_v17"
                           ":profile=default_2m"
                           ":vbv_bound_bps=3000000"
                           ":window_cap_bps=3000000"
                           ":bound_equals_cap=true"
                           ":guarantees_window_cap=true"
                           ":guarantees_dual_checked="
                           "bound+dry_summary"
                           ":never_downgraded=true");
  // Replay impersonation, both directions, named
  // before the advance29 encoder check wraps it.
  if (obs.real_encode && obs.encoder == "observation_replay")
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
  // Frame disclosure: synthetic + derived +
  // pan_crop + not_original_capture + not_fresh
  // token, never a capture claim, never a
  // fresh-rerender claim, never the original
  // beach_v17 frames. Impersonation (capture/fresh
  // claim) is named before a merely missing token.
  // The negated tokens themselves are not claims.
  const std::string& src = obs.frame_source;
  const bool has_not_capture =
      src.find(kVbvRotate6BeachNotCaptureToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate6BeachNotFreshToken) !=
      std::string::npos;
  const bool capture_claim =
      (src.find("original_capture") != std::string::npos &&
       !has_not_capture) ||
      (src.find("camera_capture") != std::string::npos &&
       src.find("not_camera_capture") ==
           std::string::npos) ||
      src.find("real_capture") != std::string::npos ||
      src.find("original_frames") != std::string::npos ||
      src.find("original_beach") != std::string::npos;
  if (capture_claim)
    return refuse(prefix + "FRAME_SOURCE_CAPTURE_CLAIM:"
                           "frame_source=" +
                  src +
                  ":synthetic derived pan-crop frames "
                  "never pose as an original capture or "
                  "the original beach_v17 frames");
  if (src.find("per_frame_rerender") != std::string::npos &&
      !has_not_fresh)
    return refuse(prefix + "FRAME_SOURCE_FRESH_CLAIM:frame_"
                           "source=" +
                  src +
                  ":this cut is a synthetic derived "
                  "pan-crop, never a fresh per-frame "
                  "re-render");
  if (src.find("synthetic") == std::string::npos ||
      src.find("derived") == std::string::npos ||
      (src.find("pan_crop") == std::string::npos &&
       src.find("pan-crop") == std::string::npos) ||
      !has_not_capture || !has_not_fresh)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  src +
                  ":must carry synthetic+derived+pan_crop+" +
                  kVbvRotate6BeachNotCaptureToken + "+" +
                  kVbvRotate6BeachNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 22, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "beach_v17" ||
      rotate.rotation_index != 22 ||
      rotate.vbv_bound_bps != kVbvRotate6BeachBoundBps ||
      !rotate.guarantees_window_cap ||
      rotate.legacy_failure_window_bps != 3'031'632 ||
      rotate.legacy_held || !rotate.legacy_retained)
    return refuse(prefix + "ROTATE_SHAPE:selected=" +
                  rotate.selected_category +
                  ":vbv_bound_bps=" +
                  std::to_string(rotate.vbv_bound_bps) +
                  ":guarantees_window_cap=" +
                  bool_name(rotate.guarantees_window_cap) +
                  ":expected=beach_v17/3000000/true");

  out.held = rotate.held;
  out.window_within_cap = rotate.window_within_cap;
  out.psnr_above_floor = rotate.psnr_above_floor;
  out.guarantees_window_cap = true;
  out.lines = rotate.lines;
  out.rotate = std::move(rotate);
  out.lines.push_back(
      "M9_ROTATE6_BEACH_ENCODE rotation_index=22"
      " rotation_round=6"
      " selected_category=beach_v17"
      " profile=default_2m frame_source=" +
      obs.frame_source +
      " synthetic=true derived=true pan_crop=true"
      " original_capture=false camera_capture=false"
      " original_beach_v17_frames=false"
      " fresh_per_frame_rerender=false"
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " bitrate_bps=2000000 maxrate_bps=2400000"
      " bufsize_bits=600000 vbv_bound_bps=3000000"
      " window_cap_bps=3000000 bound_equals_cap=true"
      " guarantees_window_cap=true"
      " guarantees_dual_checked=bound+dry_summary"
      " never_downgraded=true"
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
  h = hash_mix(h, 22u);  // rotation_index, sixth round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance50 forty-stage batch index chain
// export-full joined to an audit chain
// export-full read-back layer: manifest JSON
// exported to its own directory and read back,
// then read-back manifest x previous chain
// manifest x audit x index x entries crossed
// from the raw bytes (forty-two stages total).
inline constexpr const char*
    kAvOffsetSvgBatchAuditChainExportFullSchema =
        "wf_av_offset_svg_batch_audit_chain_export_full_v1";

struct AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport {
  std::string error;  // "" when chain + audit held
  AvOffsetSvgBatchMulti3ThirtyeightStageBatchIndexChainExportFullExport
      base;  // adv50 (forty stages)
  AvOffsetSvgBatchMulti3AuditCrossCheck cross;  // adv35
  std::string audit_json;  // empty on refusal
  std::string index_json;  // empty on refusal
  std::string chain_json;  // manifest, empty on refusal
  std::string prev_chain_json;  // adv50 manifest
  // Pinned forty-two-stage list on success
  // (advance50 forty, then
  // audit_chain_export_full_readback,
  // audit_chain_export_full_cross_check).
  // Empty on refusal.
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
  std::uint64_t chain_hash = 0;  // FNV-1a of manifest
  std::uint64_t prev_chain_hash = 0;  // adv50 chain_hash
  std::string tamper_error;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
av_offset_svg_batch_multi3_forty_stage_audit_chain_export_full_export_stages() {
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
      "batch_index_audit_cross_check",
      "audit_export_readback",
      "audit_export_chain_cross_check",
      "batch_index_export_readback",
      "batch_index_export_chain_cross_check",
      "audit_chain_export_readback",
      "audit_chain_export_cross_check",
      "batch_index_full_chain_export_readback",
      "batch_index_full_chain_export_cross_check",
      "audit_full_chain_export_readback",
      "audit_full_chain_export_cross_check",
      "batch_index_chain_full_export_readback",
      "batch_index_chain_full_export_cross_check",
      "audit_chain_full_export_readback",
      "audit_chain_full_export_cross_check",
      "batch_index_export_chain_full_readback",
      "batch_index_export_chain_full_cross_check",
      "audit_export_chain_full_readback",
      "audit_export_chain_full_cross_check",
      "batch_index_chain_export_full_readback",
      "batch_index_chain_export_full_cross_check",
      "audit_chain_export_full_readback",
      "audit_chain_export_full_cross_check"};
  return kStages;
}

// Deterministic audit chain export-full
// manifest rebuilt from a held advance50 result
// alone: schema, the forty-two stage names, documents, localized
// ids/positions, mismatched/unaffected and the
// verify/audit/index/batch/prev-chain hashes.
// Ids are the
// batch ids (plain ASCII, no JSON escaping
// needed; the cross-check byte-compares).
inline std::string
build_av_offset_svg_batch_multi3_audit_chain_export_full_manifest(
    const AvOffsetSvgBatchMulti3ThirtyeightStageBatchIndexChainExportFullExport&
        base) {
  std::string json = "{\n  \"schema\": \"";
  json += kAvOffsetSvgBatchAuditChainExportFullSchema;
  json += "\",\n  \"stage_count\": 42,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      av_offset_svg_batch_multi3_forty_stage_audit_chain_export_full_export_stages();
  for (std::size_t i = 0; i < stages.size(); ++i) {
    if (i > 0) json += ", ";
    json += "\"" + stages[i] + "\"";
  }
  json += "],\n  \"document_count\": " +
          std::to_string(base.document_count) +
          ",\n  \"localized_ids\": [";
  for (std::size_t i = 0; i < base.localized_ids.size();
       ++i) {
    if (i > 0) json += ", ";
    json += "\"" + base.localized_ids[i] + "\"";
  }
  json += "],\n  \"localized_index_positions\": [";
  for (std::size_t i = 0;
       i < base.localized_index_positions.size(); ++i) {
    if (i > 0) json += ", ";
    json +=
        std::to_string(base.localized_index_positions[i]);
  }
  json += "],\n  \"mismatched\": " +
          std::to_string(base.mismatched) +
          ",\n  \"unaffected\": " +
          std::to_string(base.unaffected) +
          ",\n  \"total_bytes\": " +
          std::to_string(base.total_bytes) +
          ",\n  \"verify_hash\": \"" +
          advance21_detail::hex64(base.verify_hash) +
          "\",\n  \"audit_hash\": \"" +
          advance21_detail::hex64(base.audit_hash) +
          "\",\n  \"index_hash\": \"" +
          advance21_detail::hex64(base.index_hash) +
          "\",\n  \"batch_hash\": \"" +
          advance21_detail::hex64(base.batch_hash) +
          "\",\n  \"prev_chain_hash\": \"" +
          advance21_detail::hex64(base.chain_hash) +
          "\"\n}\n";
  return json;
}

// Held advance50 result + handed-in manifest JSON
// (the read-back bytes), previous chain manifest,
// audit JSON, index JSON and entries -> byte
// equality against the rebuilt manifest / advance50
// chain manifest / audit export / batch index
// export, entry-by-entry agreement, then the
// advance35 raw-artifacts cross-check. Any forged
// manifest/prev-chain/audit/index/entry refuses by
// name with no lines/stages/JSON.
inline AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport
cross_check_av_offset_svg_batch_multi3_forty_stage_audit_chain_export_full_export(
    AvOffsetSvgBatchMulti3ThirtyeightStageBatchIndexChainExportFullExport base,
    const std::string& chain_json,
    const std::string& prev_chain_json,
    const std::string& audit_json,
    const std::string& index_json,
    const std::vector<AvOffsetSvgBatchEntry>& entries) {
  using namespace advance17_detail;
  using advance20_detail::fmt_fixed;
  AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.cross = AvOffsetSvgBatchMulti3AuditCrossCheck{};
    out.audit_json.clear();
    out.index_json.clear();
    out.chain_json.clear();
    out.prev_chain_json.clear();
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
    out.chain_hash = 0;
    out.prev_chain_hash = 0;
    out.tamper_error.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_FORTY_STAGE_AUDIT_CHAIN_EXPORT_FULL_"
      "EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "AUDIT_CHAIN_EXPORT_REFUSED:" +
                  out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages !=
          av_offset_svg_batch_multi3_thirtyeight_stage_batch_index_chain_export_full_export_stages() ||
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
                  ":expected=40 stages,documents>=4,"
                  "mismatched=3");
  if (chain_json.empty() || prev_chain_json.empty() ||
      audit_json.empty() ||
      index_json.empty() || entries.empty())
    return refuse(prefix + "ARTIFACT_EMPTY:chain_bytes=" +
                  std::to_string(chain_json.size()) +
                  ":audit_bytes=" +
                  std::to_string(audit_json.size()) +
                  ":index_bytes=" +
                  std::to_string(index_json.size()) +
                  ":prev_chain_bytes=" +
                  std::to_string(prev_chain_json.size()) +
                  ":entries=" + std::to_string(entries.size()));
  auto first_diff = [](const std::string& a,
                       const std::string& b) {
    std::size_t diff = 0;
    while (diff < a.size() && diff < b.size() &&
           a[diff] == b[diff])
      ++diff;
    return diff;
  };
  const std::string manifest =
      build_av_offset_svg_batch_multi3_audit_chain_export_full_manifest(
          out.base);
  if (chain_json != manifest)
    return refuse(prefix + "CHAIN_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(chain_json.size()) +
                  ":manifest_bytes=" +
                  std::to_string(manifest.size()) +
                  ":first_diff_offset=" +
                  std::to_string(
                      first_diff(chain_json, manifest)));
  if (prev_chain_json != out.base.chain_json)
    return refuse(prefix + "PREV_CHAIN_BYTES_DISAGREE:"
                           "handed_bytes=" +
                  std::to_string(prev_chain_json.size()) +
                  ":prev_chain_bytes=" +
                  std::to_string(out.base.chain_json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(first_diff(
                      prev_chain_json, out.base.chain_json)));
  if (audit_json != out.base.audit_json)
    return refuse(prefix + "AUDIT_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(audit_json.size()) +
                  ":audit_export_bytes=" +
                  std::to_string(out.base.audit_json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(first_diff(
                      audit_json, out.base.audit_json)));
  if (index_json != out.base.index_json)
    return refuse(prefix + "INDEX_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(index_json.size()) +
                  ":batch_index_bytes=" +
                  std::to_string(out.base.index_json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(first_diff(
                      index_json, out.base.index_json)));
  if (static_cast<std::int64_t>(entries.size()) !=
      out.base.document_count)
    return refuse(prefix + "ENTRIES_SHAPE:entries=" +
                  std::to_string(entries.size()) +
                  ":expected=" +
                  std::to_string(out.base.document_count));
  for (std::size_t i = 0; i < entries.size(); ++i) {
    const AvOffsetSvgBatchEntry& e = entries[i];
    const AvOffsetSvgBatchEntry& c =
        out.base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries[i];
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
  out.chain_json = chain_json;
  out.prev_chain_json = prev_chain_json;
  out.stages =
      av_offset_svg_batch_multi3_forty_stage_audit_chain_export_full_export_stages();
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
  out.chain_hash = advance20_detail::fnv1a(out.chain_json);
  out.prev_chain_hash = out.base.chain_hash;
  out.tamper_error = out.base.tamper_error;
  for (const std::string& line : out.base.lines)
    out.lines.push_back(line);
  for (const std::string& line : cross.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI3_FORTY_STAGE_AUDIT_CHAIN_EXPORT_FULL_"
        "EXPORT_STAGE stage=" +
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
      "M10_SVG_BATCH_MULTI3_FORTY_STAGE_AUDIT_CHAIN_EXPORT_FULL_"
      "EXPORT documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " base_stages=40"
      " stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check,"
      "batch_export,batch_index_json,"
      "batch_index_cross_check,audit_export,"
      "audit_index_entries_cross_check,batch_index_export,"
      "batch_index_audit_cross_check,audit_export_readback,"
      "audit_export_chain_cross_check,batch_index_export_"
      "readback,batch_index_export_chain_cross_check,"
      "audit_chain_export_readback,audit_chain_export_"
      "cross_check,batch_index_full_chain_export_"
      "readback,batch_index_full_chain_export_cross_"
      "check,audit_full_chain_export_readback,audit_"
      "full_chain_export_cross_check,batch_index_chain_"
      "full_export_readback,batch_index_chain_full_"
      "export_cross_check,audit_chain_full_export_"
      "readback,audit_chain_full_export_cross_check,"
      "batch_index_export_chain_full_readback,"
      "batch_index_export_chain_full_cross_check,"
      "audit_export_chain_full_readback,"
      "audit_export_chain_full_cross_check,"
      "batch_index_chain_export_full_readback,"
      "batch_index_chain_export_full_cross_check,"
      "audit_chain_export_full_readback,"
      "audit_chain_export_full_cross_check"
      " document_ids=" +
      document_ids +
      " chain_schema=" +
      std::string(kAvOffsetSvgBatchAuditChainExportFullSchema) +
      " chain_bytes=" + std::to_string(out.chain_json.size()) +
      " chain_export_readback=true"
      " chain_bytes_equal_manifest=true"
      " prev_chain_bytes=" +
      std::to_string(out.prev_chain_json.size()) +
      " prev_chain_bytes_equal_advance50=true"
      " audit_schema=" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      " audit_bytes=" + std::to_string(out.audit_json.size()) +
      " audit_export_readback=true"
      " audit_bytes_equal_export=true"
      " index_schema=" +
      std::string(kAvOffsetSvgBatchIndexSchema) +
      " index_bytes=" + std::to_string(out.index_json.size()) +
      " index_bytes_equal_batch=true index_export_readback=true"
      " index_bytes_equal_export=true"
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
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " prev_chain_hash=" +
      advance21_detail::hex64(out.prev_chain_hash) +
      " artifacts_trusted_structs=false"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.base.hash);
  h = hash_mix(h, cross.hash);
  h = hash_mix(h, out.audit_hash);
  h = hash_mix(h, out.index_hash);
  h = hash_mix(h, out.chain_hash);
  h = hash_mix(h, out.prev_chain_hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full chain in one call: advance50 forty
// stages (chain/batch/audit/index/audit-export/
// index-export/chain-export/full-chain-export/
// audit-full-chain/batch-index-chain-full/
// audit-chain-full/batch-index-export-chain-full/
// audit-export-chain-full/
// batch-index-chain-export-full dirs), then the
// audit chain export-full manifest into
// audit_chain_export_full_export_dir/
// audit_chain_export_full.json
// (never clobbering an existing file), read back
// and crossed against the previous chain
// manifest, audit/index exports and entries.
// Any refusal leaves no lines/stages/JSON; the
// manifest file written by this call is removed
// if the cross-check refuses.
inline AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport
run_av_offset_svg_batch_multi3_forty_stage_audit_chain_export_full_export(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& chain_dir,
    const std::filesystem::path& batch_dir,
    const std::filesystem::path& audit_dir,
    const std::filesystem::path& index_dir,
    const std::filesystem::path& audit_export_dir,
    const std::filesystem::path& index_export_dir,
    const std::filesystem::path& chain_export_dir,
    const std::filesystem::path& full_chain_export_dir,
    const std::filesystem::path& audit_full_chain_export_dir,
    const std::filesystem::path& batch_index_chain_full_export_dir,
    const std::filesystem::path& audit_chain_full_export_dir,
    const std::filesystem::path&
        batch_index_export_chain_full_export_dir,
    const std::filesystem::path&
        audit_export_chain_full_export_dir,
    const std::filesystem::path&
        batch_index_chain_export_full_export_dir,
    const std::filesystem::path&
        audit_chain_export_full_export_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_FORTY_STAGE_AUDIT_CHAIN_EXPORT_FULL_"
      "EXPORT_";
  AvOffsetSvgBatchMulti3ThirtyeightStageBatchIndexChainExportFullExport base =
      run_av_offset_svg_batch_multi3_thirtyeight_stage_batch_index_chain_export_full_export(
          items, chain_dir, batch_dir, audit_dir, index_dir,
          audit_export_dir, index_export_dir,
          chain_export_dir, full_chain_export_dir,
          audit_full_chain_export_dir,
          batch_index_chain_full_export_dir,
          audit_chain_full_export_dir,
          batch_index_export_chain_full_export_dir,
          audit_export_chain_full_export_dir,
          batch_index_chain_export_full_export_dir, cfg);
  if (!base.ok()) {
    AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport out;
    out.error = prefix + "AUDIT_CHAIN_EXPORT_REFUSED:" +
                base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path chain_path =
      audit_chain_export_full_export_dir /
      "audit_chain_export_full.json";
  std::error_code ec;
  if (std::filesystem::exists(chain_path, ec)) {
    AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport out;
    out.error = prefix + "CHAIN_EXPORT_TARGET_EXISTS:path=" +
                chain_path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(
      audit_chain_export_full_export_dir, ec);
  {
    std::ofstream out_file(chain_path,
                           std::ios::binary | std::ios::trunc);
    if (out_file)
      out_file <<
          build_av_offset_svg_batch_multi3_audit_chain_export_full_manifest(
              base);
    if (!out_file) {
      std::filesystem::remove(chain_path, ec);
      AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport
          out;
      out.error = prefix + "CHAIN_EXPORT_WRITE_FAILED:path=" +
                  chain_path.string();
      out.base = std::move(base);
      return out;
    }
  }
  std::string chain_on_disk;
  {
    std::ifstream in(chain_path, std::ios::binary);
    if (in)
      chain_on_disk.assign(
          std::istreambuf_iterator<char>(in),
          std::istreambuf_iterator<char>());
    if (!in || chain_on_disk.empty()) {
      std::filesystem::remove(chain_path, ec);
      AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport
          out;
      out.error = prefix + "CHAIN_EXPORT_READ_FAILED:path=" +
                  chain_path.string();
      out.base = std::move(base);
      return out;
    }
  }
  const std::string prev_chain_json = base.chain_json;
  const std::string audit_json = base.audit_json;
  const std::string index_json = base.index_json;
  const std::vector<AvOffsetSvgBatchEntry> entries =
      base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries;
  AvOffsetSvgBatchMulti3FortyStageAuditChainExportFullExport out =
      cross_check_av_offset_svg_batch_multi3_forty_stage_audit_chain_export_full_export(
          std::move(base), chain_on_disk, prev_chain_json,
          audit_json,
          index_json, entries);
  if (!out.ok()) std::filesystem::remove(chain_path, ec);
  return out;
}

}  // namespace wf::milestone
