// Shuttleforge M8-M11 advance, thirty-seventh cut
// (2026-12-26, based on advance36). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, third round,
//      synthetic_static class --
//      run_vbv_rotate3_synthetic_encode() is the
//      advance29 rotation at index 8
//      (synthetic_static again, opening the third
//      round of the four classes synthetic_static /
//      camera_motion / beach_v17 /
//      camera_fresh_rerender, after advance36's
//      index 7 closed the second round) with
//      default_2m pinned (bitrate 2000000, maxrate
//      2400000, bufsize 600000): the VBV bound
//      3000000 equals the 3000000 window cap, so
//      guarantees_window_cap=true, written out
//      explicitly and dual-checked against both the
//      bound and the dry category summary
//      (advance29); a guarantees=false downgrade
//      claim or any other profile (tight_2p5m
//      included) refuses by name, never downgraded.
//      Frame source is synthetic + derived, disclosed
//      verbatim: derived from one synthetic CPU
//      still, never an original/camera capture and
//      never a fresh per-frame re-render; capture /
//      fresh claims and an undisclosed source refuse
//      by name. real_encode is explicit as in
//      advance29-36 (true requires ffmpeg+libx264,
//      false requires observation_replay, either
//      impersonation refuses by name; the demo
//      derives its frames from one synthetic still
//      and runs the real ffmpeg encode, the unit
//      test replays an observation and says so,
//      real_encode=false). held = measured worst
//      sliding-1s window <= cap && PSNR >= floor; a
//      measured miss is a held=false verdict, not a
//      refusal. Legacy red 3031632 stays retained
//      held=false on every result, refusals
//      included. Hardware encode / real GPU
//      NOT_VERIFIED.
//
//  M10+: multi3 cross full-chain (advance36, eleven
//      stages) joined to the multi3 audit JSON
//      export -- run_av_offset_svg_batch_multi3_
//      fullchain_audit_json() runs the advance36
//      chain, then re-exports the audit_multi(3)
//      JSON from its three-tamper chain (advance34
//      renderer, schema
//      wf.m10.svg_batch_tamper_audit_multi3.v1) and
//      cross-checks the handed/exported JSON bytes
//      against the full-chain result field by field
//      with no struct trusted for the JSON side:
//      schema, fixed key order, the three localized
//      entries (id/file/path/index_position/
//      tamper_offset, in index order), document /
//      localized / mismatched / unaffected counts,
//      tamper_error, verify_hash and the
//      NOT_VERIFIED tail, finishing with byte
//      equality against the re-export and agreement
//      with the audit JSON already inside the chain
//      (audit_hash == cross audit_hash). Thirteen
//      stages total (the eleven, then
//      audit_json_export, audit_json_cross_check).
//      The cross-check overload takes a held
//      advance36 result plus handed-in JSON text,
//      so a forged schema/key order/localized entry/
//      count/tamper_error/verify_hash refuses by
//      name with no lines, no stages and no JSON
//      (no half chain); the directory is only read
//      by the advance36 chain and left restored.
//      Pure file/data; real vsync / GPU / audio
//      NOT_VERIFIED.
//
//  AICL+: advance36 cross x event merged text
//      joined to the keyboard navigation sequence
//      -- build_aicl_merged_text_nav_sequence()
//      builds the advance36 merged text and the
//      advance30 marker keyboard-nav sequence from
//      the same step inputs, then cross-checks them
//      step by step: label/key agree across input,
//      cross row and nav step; focus before/after
//      agree with the input and with the key
//      semantics re-derived here (ArrowDown/ArrowUp
//      move exactly one row, NextError lands on the
//      first error row after the focus, Enter/poll
//      keep focus, boundary refusals AT_END /
//      AT_START / NO_NEXT_ERROR / healthy-Enter are
//      named, truthful about the boundary and leave
//      the snapshot unchanged); the merged text's
//      [STEP] headers, provenance lines and verbatim
//      event lines correspond one-to-one with the
//      nav steps and the expected events; nav
//      counts (key/refusal/focus-move/enter) are
//      recomputed and must agree. Any inconsistency
//      refuses by name with no text. The output text
//      is the merged text verbatim plus nav tail
//      lines and an a3_online_authorized=false
//      footer last. AiPolicy is never widened, A3
//      online channel still unauthorized
//      (a3_online_authorized=false, asserted offline
//      in the demo: online_allowed=false,
//      authorize=AiOnlineDenied), not done, no GUI.
//
//  M11+: advance36 merged report text joined to a
//      deterministic five-segment hash-chain tail
//      line -- render_import_batch_merged_report_
//      hash_chain_tail() takes the advance36 merged
//      report plus the five advance31 segments,
//      re-verifies every segment (name/order/prev/
//      payload/recomputed hash/final chain_hash via
//      the advance31 verifier), crosses each segment
//      against the advance35 verify rows inside the
//      merged report, checks the merged text shape
//      and its formal_assets_present=0 footer, then
//      appends one fixed-width tail line carrying
//      segments=5, the chain_hash and
//      formal_assets_present=0 as the last line.
//      Tampering any segment refuses by name with no
//      text; the verify overload additionally
//      cross-checks a handed-in text byte for byte
//      (a forged tail line refuses by name, no
//      text). The reports overload builds merged
//      report + segments from the same workers={1,4}
//      reports (the demo produces them with the real
//      std::thread pool, twice, and asserts the
//      tailed text and hash are identical across
//      rounds, formal=0, toy fixture not formal
//      written out). Pure text over caller reports;
//      real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance36.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, third round,
// synthetic_static class, default_2m pinned,
// guarantees=true (bound 3000000 == cap 3000000).
inline constexpr std::int64_t
    kVbvRotate3SyntheticBitrateBps = 2'000'000;
inline constexpr std::int64_t
    kVbvRotate3SyntheticMaxrateBps = 2'400'000;
inline constexpr std::int64_t
    kVbvRotate3SyntheticBufsizeBits = 600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotate3SyntheticBoundBps =
    kVbvRotate3SyntheticMaxrateBps +
    kVbvRotate3SyntheticBufsizeBits;
inline constexpr const char* kVbvRotate3SyntheticProfile =
    "default_2m";
inline constexpr const char*
    kVbvRotate3SyntheticNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate3SyntheticNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate3SyntheticEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 8
  std::string profile_name = kVbvRotate3SyntheticProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always true on a judged result: bound == cap.
  // False only on refusal (no verdict at all).
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate3SyntheticBoundBps;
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
// observation at rotation index 8 (third round)
// and default_2m. Profile/guarantees-downgrade/
// disclosure/replay shape refuses by name here;
// everything else (dry batch, category, encoder
// honesty, guarantees dual check against bound AND
// dry summary, held verdict) is the advance29
// layer at rotation index 8, wrapped by name.
inline VbvRotate3SyntheticEncode
run_vbv_rotate3_synthetic_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate3SyntheticEncode out;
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
  const std::string prefix = "M9_ROTATE3_SYNTHETIC_ENCODE_";
  if (vbv_rotate_category(8) != "synthetic_static")
    return refuse(prefix + "ROTATION_DRIFT:index=8:selected=" +
                  vbv_rotate_category(8) +
                  ":expected=synthetic_static");
  if (obs.category != "synthetic_static")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=8:selected="
                           "synthetic_static:observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate3SyntheticBitrateBps ||
      obs.maxrate_bps != kVbvRotate3SyntheticMaxrateBps ||
      obs.bufsize_bits != kVbvRotate3SyntheticBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate3SyntheticProfile) +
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
                           "category=synthetic_static"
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
  // Frame disclosure: synthetic + derived +
  // not_original_capture, never a capture claim,
  // never a fresh-rerender claim. Impersonation
  // (capture/fresh claim) is named before a merely
  // missing token. The negated tokens themselves
  // (not_original_capture, not_camera_capture,
  // not_fresh_per_frame_rerender) are disclosures,
  // not claims.
  const std::string& src = obs.frame_source;
  const bool has_not_capture =
      src.find(kVbvRotate3SyntheticNotCaptureToken) !=
      std::string::npos;
  const bool capture_claim =
      (src.find("original_capture") != std::string::npos &&
       !has_not_capture) ||
      (src.find("camera_capture") != std::string::npos &&
       src.find("not_camera_capture") ==
           std::string::npos) ||
      src.find("real_capture") != std::string::npos ||
      src.find("original_frames") != std::string::npos;
  if (capture_claim)
    return refuse(prefix + "FRAME_SOURCE_CAPTURE_CLAIM:"
                           "frame_source=" +
                  src +
                  ":derived synthetic frames never pose "
                  "as an original capture");
  if (src.find("per_frame_rerender") != std::string::npos &&
      src.find(kVbvRotate3SyntheticNotFreshToken) ==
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
                  kVbvRotate3SyntheticNotCaptureToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 8, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "synthetic_static" ||
      rotate.rotation_index != 8 ||
      rotate.vbv_bound_bps != kVbvRotate3SyntheticBoundBps ||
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
      "M9_ROTATE3_SYNTHETIC_ENCODE rotation_index=8"
      " rotation_round=3"
      " selected_category=synthetic_static"
      " profile=default_2m frame_source=" +
      obs.frame_source +
      " synthetic=true derived=true"
      " original_capture=false camera_capture=false"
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
  h = hash_mix(h, 8u);  // rotation_index, third round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance36 multi3 cross full-chain (eleven
// stages) joined to the multi3 audit JSON export
// and a byte-level cross-check of the JSON against
// the full-chain result (thirteen stages total).
struct AvOffsetSvgBatchMulti3FullChainAuditJson {
  std::string error;  // "" when chain + audit held
  AvOffsetSvgBatchMulti3CrossFullChain chain;  // adv36
  AvOffsetSvgBatchThreeTamperAuditJson audit;  // adv34
  // Exported audit JSON bytes, cross-checked.
  // Empty on refusal, never partial.
  std::string json;
  // Pinned thirteen-stage reporting list on
  // success (the advance36 eleven, then
  // audit_json_export, audit_json_cross_check).
  // Empty on refusal.
  std::vector<std::string> stages;
  std::int64_t document_count = 0;
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;  // == clean hash
  std::uint64_t audit_hash = 0;   // FNV-1a over json
  std::string tamper_error;       // as in the JSON
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Pinned stage list for this layer (thirteen): the
// advance36 eleven stages, then the audit JSON
// export and its cross-check against the chain.
inline const std::vector<std::string>&
av_offset_svg_batch_multi3_fullchain_audit_json_stages() {
  static const std::vector<std::string> kStages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check_artifacts",
      "reverify",      "audit_json_export",
      "audit_json_cross_check"};
  return kStages;
}

// Held advance36 chain + handed-in audit JSON text
// -> re-export -> field-by-field cross-check ->
// byte equality. Any forged JSON field refuses by
// name with no lines, no stages and no JSON (no
// half chain); disk is never touched here.
inline AvOffsetSvgBatchMulti3FullChainAuditJson
cross_check_av_offset_svg_batch_multi3_fullchain_audit_json(
    AvOffsetSvgBatchMulti3CrossFullChain chain,
    const std::string& audit_json) {
  using namespace advance17_detail;
  AvOffsetSvgBatchMulti3FullChainAuditJson out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.audit = AvOffsetSvgBatchThreeTamperAuditJson{};
    out.json.clear();
    out.stages.clear();
    out.document_count = 0;
    out.localized_ids.clear();
    out.localized_index_positions.clear();
    out.tamper_offsets.clear();
    out.mismatched = 0;
    out.unaffected = 0;
    out.total_bytes = 0;
    out.verify_hash = 0;
    out.audit_hash = 0;
    out.tamper_error.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON_";
  if (!chain.ok()) {
    out.chain = std::move(chain);
    return refuse(prefix + "FULLCHAIN_REFUSED:" +
                  out.chain.error);
  }
  out.chain = std::move(chain);
  if (out.chain.stages !=
          av_offset_svg_batch_multi3_cross_fullchain_stages() ||
      out.chain.mismatched != 3 ||
      out.chain.localized_ids.size() != 3 ||
      out.chain.localized_index_positions.size() != 3 ||
      out.chain.tamper_offsets.size() != 3 ||
      out.chain.document_count < 4 ||
      out.chain.unaffected != out.chain.document_count - 3)
    return refuse(prefix + "FULLCHAIN_SHAPE:stages=" +
                  std::to_string(out.chain.stages.size()) +
                  ":documents=" +
                  std::to_string(out.chain.document_count) +
                  ":mismatched=" +
                  std::to_string(out.chain.mismatched) +
                  ":expected=11 stages,documents>=4,"
                  "mismatched=3");
  // Re-export from the chain's own three-tamper
  // chain; the renderer re-validates it strictly.
  AvOffsetSvgBatchThreeTamperAuditJson audit =
      render_av_offset_svg_batch_three_tamper_audit_json(
          out.chain.full.chain);
  if (!audit.ok())
    return refuse(prefix + "AUDIT_EXPORT_REFUSED:" +
                  audit.error);
  if (audit.json != out.chain.full.audit.json ||
      audit.hash != out.chain.cross.audit_hash ||
      audit.document_count != out.chain.document_count ||
      audit.mismatched != out.chain.mismatched ||
      audit.unaffected != out.chain.unaffected ||
      audit.localized.size() != 3)
    return refuse(prefix + "EXPORT_DISAGREE:export_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":chain_audit_bytes=" +
                  std::to_string(
                      out.chain.full.audit.json.size()) +
                  ":export_hash=" +
                  advance21_detail::hex64(audit.hash) +
                  ":cross_audit_hash=" +
                  advance21_detail::hex64(
                      out.chain.cross.audit_hash));
  for (std::size_t k = 0; k < 3; ++k) {
    const AvOffsetSvgBatchLocalizedEntry& e =
        audit.localized[k];
    if (e.id != out.chain.localized_ids[k] ||
        e.index_position !=
            out.chain.localized_index_positions[k] ||
        e.tamper_offset != out.chain.tamper_offsets[k])
      return refuse(prefix + "EXPORT_LOCALIZED_DISAGREE:slot=" +
                    std::to_string(k) + ":id=" + e.id +
                    ":index_position=" +
                    std::to_string(e.index_position) +
                    ":tamper_offset=" +
                    std::to_string(e.tamper_offset) +
                    ":expected=" +
                    out.chain.localized_ids[k] + "/" +
                    std::to_string(
                        out.chain
                            .localized_index_positions[k]) +
                    "/" +
                    std::to_string(out.chain.tamper_offsets[k]));
  }

  // Cross-check the handed JSON bytes. No struct is
  // trusted for this side: schema, key order,
  // localized entries, counts, tamper_error and
  // verify_hash are read out of the text itself.
  if (audit_json.empty())
    return refuse(prefix + "AUDIT_JSON_EMPTY:handed audit "
                           "JSON text is empty");
  const std::string schema_prefix =
      "{\"schema\":\"" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      "\",";
  if (audit_json.rfind(schema_prefix, 0) != 0)
    return refuse(prefix + "SCHEMA_MISMATCH:expected=" +
                  std::string(
                      kAvOffsetSvgBatchThreeTamperAuditSchema) +
                  ":handed_prefix=\"" +
                  audit_json.substr(
                      0, std::min<std::size_t>(
                             audit_json.size(), 64)) +
                  "\"");
  {
    const char* keys[] = {"\"schema\":",
                          "\"document_count\":",
                          "\"localized_count\":",
                          "\"localized\":",
                          "\"mismatched\":",
                          "\"unaffected\":",
                          "\"tamper_error\":",
                          "\"stages\":",
                          "\"audit\":",
                          "\"verify_hash\":",
                          "\"peak_bucket_index_rederived\":",
                          "\"real_gpu\":"};
    std::size_t at = 0;
    for (const char* key : keys) {
      const std::size_t found = audit_json.find(key, at);
      if (found == std::string::npos)
        return refuse(prefix + "KEY_ORDER_DRIFT:key=" + key +
                      ":fixed key order required");
      at = found + std::string(key).size();
    }
  }
  {
    // The three localized entries, exact bytes, in
    // index order after the localized key.
    std::size_t at = audit_json.find("\"localized\":[");
    if (at == std::string::npos)
      return refuse(prefix + "LOCALIZED_ARRAY_MISSING");
    for (std::size_t k = 0; k < 3; ++k) {
      const AvOffsetSvgBatchLocalizedEntry& e =
          audit.localized[k];
      const std::string entry =
          "{\"id\":\"" + advance22_detail::json_escape(e.id) +
          "\",\"file\":\"" +
          advance22_detail::json_escape(e.file) +
          "\",\"path\":\"" +
          advance22_detail::json_escape(e.path) +
          "\",\"index_position\":" +
          std::to_string(e.index_position) +
          ",\"tamper_offset\":" +
          std::to_string(e.tamper_offset) + "}";
      const std::size_t found = audit_json.find(entry, at);
      if (found == std::string::npos)
        return refuse(prefix + "LOCALIZED_ENTRY_MISMATCH:slot=" +
                      std::to_string(k) + ":id=" + e.id +
                      ":index_position=" +
                      std::to_string(e.index_position) +
                      ":tamper_offset=" +
                      std::to_string(e.tamper_offset) +
                      ":entry bytes not found in handed "
                      "JSON in index order");
      at = found + entry.size();
    }
  }
  auto want_count = [&audit_json](const char* key,
                                  std::int64_t value) {
    return audit_json.find(std::string("\"") + key +
                           "\":" + std::to_string(value) +
                           ",") != std::string::npos;
  };
  if (!want_count("document_count", out.chain.document_count) ||
      !want_count("localized_count", 3) ||
      !want_count("mismatched", out.chain.mismatched) ||
      !want_count("unaffected", out.chain.unaffected))
    return refuse(prefix + "COUNTS_MISMATCH:documents=" +
                  std::to_string(out.chain.document_count) +
                  ":localized_count=3:mismatched=" +
                  std::to_string(out.chain.mismatched) +
                  ":unaffected=" +
                  std::to_string(out.chain.unaffected) +
                  ":handed JSON counts disagree");
  const std::string& tamper_error =
      out.chain.full.chain.tamper_error;
  if (audit_json.find("\"tamper_error\":\"" +
                      advance22_detail::json_escape(
                          tamper_error) +
                      "\"") == std::string::npos)
    return refuse(prefix + "TAMPER_ERROR_MISMATCH:expected=\"" +
                  tamper_error +
                  "\":handed JSON tamper_error disagrees");
  if (audit_json.find("\"verify_hash\":\"" +
                      advance21_detail::hex64(
                          out.chain.verify_hash) +
                      "\"") == std::string::npos)
    return refuse(prefix + "VERIFY_HASH_MISMATCH:expected=" +
                  advance21_detail::hex64(
                      out.chain.verify_hash) +
                  ":handed JSON verify_hash disagrees");
  const std::string tail =
      ",\"peak_bucket_index_rederived\":false"
      ",\"real_gpu\":\"NOT_VERIFIED\"}\n";
  if (audit_json.size() < tail.size() ||
      audit_json.compare(audit_json.size() - tail.size(),
                         tail.size(), tail) != 0)
    return refuse(prefix + "TAIL_MISMATCH:expected tail "
                           "peak_bucket_index_rederived="
                           "false,real_gpu=NOT_VERIFIED");
  if (audit_json != audit.json) {
    std::size_t diff = 0;
    while (diff < audit_json.size() &&
           diff < audit.json.size() &&
           audit_json[diff] == audit.json[diff])
      ++diff;
    return refuse(prefix + "JSON_BYTES_DISAGREE:handed_bytes=" +
                  std::to_string(audit_json.size()) +
                  ":export_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(diff));
  }

  out.audit = audit;
  out.json = audit_json;
  out.stages =
      av_offset_svg_batch_multi3_fullchain_audit_json_stages();
  out.document_count = out.chain.document_count;
  out.localized_ids = out.chain.localized_ids;
  out.localized_index_positions =
      out.chain.localized_index_positions;
  out.tamper_offsets = out.chain.tamper_offsets;
  out.mismatched = out.chain.mismatched;
  out.unaffected = out.chain.unaffected;
  out.total_bytes = out.chain.total_bytes;
  out.verify_hash = out.chain.verify_hash;
  out.audit_hash = audit.hash;
  out.tamper_error = tamper_error;
  for (const std::string& line : out.chain.lines)
    out.lines.push_back(line);
  for (const std::string& line : audit.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON_STAGE "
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
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check"
      " schema=" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      " key_order=fixed localized_count=3 localized_ids=" +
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
      " counts_match=true tamper_error_match=true"
      " tamper_error=\"" +
      tamper_error +
      "\" json_bytes=" + std::to_string(out.json.size()) +
      " json_bytes_equal_export=true"
      " total_bytes=" + std::to_string(out.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.verify_hash) +
      " audit_hash=" + advance21_detail::hex64(out.audit_hash) +
      " artifacts_trusted_structs=false"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.chain.hash);
  h = hash_mix(h, out.audit_hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full chain in one call: advance36 chain (export
// -> ... -> cross_check_artifacts -> reverify),
// then the audit JSON export from that chain and
// its cross-check. Any stage outside its expected
// named outcome refuses by name with no lines, no
// stages and no JSON; the directory is left
// restored whenever the chain touched it.
inline AvOffsetSvgBatchMulti3FullChainAuditJson
run_av_offset_svg_batch_multi3_fullchain_audit_json(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  AvOffsetSvgBatchMulti3CrossFullChain chain =
      run_av_offset_svg_batch_multi3_cross_fullchain(
          items, output_dir, cfg);
  if (!chain.ok()) {
    AvOffsetSvgBatchMulti3FullChainAuditJson out;
    out.error = "M10_SVG_BATCH_MULTI3_FULLCHAIN_AUDIT_JSON_"
                "FULLCHAIN_REFUSED:" +
                chain.error;
    out.chain = std::move(chain);
    return out;
  }
  const std::string audit_json = chain.full.audit.json;
  return cross_check_av_offset_svg_batch_multi3_fullchain_audit_json(
      std::move(chain), audit_json);
}

// ============================ AICL+ =========================
// Advance36 cross x event merged text joined to
// the advance30 keyboard navigation sequence:
// per-step label/key/focus/refusal agreement, key
// semantics re-derived, event <-> text line <->
// nav step one-to-one, nav tail lines appended.
struct AiclMergedTextNavSequenceConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclMergedTextNavSequence {
  std::string error;  // "" when text and nav agree
  AiclCrossEventTextMerge merged;       // advance36
  AiclMarkerKeyboardNavSequence nav;    // advance30
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t key_steps = 0;      // applied keys
  std::int64_t refusal_steps = 0;  // boundary refusals
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t at_end_refusals = 0;
  std::int64_t at_start_refusals = 0;
  std::int64_t no_next_error_refusals = 0;
  std::int64_t enter_refusals = 0;
  std::uint64_t sequence_hash = 0;  // from merged
  // Merged text verbatim + nav tail lines + a3
  // footer last, every line exactly cfg.width.
  // Empty on refusal (no half join).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t merged_line_count = 0;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance36 merged text
// against one held advance30 nav sequence over
// the same step inputs. Any label/key/focus/
// refusal/event/text disagreement refuses by name
// with no text and no lines.
inline AiclMergedTextNavSequence
cross_check_aicl_merged_text_nav_sequence(
    const AiclCrossEventTextMerge& merged,
    const AiclMarkerKeyboardNavSequence& nav,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclMergedTextNavSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  AiclMergedTextNavSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = AiclCrossEventTextMerge{};
    out.nav = AiclMarkerKeyboardNavSequence{};
    out.step_count = 0;
    out.event_count = 0;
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
    out.merged_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_MERGED_TEXT_NAV_SEQUENCE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:merged text nav "
                  "sequence never widens AiPolicy (A3 "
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
  if (!merged.ok())
    return refuse(prefix + "MERGED_REFUSED:" + merged.error);
  if (!nav.ok())
    return refuse(prefix + "NAV_REFUSED:" + nav.error);
  if (merged.ai_policy_widened ||
      merged.a3_online_authorized || nav.ai_policy_widened ||
      nav.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  if (steps < 2 || merged.step_count != steps ||
      nav.step_count != steps ||
      static_cast<std::int64_t>(merged.cross.steps.size()) !=
          steps ||
      static_cast<std::int64_t>(nav.steps.size()) != steps)
    return refuse(prefix + "STEP_COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":merged=" +
                  std::to_string(merged.step_count) +
                  ":cross_rows=" +
                  std::to_string(merged.cross.steps.size()) +
                  ":nav=" + std::to_string(nav.step_count) +
                  ":nav_steps=" +
                  std::to_string(nav.steps.size()));

  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> merged_lines =
      advance26_detail::split_fixed_lines(merged.text);
  if (static_cast<std::int64_t>(merged_lines.size()) !=
          merged.line_count ||
      merged_lines.empty())
    return refuse(prefix + "MERGED_LINE_COUNT:lines=" +
                  std::to_string(merged_lines.size()) + "/" +
                  std::to_string(merged.line_count));
  for (const std::string& line : merged_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "MERGED_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  if (trim_right(merged_lines.back()).find(
          "a3_online_authorized=false") ==
      std::string::npos)
    return refuse(prefix + "MERGED_FOOTER_DRIFT:last line "
                           "must carry "
                           "a3_online_authorized=false");

  // Per-step cross: input vs cross row vs nav step,
  // focus semantics re-derived from the panel rows.
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t at_end = 0;
  std::int64_t at_start = 0;
  std::int64_t no_next_error = 0;
  std::int64_t enter_refused = 0;
  std::int64_t text_events_total = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclMarkerKeyboardNavStepInput& in =
        inputs[i].merged.nav;
    const AiclTextSequenceDiffStepRow& row =
        merged.cross.steps[i];
    const AiclMarkerKeyboardNavStep& step = nav.steps[i];
    const std::string at = ":step=" + in.label +
                           ":index=" + std::to_string(i);
    if (row.step_index != static_cast<std::int64_t>(i) ||
        row.label != in.label || row.key != in.key ||
        step.label != in.label || step.key != in.key)
      return refuse(prefix + "STEP_IDENTITY_DISAGREE" + at +
                    ":key=" + in.key +
                    ":cross=" + row.label + "/" + row.key +
                    ":nav=" + step.label + "/" + step.key);
    if (step.focused_before != in.focused_before ||
        step.focused_after != in.focused_after ||
        step.expanded_ids != in.expected_expanded_ids)
      return refuse(prefix + "NAV_SNAPSHOT_DISAGREE" + at +
                    ":focused=" + step.focused_before +
                    "->" + step.focused_after +
                    ":expected=" + in.focused_before + "->" +
                    in.focused_after);
    const bool want_refused = !in.refusal_error.empty();
    if (step.refused != want_refused ||
        step.refusal_error != in.refusal_error)
      return refuse(prefix + "NAV_REFUSAL_DISAGREE" + at +
                    ":refused=" + bool_name(step.refused) +
                    ":refusal_error=\"" + step.refusal_error +
                    "\":expected=\"" + in.refusal_error +
                    "\"");
    if (row.text_events !=
        static_cast<std::int64_t>(
            inputs[i].expected_events.size()))
      return refuse(prefix + "STEP_EVENT_COUNT_DISAGREE" + at +
                    ":cross_text_events=" +
                    std::to_string(row.text_events) +
                    ":expected_events=" +
                    std::to_string(
                        inputs[i].expected_events.size()));
    text_events_total += row.text_events;

    auto index_of = [&in](const std::string& id) {
      for (std::size_t r = 0; r < in.rows.size(); ++r)
        if (in.rows[r].id == id)
          return static_cast<std::int64_t>(r);
      return std::int64_t{-1};
    };
    auto is_error_row = [](const AiclPanelRow& r) {
      return r.status_class == AiclPanelStatusClass::Error ||
             !r.error.empty();
    };
    const std::int64_t before = index_of(in.focused_before);
    const std::int64_t after = index_of(in.focused_after);
    const std::int64_t row_count =
        static_cast<std::int64_t>(in.rows.size());
    if (after < 0 || (i > 0 && before < 0) || row_count == 0)
      return refuse(prefix + "FOCUS_ROW_UNKNOWN" + at +
                    ":focused_before=" + in.focused_before +
                    ":focused_after=" + in.focused_after);
    if (i > 0 &&
        in.focused_before != nav.steps[i - 1].focused_after)
      return refuse(prefix + "FOCUS_CHAIN_DISAGREE" + at +
                    ":focused_before=" + in.focused_before +
                    ":previous_focused_after=" +
                    nav.steps[i - 1].focused_after);
    const std::string& key = in.key;
    if (key != "initial" && key != "poll" &&
        key != "ArrowUp" && key != "ArrowDown" &&
        key != "NextError" && key != "Enter")
      return refuse(prefix + "KEY_UNKNOWN" + at +
                    ":key=" + key +
                    ":known=initial,poll,ArrowUp,ArrowDown,"
                    "NextError,Enter");
    if (step.refused) {
      ++refusal_steps;
      if (in.focused_after != in.focused_before)
        return refuse(prefix + "REFUSAL_MOVED_FOCUS" + at +
                      ":key=" + key + ":focused=" +
                      in.focused_before + "->" +
                      in.focused_after +
                      ":a named refusal keeps the snapshot");
      const std::string& err = step.refusal_error;
      if (key == "ArrowDown" &&
          err.find("AT_END") != std::string::npos) {
        ++at_end;
        if (before != row_count - 1)
          return refuse(prefix + "AT_END_UNTRUTHFUL" + at +
                        ":focused_index=" +
                        std::to_string(before) +
                        ":rows=" + std::to_string(row_count));
      } else if (key == "ArrowUp" &&
                 err.find("AT_START") != std::string::npos) {
        ++at_start;
        if (before != 0)
          return refuse(prefix + "AT_START_UNTRUTHFUL" + at +
                        ":focused_index=" +
                        std::to_string(before));
      } else if (key == "NextError" &&
                 err.find("NO_NEXT_ERROR") !=
                     std::string::npos) {
        ++no_next_error;
        for (std::int64_t r = before + 1; r < row_count; ++r)
          if (is_error_row(
                  in.rows[static_cast<std::size_t>(r)]))
            return refuse(prefix + "NO_NEXT_ERROR_UNTRUTHFUL" +
                          at + ":error_row_after=" +
                          in.rows[static_cast<std::size_t>(r)]
                              .id);
      } else if (key == "Enter" &&
                 err.find("ENTER_TOGGLE") !=
                     std::string::npos) {
        ++enter_refused;
        if (is_error_row(
                in.rows[static_cast<std::size_t>(before)]))
          return refuse(prefix + "ENTER_REFUSAL_UNTRUTHFUL" +
                        at + ":focused row carries an error:"
                        "Enter must expand it");
      } else {
        return refuse(prefix + "REFUSAL_CLASS_MISMATCH" + at +
                      ":key=" + key + ":refusal_error=\"" +
                      err +
                      "\":expected AT_END/AT_START/"
                      "NO_NEXT_ERROR/ENTER_TOGGLE for "
                      "the key");
      }
      continue;
    }
    if (key == "ArrowDown" || key == "ArrowUp" ||
        key == "NextError" || key == "Enter")
      ++key_steps;
    if (key == "Enter") ++enter_toggles;
    if (!in.focused_before.empty() &&
        in.focused_after != in.focused_before)
      ++focus_moves;
    std::int64_t want_after = before;
    if (key == "ArrowDown") want_after = before + 1;
    if (key == "ArrowUp") want_after = before - 1;
    if (key == "NextError") {
      want_after = -1;
      for (std::int64_t r = before + 1; r < row_count; ++r)
        if (is_error_row(in.rows[static_cast<std::size_t>(r)])) {
          want_after = r;
          break;
        }
      if (want_after < 0)
        return refuse(prefix + "NEXT_ERROR_WITHOUT_ERROR" + at +
                      ":applied NextError but no error row "
                      "after the focus");
    }
    if (key != "initial" && after != want_after)
      return refuse(prefix + "FOCUS_MOVE_DISAGREE" + at +
                    ":key=" + key + ":focused_index=" +
                    std::to_string(before) + "->" +
                    std::to_string(after) + ":expected=" +
                    std::to_string(want_after));
  }
  if (text_events_total != merged.event_count)
    return refuse(prefix + "EVENT_TOTAL_DISAGREE:cross_rows=" +
                  std::to_string(text_events_total) +
                  ":merged_events=" +
                  std::to_string(merged.event_count));
  if (key_steps != nav.key_steps ||
      refusal_steps != nav.refusal_steps ||
      focus_moves != nav.focus_moves ||
      enter_toggles != nav.enter_toggles)
    return refuse(prefix + "NAV_COUNT_DISAGREE:key_steps=" +
                  std::to_string(key_steps) + "/" +
                  std::to_string(nav.key_steps) +
                  ":refusal_steps=" +
                  std::to_string(refusal_steps) + "/" +
                  std::to_string(nav.refusal_steps) +
                  ":focus_moves=" + std::to_string(focus_moves) +
                  "/" + std::to_string(nav.focus_moves) +
                  ":enter_toggles=" +
                  std::to_string(enter_toggles) + "/" +
                  std::to_string(nav.enter_toggles));

  // Text correspondence: cross rows in order, then
  // [STEP] blocks whose provenance + verbatim event
  // lines match the expected events one-to-one.
  {
    std::size_t cursor = 0;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
      const AiclTextSequenceDiffStepRow& row =
          merged.cross.steps[i];
      const std::string want =
          "s=" + std::to_string(row.step_index) + " " +
          row.label + " ev=" + std::to_string(row.text_events) +
          " diff=" + std::to_string(row.diff_events) +
          " e=" + std::to_string(row.expand_events) +
          " c=" + std::to_string(row.collapse_events) +
          " p=" + std::to_string(row.prune_events) +
          " both=" + std::to_string(row.deduped_events) +
          " only=" + std::to_string(row.detail_only_events) +
          " seq=" +
          (row.text_events == 0
               ? std::string("none")
               : std::to_string(row.first_sequence) + ".." +
                     std::to_string(row.last_sequence));
      bool found = false;
      while (cursor < merged_lines.size()) {
        const std::string line =
            trim_right(merged_lines[cursor++]);
        if (line == want) {
          found = true;
          break;
        }
      }
      if (!found)
        return refuse(prefix + "CROSS_ROW_TEXT_MISSING:step=" +
                      row.label + ":index=" +
                      std::to_string(i) + ":expected_line=\"" +
                      want + "\"");
    }
  }
  {
    std::size_t cursor = 0;
    std::int64_t verbatim_total = 0;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
      const AiclMarkerKeyboardNavStepInput& in =
          inputs[i].merged.nav;
      const std::string header_prefix =
          "[STEP " + std::to_string(i) + "/" +
          std::to_string(steps) + "] label=" + in.label +
          " key=" + in.key + " events=" +
          std::to_string(inputs[i].expected_events.size()) +
          " ";
      bool found = false;
      while (cursor < merged_lines.size()) {
        const std::string line =
            trim_right(merged_lines[cursor++]);
        if (line.rfind(header_prefix, 0) == 0) {
          found = true;
          break;
        }
        if (line.rfind("[STEP ", 0) == 0)
          return refuse(prefix + "STEP_HEADER_DISAGREE:step=" +
                        in.label + ":index=" +
                        std::to_string(i) + ":text_line=\"" +
                        line + "\":expected_prefix=\"" +
                        header_prefix + "\"");
      }
      if (!found)
        return refuse(prefix + "STEP_HEADER_MISSING:step=" +
                      in.label + ":index=" + std::to_string(i) +
                      ":expected_prefix=\"" + header_prefix +
                      "\"");
      // Provenance + verbatim pairs for this step.
      for (const std::string& event :
           inputs[i].expected_events) {
        if (cursor + 1 >= merged_lines.size())
          return refuse(prefix + "EVENT_TEXT_TRUNCATED:step=" +
                        in.label + ":event=" + event);
        const std::string provenance =
            trim_right(merged_lines[cursor++]);
        const std::string verbatim =
            trim_right(merged_lines[cursor++]);
        if (provenance.rfind("  seq=", 0) != 0 ||
            provenance.find(" step_index=" +
                            std::to_string(i) + " ") ==
                std::string::npos)
          return refuse(prefix + "EVENT_PROVENANCE_DISAGREE:"
                                 "step=" +
                        in.label + ":event=" + event +
                        ":text_line=\"" + provenance + "\"");
        if (verbatim != "    event=" + event)
          return refuse(prefix + "EVENT_TEXT_DISAGREE:step=" +
                        in.label + ":expected_event=" + event +
                        ":text_line=\"" + verbatim +
                        "\":event<->text one-to-one required");
        ++verbatim_total;
      }
    }
    if (verbatim_total != merged.event_count)
      return refuse(prefix + "EVENT_TEXT_TOTAL_DISAGREE:"
                             "verbatim_lines=" +
                    std::to_string(verbatim_total) +
                    ":merged_events=" +
                    std::to_string(merged.event_count));
  }

  std::vector<std::string> tail;
  tail.push_back("nav steps=" + std::to_string(steps) +
                 " keys=" + std::to_string(key_steps) +
                 " refusals=" + std::to_string(refusal_steps) +
                 " focus_moves=" + std::to_string(focus_moves) +
                 " enter_toggles=" +
                 std::to_string(enter_toggles));
  tail.push_back("nav_refusals at_end=" + std::to_string(at_end) +
                 " at_start=" + std::to_string(at_start) +
                 " no_next_error=" +
                 std::to_string(no_next_error) +
                 " enter=" + std::to_string(enter_refused));
  tail.push_back(
      "event_text_nav_one_to_one "
      "a3_online_authorized=false gui=false");
  std::string text = merged.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.merged = merged;
  out.nav = nav;
  out.step_count = steps;
  out.event_count = merged.event_count;
  out.key_steps = key_steps;
  out.refusal_steps = refusal_steps;
  out.focus_moves = focus_moves;
  out.enter_toggles = enter_toggles;
  out.at_end_refusals = at_end;
  out.at_start_refusals = at_start;
  out.no_next_error_refusals = no_next_error;
  out.enter_refusals = enter_refused;
  out.sequence_hash = merged.sequence_hash;
  out.text = text;
  out.merged_line_count = merged.line_count;
  out.line_count = merged.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : merged.lines)
    out.lines.push_back(line);
  for (const std::string& line : nav.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_MERGED_TEXT_NAV_SEQUENCE steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " key_steps=" + std::to_string(out.key_steps) +
      " refusal_steps=" + std::to_string(out.refusal_steps) +
      " focus_moves=" + std::to_string(out.focus_moves) +
      " enter_toggles=" + std::to_string(out.enter_toggles) +
      " at_end_refusals=" + std::to_string(out.at_end_refusals) +
      " at_start_refusals=" +
      std::to_string(out.at_start_refusals) +
      " no_next_error_refusals=" +
      std::to_string(out.no_next_error_refusals) +
      " enter_refusals=" + std::to_string(out.enter_refusals) +
      " keys=ArrowUp,ArrowDown,NextError,Enter"
      " width=" + std::to_string(cfg.width) +
      " merged_lines=" + std::to_string(out.merged_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence=event_text_nav_one_to_one"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance36 merged text
// and the advance30 nav sequence from the same
// inputs (same width), then cross-check them.
inline AiclMergedTextNavSequence
build_aicl_merged_text_nav_sequence(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclMergedTextNavSequenceConfig& cfg = {}) {
  const std::string prefix = "AICL_MERGED_TEXT_NAV_SEQUENCE_";
  auto refuse = [&prefix](const std::string& error) {
    AiclMergedTextNavSequence out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:merged text nav sequence "
        "never widens AiPolicy (A3 unauthorized)");
  AiclCrossEventTextMergeConfig merge_cfg;
  merge_cfg.width = cfg.width;
  merge_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclCrossEventTextMerge merged =
      build_aicl_cross_event_text_merge(inputs, merge_cfg);
  if (!merged.ok())
    return refuse("MERGED_REFUSED:" + merged.error);
  std::vector<AiclMarkerKeyboardNavStepInput> nav_inputs;
  nav_inputs.reserve(inputs.size());
  for (const AiclNavDetailMergedPruneStepInput& in : inputs)
    nav_inputs.push_back(in.merged.nav);
  AiclMarkerKeyboardNavSequenceConfig nav_cfg;
  nav_cfg.width = cfg.width;
  nav_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclMarkerKeyboardNavSequence nav =
      build_aicl_marker_keyboard_nav_sequence(nav_inputs,
                                              nav_cfg);
  if (!nav.ok()) return refuse("NAV_REFUSED:" + nav.error);
  return cross_check_aicl_merged_text_nav_sequence(
      merged, nav, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance36 merged report text joined to the
// deterministic five-segment hash-chain tail line:
// every segment re-verified (name/order/prev/
// payload/recomputed hash/final value), crossed
// against the verify rows inside the merged
// report, tail line last with formal=0.
struct ImportBatchMergedReportHashChainTailConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
  // Caller must assert the batch is a toy fixture,
  // never a formal asset; written into the lines.
  bool toy_fixture_not_formal = true;
};

struct ImportBatchMergedReportHashChainTail {
  std::string error;  // "" when report + tail held
  ImportBatchFullVerifyConsoleMergedReport merged;  // adv36
  std::vector<ImportBatchHashChainSegment> segments;
  // Merged text verbatim + chain tail line last,
  // every line exactly cfg.width. Empty on refusal.
  std::string text;
  std::string tail_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t merged_line_count = 0;
  std::int64_t segment_count = 0;  // 5 on success
  std::uint64_t chain_hash = 0;    // final segment hash
  std::uint64_t deterministic_hash = 0;
  std::uint64_t report_hash = 0;   // re-verified
  std::uint64_t merged_hash = 0;   // from merged report
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Full segment re-verification first, then the
// tail. Any tampered segment, verify-row
// disagreement, merged-text drift or formal claim
// refuses by name with no text and no lines.
inline ImportBatchMergedReportHashChainTail
render_import_batch_merged_report_hash_chain_tail(
    const ImportBatchFullVerifyConsoleMergedReport& merged,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchMergedReportHashChainTailConfig& cfg =
        {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchMergedReportHashChainTail out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = ImportBatchFullVerifyConsoleMergedReport{};
    out.segments.clear();
    out.text.clear();
    out.tail_line.clear();
    out.line_count = 0;
    out.merged_line_count = 0;
    out.segment_count = 0;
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
      "IMPORT_BATCH_MERGED_REPORT_HASH_CHAIN_TAIL_";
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
  if (!merged.ok())
    return refuse(prefix + "MERGED_REFUSED:" + merged.error);
  if (merged.formal_assets_present != 0 ||
      !merged.toy_fixture_not_formal ||
      merged.segment_count != 5 || merged.chain_hash == 0 ||
      merged.verify.segments.size() != 5)
    return refuse(prefix + "MERGED_SHAPE:segments=" +
                  std::to_string(merged.segment_count) +
                  ":verify_rows=" +
                  std::to_string(merged.verify.segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(merged.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  bool_name(merged.toy_fixture_not_formal) +
                  ":expected=5/5/0/true");
  // Re-verify the whole chain: name/order/prev/
  // payload/recomputed hash/final chain_hash.
  const ImportBatchHashChainVerification verification =
      verify_import_batch_hash_chain_segments(
          segments, merged.chain_hash);
  if (!verification.ok() || !verification.verified ||
      verification.segment_count != 5 ||
      verification.chain_hash != merged.chain_hash)
    return refuse(prefix + "CHAIN_VERIFY_REFUSED:" +
                  verification.error);
  // Cross each segment against the advance35 verify
  // rows carried inside the merged report.
  for (std::size_t i = 0; i < segments.size(); ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const ImportBatchMergedReportChainSegmentRow& row =
        merged.verify.segments[i];
    if (row.index != static_cast<std::int64_t>(i) ||
        row.name != seg.name || row.prev_hash != seg.prev_hash ||
        row.hash != seg.hash || !row.link_ok ||
        !row.console_row_ok ||
        row.payload_bytes !=
            static_cast<std::int64_t>(seg.payload.size()))
      return refuse(prefix + "SEGMENT_VERIFY_ROW_DISAGREE:"
                             "segment=" +
                    std::to_string(i) + ":name=" + seg.name +
                    ":row=" + row.name + ":prev_hash=" +
                    advance21_detail::hex64(seg.prev_hash) +
                    "/" + advance21_detail::hex64(row.prev_hash) +
                    ":hash=" + advance21_detail::hex64(seg.hash) +
                    "/" + advance21_detail::hex64(row.hash) +
                    ":link_ok=" + bool_name(row.link_ok));
  }
  if (segments.front().payload.find(
          "formal_assets_present=0") == std::string::npos ||
      segments.back().payload.find(
          "formal_assets_present=0") == std::string::npos ||
      segments.back().name != "verdict_footer")
    return refuse(prefix + "SEGMENT_PAYLOAD_FORMAL_DRIFT:"
                           "genesis/verdict payloads must "
                           "carry formal_assets_present=0 "
                           "(toy fixture, never formal)");

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> merged_lines =
      advance26_detail::split_fixed_lines(merged.text);
  if (static_cast<std::int64_t>(merged_lines.size()) !=
          merged.line_count ||
      merged_lines.empty())
    return refuse(prefix + "MERGED_LINE_COUNT:lines=" +
                  std::to_string(merged_lines.size()) + "/" +
                  std::to_string(merged.line_count));
  for (const std::string& line : merged_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "MERGED_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  if (trim_right(merged_lines.back()).find(
          "formal_assets_present=0") == std::string::npos)
    return refuse(prefix + "MERGED_FOOTER_DRIFT:last merged "
                           "line must carry "
                           "formal_assets_present=0");
  if (merged.hash != advance20_detail::fnv1a(merged.text))
    return refuse(prefix + "MERGED_HASH_DISAGREE:declared=" +
                  advance21_detail::hex64(merged.hash) +
                  ":recomputed=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(merged.text)));

  const std::string tail_line =
      "chain_tail segments=5 chain_hash=" +
      advance21_detail::hex64(merged.chain_hash) +
      " formal_assets_present=0";
  if (tail_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                  tail_line + "\":width=" +
                  std::to_string(cfg.width));
  std::string text = merged.text;
  text += fit_width(tail_line, width);
  text += '\n';

  out.merged = merged;
  out.segments = segments;
  out.text = text;
  out.tail_line = tail_line;
  out.merged_line_count = merged.line_count;
  out.line_count = merged.line_count + 1;
  out.segment_count = 5;
  out.chain_hash = merged.chain_hash;
  out.deterministic_hash = merged.deterministic_hash;
  out.report_hash = merged.report_hash;
  out.merged_hash = merged.merged_hash;
  out.deterministic_verdict = merged.deterministic_verdict;
  out.per_run_hashes_equal = merged.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : verification.lines)
    out.lines.push_back(line);
  for (const std::string& line : merged.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_MERGED_REPORT_HASH_CHAIN_TAIL segments=5"
      " segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer final_segment=verdict_footer"
      " width=" +
      std::to_string(cfg.width) +
      " merged_lines=" + std::to_string(out.merged_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " chain_hash_reverified=true"
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " report_hash=" + advance21_detail::hex64(out.report_hash) +
      " merged_hash=" + advance21_detail::hex64(out.merged_hash) +
      " tail_line=\"" + tail_line +
      "\" deterministic_verdict=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Verify one handed-in tailed text against the
// merged report + segments: re-render the expected
// text and compare byte for byte. A forged tail
// line (or any other byte) refuses by name with
// no text.
inline ImportBatchMergedReportHashChainTail
verify_import_batch_merged_report_hash_chain_tail_text(
    const ImportBatchFullVerifyConsoleMergedReport& merged,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchMergedReportHashChainTailConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_MERGED_REPORT_HASH_CHAIN_TAIL_";
  ImportBatchMergedReportHashChainTail expected =
      render_import_batch_merged_report_hash_chain_tail(
          merged, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchMergedReportHashChainTail out;
    out.error = prefix + error;
    return out;
  };
  if (handed_text.empty())
    return refuse("TEXT_EMPTY:handed tailed text is empty");
  const std::vector<std::string> handed_lines =
      advance26_detail::split_fixed_lines(handed_text);
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  if (handed_lines.empty() ||
      trim_right(handed_lines.back()) != expected.tail_line)
    return refuse("TAIL_LINE_MISMATCH:expected=\"" +
                  expected.tail_line + "\":handed_last_line=\"" +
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

// Reports overload: build the advance36 merged
// report and the advance31 hash chain from the
// same workers={1,4} reports, cross their chain
// hashes, then re-verify + tail. Any other worker
// set refuses by name with no text.
inline ImportBatchMergedReportHashChainTail
render_import_batch_merged_report_hash_chain_tail(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchMergedReportHashChainTailConfig& cfg =
        {}) {
  const std::string prefix =
      "IMPORT_BATCH_MERGED_REPORT_HASH_CHAIN_TAIL_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchMergedReportHashChainTail out;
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
  ImportBatchFullVerifyConsoleMergedReportConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.formal_assets_present = cfg.formal_assets_present;
  merged_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchFullVerifyConsoleMergedReport merged =
      render_import_batch_full_verify_console_merged_report(
          reports, worker_counts, merged_cfg);
  if (!merged.ok())
    return refuse("MERGED_REFUSED:" + merged.error);
  ImportBatchVerdictProgressDeterminismReportConfig chain_cfg;
  chain_cfg.width = cfg.width;
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          reports, worker_counts, chain_cfg);
  if (!chain.ok()) return refuse("CHAIN_REFUSED:" + chain.error);
  if (chain.formal_assets_present != 0 ||
      chain.chain_hash != merged.chain_hash ||
      chain.segments.size() != 5)
    return refuse("CHAIN_MERGED_DISAGREE:chain_hash=" +
                  advance21_detail::hex64(chain.chain_hash) +
                  ":merged_chain_hash=" +
                  advance21_detail::hex64(merged.chain_hash) +
                  ":segments=" +
                  std::to_string(chain.segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(chain.formal_assets_present));
  return render_import_batch_merged_report_hash_chain_tail(
      merged, chain.segments, cfg);
}

}  // namespace wf::milestone
