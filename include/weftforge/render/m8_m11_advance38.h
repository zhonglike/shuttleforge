// Shuttleforge M8-M11 advance, thirty-eighth cut
// (2026-12-26, based on advance37). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, third round,
//      camera_motion class --
//      run_vbv_rotate3_camera_encode() is the
//      advance29 rotation at index 9 (camera_motion
//      again, third round of the four classes
//      synthetic_static / camera_motion / beach_v17 /
//      camera_fresh_rerender, after advance37's
//      index 8 opened the third round) with the
//      profile pinned to tight_2p5m (bitrate
//      2500000, maxrate 2800000, bufsize 560000):
//      the VBV bound 3360000 exceeds the 3000000
//      window cap, so guarantees_window_cap=false,
//      written out explicitly and dual-checked
//      against both the bound and the dry category
//      summary (advance29); upgrading it to true or
//      any other profile refuses by name, never
//      upgraded. Frame source is synthetic + derived
//      pan-crop, disclosed verbatim: never a fresh
//      per-frame re-render, never an original
//      capture, never a camera capture; capture /
//      fresh claims and an undisclosed source refuse
//      by name. real_encode is explicit as in
//      advance29-37 (true requires ffmpeg+libx264,
//      false requires observation_replay, either
//      impersonation refuses by name; the demo runs
//      the real ffmpeg encode over derived pan-crop
//      frames, the unit test replays an observation
//      and says so, real_encode=false). held =
//      measured worst sliding-1s window <= cap &&
//      PSNR >= floor; a measured miss is a
//      held=false verdict, not a refusal. Legacy red
//      3031632 stays retained held=false on every
//      result, refusals included. Hardware encode /
//      real GPU NOT_VERIFIED.
//
//  M10+: multi3 full-chain audit JSON (advance37,
//      thirteen stages) joined to a batch
//      multi-document export index layer --
//      run_av_offset_svg_batch_multi3_batch_export_
//      index() runs the advance37 chain, then
//      exports the same multi-document batch to a
//      second directory (batch_export), reads its
//      index JSON back from disk (batch_index_json)
//      and cross-checks it (batch_index_cross_check)
//      against the chain: every batch entry against
//      the chain's exported entries (id/file/bytes/
//      hash/peak/label, in order), the localized
//      ids at their index positions, and the handed
//      index bytes field by field with no struct
//      trusted for the JSON side (schema, fixed key
//      order, document_count/total_bytes, every
//      document entry in order, NOT_VERIFIED tail,
//      byte equality with the batch export and with
//      the chain's own index). Sixteen stages total
//      (the thirteen, then batch_export,
//      batch_index_json, batch_index_cross_check).
//      The cross-check overload takes a held
//      advance37 result, a held batch export and
//      handed-in index JSON text, so a forged
//      schema/key order/entry/count/tail refuses by
//      name with no lines, no stages and no index
//      JSON (no half product); the one-call run
//      removes the batch files it just wrote if the
//      cross-check refuses, and the chain directory
//      is left restored. Pure file/data; real vsync
//      / GPU / audio NOT_VERIFIED.
//
//  AICL+: advance37 navigation sequence joined to
//      the error-detail expansion merge check --
//      build_aicl_nav_sequence_detail_merge() builds
//      the advance37 merged-text nav sequence and
//      the advance31 nav-detail merged sequence from
//      the same step inputs, then cross-checks the
//      error-detail expansion one-to-one: per step,
//      detail step label/key agree with the nav
//      step, the detail ids, the ERROR DETAIL block
//      ids extracted from the detail merged text,
//      the detail summary lines, the caller detail
//      inputs and the expected detail ids each
//      correspond exactly to the nav step's expanded
//      set in panel order (missing / extra /
//      duplicate / out-of-order refuse by name, no
//      partial result), and detail step/block/max
//      counts are recomputed and must agree. The
//      output text is the advance37 text verbatim
//      plus one detail line per step, a detail
//      summary and an a3_online_authorized=false
//      footer last. AiPolicy is never widened, A3
//      online channel still unauthorized
//      (a3_online_authorized=false, asserted offline
//      in the demo: online_allowed=false,
//      authorize=AiOnlineDenied), not done, no GUI.
//
//  M11+: advance37 chain-tail line joined to the
//      advance32 console verify rows, merged into
//      one report -- render_import_batch_chain_
//      tail_console_merge() takes the advance37
//      tailed report (merged + chain_tail) plus the
//      advance32 hash-chain console, re-checks the
//      tailed text shape and its chain_tail last
//      line, the console text shape/hash/header/
//      footer, and the row-for-row alignment of the
//      five console rows against both the chain
//      segments and the verify rows inside the
//      merged report, then appends the console text
//      verbatim and a formal_assets_present=0
//      footer as the last line (toy fixture, not
//      formal, written out). Tampering any row or
//      segment refuses by name with no text; the
//      verify overload additionally cross-checks a
//      handed-in text byte for byte (a forged row
//      or footer refuses by name, no text). The
//      reports overload builds tailed report +
//      console from the same workers={1,4} reports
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
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance37.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, third round,
// camera_motion class, tight_2p5m pinned,
// guarantees=false (bound 3360000 > cap 3000000).
inline constexpr std::int64_t
    kVbvRotate3CameraBitrateBps = 2'500'000;
inline constexpr std::int64_t
    kVbvRotate3CameraMaxrateBps = 2'800'000;
inline constexpr std::int64_t
    kVbvRotate3CameraBufsizeBits = 560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotate3CameraBoundBps =
    kVbvRotate3CameraMaxrateBps +
    kVbvRotate3CameraBufsizeBits;
inline constexpr const char* kVbvRotate3CameraProfile =
    "tight_2p5m";
inline constexpr const char*
    kVbvRotate3CameraNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate3CameraNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate3CameraEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 9
  std::string profile_name = kVbvRotate3CameraProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000. A
  // measured pass never upgrades it.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate3CameraBoundBps;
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

// Dry batch + camera_motion spot-check observation
// at rotation index 9 (third round) and tight_2p5m.
// Profile/guarantees-upgrade/disclosure/replay
// shape refuses by name here; everything else (dry
// batch, category, encoder honesty, guarantees
// dual check against bound AND dry summary, held
// verdict) is the advance29 layer at rotation
// index 9, wrapped by name.
inline VbvRotate3CameraEncode
run_vbv_rotate3_camera_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate3CameraEncode out;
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
  const std::string prefix = "M9_ROTATE3_CAMERA_ENCODE_";
  if (vbv_rotate_category(9) != "camera_motion")
    return refuse(prefix + "ROTATION_DRIFT:index=9:selected=" +
                  vbv_rotate_category(9) +
                  ":expected=camera_motion");
  if (obs.category != "camera_motion")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=9:selected=camera_motion"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate3CameraBitrateBps ||
      obs.maxrate_bps != kVbvRotate3CameraMaxrateBps ||
      obs.bufsize_bits != kVbvRotate3CameraBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate3CameraProfile) +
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
    return refuse(prefix + "GUARANTEES_MUST_BE_FALSE:"
                           "category=camera_motion"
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
  // Frame disclosure: synthetic + derived +
  // not_original_capture + not_fresh token, never a
  // capture claim, never a fresh-rerender claim.
  // Impersonation (capture/fresh claim) is named
  // before a merely missing token. The negated
  // tokens themselves are not claims.
  const std::string& src = obs.frame_source;
  const bool has_not_capture =
      src.find(kVbvRotate3CameraNotCaptureToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate3CameraNotFreshToken) !=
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
                  ":synthetic derived pan-crop frames "
                  "never pose as an original or camera "
                  "capture");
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
      !has_not_capture || !has_not_fresh)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  src +
                  ":must carry synthetic+derived+" +
                  kVbvRotate3CameraNotCaptureToken + "+" +
                  kVbvRotate3CameraNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 9, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "camera_motion" ||
      rotate.rotation_index != 9 ||
      rotate.vbv_bound_bps != kVbvRotate3CameraBoundBps ||
      rotate.guarantees_window_cap ||
      rotate.legacy_failure_window_bps != 3'031'632 ||
      rotate.legacy_held || !rotate.legacy_retained)
    return refuse(prefix + "ROTATE_SHAPE:selected=" +
                  rotate.selected_category +
                  ":vbv_bound_bps=" +
                  std::to_string(rotate.vbv_bound_bps) +
                  ":guarantees_window_cap=" +
                  bool_name(rotate.guarantees_window_cap) +
                  ":expected=camera_motion/3360000/false");

  out.held = rotate.held;
  out.window_within_cap = rotate.window_within_cap;
  out.psnr_above_floor = rotate.psnr_above_floor;
  out.guarantees_window_cap = false;
  out.lines = rotate.lines;
  out.rotate = std::move(rotate);
  out.lines.push_back(
      "M9_ROTATE3_CAMERA_ENCODE rotation_index=9"
      " rotation_round=3"
      " selected_category=camera_motion"
      " profile=tight_2p5m frame_source=" +
      obs.frame_source +
      " synthetic=true derived=true pan_crop=true"
      " original_capture=false camera_capture=false"
      " fresh_per_frame_rerender=false"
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
      " held=" + bool_name(out.held) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.rotate.hash);
  h = hash_str(h, out.profile_name);
  h = hash_mix(h, 9u);  // rotation_index, third round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=false
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance37 multi3 full-chain audit JSON (thirteen
// stages) joined to a batch multi-document export
// index layer: batch export + index JSON read back
// + byte-level cross-check (sixteen stages total).
struct AvOffsetSvgBatchMulti3BatchExportIndex {
  std::string error;  // "" when chain + batch held
  AvOffsetSvgBatchMulti3FullChainAuditJson full;  // adv37
  AvOffsetSvgBatchExport batch;  // batch export layer
  // Batch index JSON bytes, cross-checked. Empty
  // on refusal, never partial.
  std::string index_json;
  // Pinned sixteen-stage reporting list on success
  // (the advance37 thirteen, then batch_export,
  // batch_index_json, batch_index_cross_check).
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
  std::uint64_t audit_hash = 0;   // from advance37
  std::uint64_t index_hash = 0;   // FNV-1a over index
  std::uint64_t batch_hash = 0;   // batch export hash
  std::string tamper_error;       // as in audit JSON
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Pinned stage list for this layer (sixteen): the
// advance37 thirteen stages, then the batch export,
// its index JSON and the index cross-check.
inline const std::vector<std::string>&
av_offset_svg_batch_multi3_batch_export_index_stages() {
  static const std::vector<std::string> kStages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check_artifacts",
      "reverify",      "audit_json_export",
      "audit_json_cross_check", "batch_export",
      "batch_index_json", "batch_index_cross_check"};
  return kStages;
}

// Held advance37 chain + held batch export +
// handed-in index JSON text -> entry-by-entry and
// field-by-field cross-check -> byte equality. Any
// forged batch entry or index field refuses by
// name with no lines, no stages and no index JSON
// (no half product); disk is never touched here.
inline AvOffsetSvgBatchMulti3BatchExportIndex
cross_check_av_offset_svg_batch_multi3_batch_export_index(
    AvOffsetSvgBatchMulti3FullChainAuditJson full,
    AvOffsetSvgBatchExport batch,
    const std::string& index_json) {
  using namespace advance17_detail;
  using advance20_detail::fmt_fixed;
  AvOffsetSvgBatchMulti3BatchExportIndex out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.batch = AvOffsetSvgBatchExport{};
    out.index_json.clear();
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
    out.index_hash = 0;
    out.batch_hash = 0;
    out.tamper_error.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX_";
  if (!full.ok()) {
    out.full = std::move(full);
    return refuse(prefix + "FULLCHAIN_AUDIT_JSON_REFUSED:" +
                  out.full.error);
  }
  out.full = std::move(full);
  if (out.full.stages !=
          av_offset_svg_batch_multi3_fullchain_audit_json_stages() ||
      out.full.mismatched != 3 ||
      out.full.localized_ids.size() != 3 ||
      out.full.document_count < 4 ||
      out.full.unaffected != out.full.document_count - 3)
    return refuse(prefix + "FULLCHAIN_SHAPE:stages=" +
                  std::to_string(out.full.stages.size()) +
                  ":documents=" +
                  std::to_string(out.full.document_count) +
                  ":mismatched=" +
                  std::to_string(out.full.mismatched) +
                  ":expected=13 stages,documents>=4,"
                  "mismatched=3");
  if (!batch.ok())
    return refuse(prefix + "BATCH_EXPORT_REFUSED:" +
                  batch.error);
  const std::vector<AvOffsetSvgBatchEntry>& chain_entries =
      out.full.chain.full.chain.exported.entries;
  if (static_cast<std::int64_t>(batch.entries.size()) !=
          out.full.document_count ||
      static_cast<std::int64_t>(chain_entries.size()) !=
          out.full.document_count ||
      batch.total_bytes != out.full.total_bytes)
    return refuse(prefix + "BATCH_SHAPE:batch_documents=" +
                  std::to_string(batch.entries.size()) +
                  ":chain_documents=" +
                  std::to_string(chain_entries.size()) +
                  ":batch_total_bytes=" +
                  std::to_string(batch.total_bytes) +
                  ":expected=" +
                  std::to_string(out.full.document_count) +
                  "/" + std::to_string(out.full.total_bytes));
  // Every batch entry against the chain's exported
  // entry at the same index position, all fields.
  for (std::size_t i = 0; i < batch.entries.size(); ++i) {
    const AvOffsetSvgBatchEntry& e = batch.entries[i];
    const AvOffsetSvgBatchEntry& c = chain_entries[i];
    if (e.id != c.id || e.file_name != c.file_name ||
        e.bytes != c.bytes || e.hash != c.hash ||
        fmt_fixed(e.peak_ms, 3) != fmt_fixed(c.peak_ms, 3) ||
        fmt_fixed(e.peak_t_s, 3) != fmt_fixed(c.peak_t_s, 3) ||
        e.peak_bucket_index != c.peak_bucket_index ||
        e.label != c.label)
      return refuse(prefix + "BATCH_ENTRY_DISAGREE:slot=" +
                    std::to_string(i) + ":id=" + e.id +
                    ":file=" + e.file_name +
                    ":bytes=" + std::to_string(e.bytes) +
                    ":hash=" +
                    advance21_detail::hex64(e.hash) +
                    ":expected=" + c.id + "/" + c.file_name +
                    "/" + std::to_string(c.bytes) + "/" +
                    advance21_detail::hex64(c.hash));
  }
  // The three localized documents sit in the batch
  // index at their localized index positions.
  for (std::size_t k = 0; k < 3; ++k) {
    const std::int64_t pos =
        out.full.localized_index_positions[k];
    if (pos < 0 || pos >= out.full.document_count ||
        batch.entries[static_cast<std::size_t>(pos)].id !=
            out.full.localized_ids[k])
      return refuse(prefix + "LOCALIZED_INDEX_DISAGREE:slot=" +
                    std::to_string(k) + ":id=" +
                    out.full.localized_ids[k] +
                    ":index_position=" +
                    std::to_string(pos));
  }

  // Cross-check the handed index bytes. No struct
  // is trusted for this side: schema, key order,
  // counts and every document entry are read out
  // of the text itself.
  if (index_json.empty())
    return refuse(prefix + "INDEX_JSON_EMPTY:handed batch "
                           "index JSON text is empty");
  const std::string schema_prefix =
      "{\"schema\":\"" +
      std::string(kAvOffsetSvgBatchIndexSchema) + "\",";
  if (index_json.rfind(schema_prefix, 0) != 0)
    return refuse(prefix + "INDEX_SCHEMA_MISMATCH:expected=" +
                  std::string(kAvOffsetSvgBatchIndexSchema) +
                  ":handed_prefix=\"" +
                  index_json.substr(
                      0, std::min<std::size_t>(
                             index_json.size(), 64)) +
                  "\"");
  {
    const char* keys[] = {"\"schema\":",
                          "\"document_count\":",
                          "\"total_bytes\":",
                          "\"documents\":",
                          "\"real_gpu\":"};
    std::size_t at = 0;
    for (const char* key : keys) {
      const std::size_t found = index_json.find(key, at);
      if (found == std::string::npos)
        return refuse(prefix + "INDEX_KEY_ORDER_DRIFT:key=" +
                      key + ":fixed key order required");
      at = found + std::string(key).size();
    }
  }
  if (index_json.find("\"document_count\":" +
                      std::to_string(out.full.document_count) +
                      ",") == std::string::npos ||
      index_json.find("\"total_bytes\":" +
                      std::to_string(out.full.total_bytes) +
                      ",") == std::string::npos)
    return refuse(prefix + "INDEX_COUNTS_MISMATCH:documents=" +
                  std::to_string(out.full.document_count) +
                  ":total_bytes=" +
                  std::to_string(out.full.total_bytes) +
                  ":handed index counts disagree");
  {
    std::size_t at = index_json.find("\"documents\":[");
    if (at == std::string::npos)
      return refuse(prefix + "INDEX_DOCUMENTS_MISSING");
    for (std::size_t i = 0; i < batch.entries.size(); ++i) {
      const AvOffsetSvgBatchEntry& e = batch.entries[i];
      const std::string entry =
          "{\"id\":\"" + advance22_detail::json_escape(e.id) +
          "\",\"file\":\"" +
          advance22_detail::json_escape(e.file_name) +
          "\",\"bytes\":" + std::to_string(e.bytes) +
          ",\"hash\":\"" + advance21_detail::hex64(e.hash) +
          "\",\"peak_ms\":" + fmt_fixed(e.peak_ms, 3) +
          ",\"peak_t_s\":" + fmt_fixed(e.peak_t_s, 3) +
          ",\"peak_bucket_index\":" +
          std::to_string(e.peak_bucket_index) +
          ",\"label\":\"" +
          advance22_detail::json_escape(e.label) + "\"}";
      const std::size_t found = index_json.find(entry, at);
      if (found == std::string::npos)
        return refuse(prefix + "INDEX_ENTRY_MISMATCH:slot=" +
                      std::to_string(i) + ":id=" + e.id +
                      ":bytes=" + std::to_string(e.bytes) +
                      ":hash=" +
                      advance21_detail::hex64(e.hash) +
                      ":entry bytes not found in handed "
                      "index in document order");
      at = found + entry.size();
    }
  }
  const std::string tail =
      "],\"real_gpu\":\"NOT_VERIFIED\"}\n";
  if (index_json.size() < tail.size() ||
      index_json.compare(index_json.size() - tail.size(),
                         tail.size(), tail) != 0)
    return refuse(prefix + "INDEX_TAIL_MISMATCH:expected "
                           "tail real_gpu=NOT_VERIFIED");
  if (index_json != batch.index_json) {
    std::size_t diff = 0;
    while (diff < index_json.size() &&
           diff < batch.index_json.size() &&
           index_json[diff] == batch.index_json[diff])
      ++diff;
    return refuse(prefix + "INDEX_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(index_json.size()) +
                  ":batch_index_bytes=" +
                  std::to_string(batch.index_json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(diff));
  }
  if (index_json !=
      out.full.chain.full.chain.exported.index_json)
    return refuse(prefix + "INDEX_DISAGREE_CHAIN:batch "
                           "index bytes disagree with the "
                           "chain export index bytes");

  out.batch = batch;
  out.index_json = index_json;
  out.stages =
      av_offset_svg_batch_multi3_batch_export_index_stages();
  out.document_count = out.full.document_count;
  out.localized_ids = out.full.localized_ids;
  out.localized_index_positions =
      out.full.localized_index_positions;
  out.tamper_offsets = out.full.tamper_offsets;
  out.mismatched = out.full.mismatched;
  out.unaffected = out.full.unaffected;
  out.total_bytes = out.full.total_bytes;
  out.verify_hash = out.full.verify_hash;
  out.audit_hash = out.full.audit_hash;
  out.index_hash = advance20_detail::fnv1a(index_json);
  out.batch_hash = batch.hash;
  out.tamper_error = out.full.tamper_error;
  for (const std::string& line : out.full.lines)
    out.lines.push_back(line);
  for (const std::string& line : batch.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX_STAGE "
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
  for (const AvOffsetSvgBatchEntry& e : batch.entries) {
    if (!document_ids.empty()) document_ids += ",";
    document_ids += e.id;
  }
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check,"
      "batch_export,batch_index_json,"
      "batch_index_cross_check"
      " document_ids=" +
      document_ids +
      " index_schema=" +
      std::string(kAvOffsetSvgBatchIndexSchema) +
      " index_key_order=fixed index_bytes=" +
      std::to_string(out.index_json.size()) +
      " index_bytes_equal_batch=true"
      " index_bytes_equal_chain=true"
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
  h = hash_mix(h, out.full.hash);
  h = hash_mix(h, out.batch_hash);
  h = hash_mix(h, out.index_hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full chain in one call: advance37 chain (export
// -> ... -> audit_json_cross_check) in chain_dir,
// then the batch multi-document export of the same
// items into batch_dir, its index JSON read back
// from disk and cross-checked. Any refusal leaves
// no lines/stages/index JSON; batch files written
// by this call are removed if the cross-check
// refuses (no half product on disk either), and
// the chain directory is left restored.
inline AvOffsetSvgBatchMulti3BatchExportIndex
run_av_offset_svg_batch_multi3_batch_export_index(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& chain_dir,
    const std::filesystem::path& batch_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_BATCH_EXPORT_INDEX_";
  AvOffsetSvgBatchMulti3FullChainAuditJson full =
      run_av_offset_svg_batch_multi3_fullchain_audit_json(
          items, chain_dir, cfg);
  if (!full.ok()) {
    AvOffsetSvgBatchMulti3BatchExportIndex out;
    out.error = prefix + "FULLCHAIN_AUDIT_JSON_REFUSED:" +
                full.error;
    out.full = std::move(full);
    return out;
  }
  AvOffsetSvgBatchExport batch = export_av_offset_svg_batch(
      items, batch_dir, cfg.export_cfg);
  if (!batch.ok()) {
    AvOffsetSvgBatchMulti3BatchExportIndex out;
    out.error = prefix + "BATCH_EXPORT_REFUSED:" + batch.error;
    out.full = std::move(full);
    return out;
  }
  auto remove_batch_files = [&items, &batch_dir, &cfg]() {
    std::error_code ec;
    for (const AvOffsetSvgBatchItem& item : items)
      std::filesystem::remove(batch_dir / item.file_name, ec);
    std::filesystem::remove(
        batch_dir / cfg.export_cfg.index_file_name, ec);
  };
  std::string index_on_disk;
  {
    std::ifstream in(
        batch_dir / cfg.export_cfg.index_file_name,
        std::ios::binary);
    if (in)
      index_on_disk.assign(
          std::istreambuf_iterator<char>(in),
          std::istreambuf_iterator<char>());
    if (!in || index_on_disk.empty()) {
      remove_batch_files();
      AvOffsetSvgBatchMulti3BatchExportIndex out;
      out.error = prefix + "INDEX_READ_FAILED:index=" +
                  cfg.export_cfg.index_file_name;
      out.full = std::move(full);
      return out;
    }
  }
  AvOffsetSvgBatchMulti3BatchExportIndex out =
      cross_check_av_offset_svg_batch_multi3_batch_export_index(
          std::move(full), std::move(batch), index_on_disk);
  if (!out.ok()) remove_batch_files();
  return out;
}

// ============================ AICL+ =========================
// Advance37 navigation sequence joined to the
// advance31 error-detail expansion merge: detail
// blocks / detail ids / detail inputs / expected
// ids correspond one-to-one with each nav step's
// expanded set, counts recomputed, detail tail
// lines appended, a3 footer last.
struct AiclNavSequenceDetailMergeConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclNavSequenceDetailMerge {
  std::string error;  // "" when nav and detail agree
  AiclMergedTextNavSequence nav_sequence;    // advance37
  AiclNavDetailMergedSequence detail;        // advance31
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t key_steps = 0;
  std::int64_t refusal_steps = 0;
  std::int64_t focus_moves = 0;
  std::int64_t enter_toggles = 0;
  std::int64_t detail_steps = 0;   // expanded > 0
  std::int64_t detail_blocks = 0;  // total blocks
  std::int64_t max_expanded = 0;
  std::uint64_t sequence_hash = 0;  // from advance37
  // Advance37 text verbatim + one detail line per
  // step + detail summary + a3 footer last, every
  // line exactly cfg.width. Empty on refusal (no
  // partial result).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t nav_line_count = 0;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance37 nav sequence
// against one held advance31 detail sequence over
// the same step inputs. Any missing / extra /
// duplicate / out-of-order detail block, id, input
// or expected id refuses by name with no text and
// no lines.
inline AiclNavSequenceDetailMerge
cross_check_aicl_nav_sequence_detail_merge(
    const AiclMergedTextNavSequence& nav_sequence,
    const AiclNavDetailMergedSequence& detail,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclNavSequenceDetailMergeConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclNavSequenceDetailMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.nav_sequence = AiclMergedTextNavSequence{};
    out.detail = AiclNavDetailMergedSequence{};
    out.step_count = 0;
    out.event_count = 0;
    out.key_steps = 0;
    out.refusal_steps = 0;
    out.focus_moves = 0;
    out.enter_toggles = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.nav_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_NAV_SEQUENCE_DETAIL_MERGE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:nav sequence detail "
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
  if (!nav_sequence.ok())
    return refuse(prefix + "NAV_SEQUENCE_REFUSED:" +
                  nav_sequence.error);
  if (!detail.ok())
    return refuse(prefix + "DETAIL_REFUSED:" + detail.error);
  if (nav_sequence.ai_policy_widened ||
      nav_sequence.a3_online_authorized ||
      detail.ai_policy_widened ||
      detail.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  if (steps < 2 || nav_sequence.step_count != steps ||
      detail.step_count != steps ||
      static_cast<std::int64_t>(nav_sequence.nav.steps.size()) !=
          steps ||
      static_cast<std::int64_t>(detail.steps.size()) != steps)
    return refuse(prefix + "STEP_COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":nav_sequence=" +
                  std::to_string(nav_sequence.step_count) +
                  ":detail=" +
                  std::to_string(detail.step_count) +
                  ":detail_steps=" +
                  std::to_string(detail.steps.size()));

  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  // Exact correspondence of one id list against the
  // expanded set: duplicate, missing and extra are
  // named separately before plain order drift.
  auto check_ids = [&prefix, &join_ids](
                       const std::vector<std::string>& got,
                       const std::vector<std::string>& want,
                       const std::string& what,
                       const std::string& at,
                       bool panel_order = true) -> std::string {
    std::set<std::string> seen;
    for (const std::string& id : got)
      if (!seen.insert(id).second)
        return prefix + what + "_DUPLICATE" + at + ":id=" + id +
               ":expanded=" + join_ids(want);
    for (const std::string& id : want)
      if (seen.count(id) == 0)
        return prefix + what + "_MISSING" + at + ":id=" + id +
               ":got=" + join_ids(got) +
               ":expanded=" + join_ids(want);
    for (const std::string& id : got)
      if (std::find(want.begin(), want.end(), id) ==
          want.end())
        return prefix + what + "_EXTRA" + at + ":id=" + id +
               ":expanded=" + join_ids(want) +
               ":collapsed rows carry no detail";
    if (panel_order && got != want)
      return prefix + what + "_ORDER_DISAGREE" + at +
             ":got=" + join_ids(got) +
             ":expanded=" + join_ids(want) +
             ":panel order required";
    return "";
  };

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::vector<std::string> tail;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedStepInput& in =
        inputs[i].merged;
    const AiclMarkerKeyboardNavStep& nav_step =
        nav_sequence.nav.steps[i];
    const AiclNavDetailMergedStep& detail_step =
        detail.steps[i];
    const std::string at = ":step=" + in.nav.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + in.nav.key;
    if (nav_step.label != in.nav.label ||
        nav_step.key != in.nav.key ||
        detail_step.label != in.nav.label ||
        detail_step.key != in.nav.key ||
        detail_step.nav_step.label != in.nav.label ||
        detail_step.nav_step.key != in.nav.key ||
        detail_step.nav_step.focused_after !=
            nav_step.focused_after ||
        detail_step.nav_step.expanded_ids !=
            nav_step.expanded_ids)
      return refuse(prefix + "STEP_IDENTITY_DISAGREE" + at +
                    ":nav=" + nav_step.label + "/" +
                    nav_step.key +
                    ":detail=" + detail_step.label + "/" +
                    detail_step.key);
    const std::vector<std::string>& expanded =
        nav_step.expanded_ids;  // panel order
    if (expanded != in.nav.expected_expanded_ids)
      return refuse(prefix + "EXPANDED_DISAGREE" + at +
                    ":expanded=" + join_ids(expanded) +
                    ":expected=" +
                    join_ids(in.nav.expected_expanded_ids));
    if (const std::string err = check_ids(
            detail_step.detail_ids, expanded, "DETAIL_ID", at);
        !err.empty())
      return refuse(err);
    if (const std::string err = check_ids(
            in.expected_detail_ids, expanded,
            "EXPECTED_DETAIL_ID", at);
        !err.empty())
      return refuse(err);
    std::vector<std::string> input_ids;
    for (const AiclPanelErrorDetailInput& d :
         in.detail_inputs)
      input_ids.push_back(d.row_id);
    // Detail inputs cover exactly the expanded rows
    // as a set (caller registration order, as in
    // advance31): duplicate/missing/extra are each
    // named; the rendered blocks carry panel order.
    if (const std::string err = check_ids(
            input_ids, expanded, "DETAIL_INPUT", at,
            /*panel_order=*/false);
        !err.empty())
      return refuse(err);
    // ERROR DETAIL blocks extracted from the detail
    // merged text itself, in text order.
    std::vector<std::string> block_ids;
    {
      const std::vector<std::string> lines =
          advance26_detail::split_fixed_lines(
              detail_step.merged_text);
      if (lines.empty())
        return refuse(prefix + "DETAIL_TEXT_EMPTY" + at);
      bool saw_header = false;
      for (const std::string& line : lines) {
        if (line.size() != width ||
            advance22_detail::has_control_char(line))
          return refuse(prefix + "DETAIL_LINE_SHAPE" + at +
                        ":width=" +
                        std::to_string(line.size()) +
                        ":expected=" +
                        std::to_string(cfg.width));
        std::string trimmed = line;
        while (!trimmed.empty() && trimmed.back() == ' ')
          trimmed.pop_back();
        if (trimmed.rfind("[ERROR DETAIL EXPANSION] step=",
                          0) == 0) {
          saw_header = true;
          const std::string want_header =
              "[ERROR DETAIL EXPANSION] step=" + in.nav.label +
              " key=" + in.nav.key + " expanded=" +
              std::to_string(expanded.size()) +
              " detail_ids=" + join_ids(expanded);
          // fit_width truncates long headers at the
          // fixed width; compare the rendered line.
          std::string want_rendered =
              fit_width(want_header, width);
          while (!want_rendered.empty() &&
                 want_rendered.back() == ' ')
            want_rendered.pop_back();
          if (trimmed != want_rendered)
            return refuse(prefix + "DETAIL_HEADER_DISAGREE" +
                          at + ":text_line=\"" + trimmed +
                          "\":expected=\"" + want_header +
                          "\"");
        }
        if (line.rfind("  +-- ERROR DETAIL id=", 0) == 0) {
          const std::size_t id_begin = 22;
          const std::size_t id_end =
              line.find(' ', id_begin);
          if (id_end == std::string::npos)
            return refuse(prefix + "DETAIL_BLOCK_SHAPE" + at +
                          ":text_line=\"" + trimmed + "\"");
          block_ids.push_back(
              line.substr(id_begin, id_end - id_begin));
        }
      }
      if (!saw_header)
        return refuse(prefix + "DETAIL_HEADER_MISSING" + at);
    }
    if (const std::string err = check_ids(
            block_ids, expanded, "DETAIL_BLOCK", at);
        !err.empty())
      return refuse(err);
    // Detail summary lines, one per expanded row.
    if (detail_step.detail_lines.size() != expanded.size() ||
        detail_step.detail.expanded_count !=
            static_cast<std::int64_t>(expanded.size()) ||
        detail_step.detail.detail_lines !=
            detail_step.detail_lines)
      return refuse(prefix + "DETAIL_LINE_COUNT_DISAGREE" + at +
                    ":detail_lines=" +
                    std::to_string(
                        detail_step.detail_lines.size()) +
                    ":expanded_count=" +
                    std::to_string(
                        detail_step.detail.expanded_count) +
                    ":expected=" +
                    std::to_string(expanded.size()));
    for (std::size_t k = 0; k < expanded.size(); ++k) {
      const std::string want =
          "AICL_PANEL_ERROR_DETAIL id=" + expanded[k] + " ";
      if (detail_step.detail_lines[k].rfind(want, 0) != 0 ||
          detail_step.detail_lines[k].find(
              "ai_policy_widened=false") ==
              std::string::npos)
        return refuse(prefix + "DETAIL_LINE_DISAGREE" + at +
                      ":slot=" + std::to_string(k) +
                      ":expected_prefix=" + want);
    }
    if (detail_step.merged_hash !=
        advance20_detail::fnv1a(detail_step.merged_text))
      return refuse(prefix + "DETAIL_HASH_DISAGREE" + at +
                    ":declared=" +
                    advance21_detail::hex64(
                        detail_step.merged_hash));
    if (!expanded.empty()) ++detail_steps;
    detail_blocks += static_cast<std::int64_t>(expanded.size());
    max_expanded = std::max(
        max_expanded,
        static_cast<std::int64_t>(expanded.size()));
    tail.push_back("detail step=" + in.nav.label +
                   " key=" + in.nav.key +
                   " expanded=" +
                   std::to_string(expanded.size()) +
                   " detail_ids=" + join_ids(expanded) +
                   " blocks=" +
                   std::to_string(block_ids.size()));
  }
  if (detail_steps != detail.detail_steps ||
      detail_blocks != detail.detail_blocks ||
      max_expanded != detail.max_expanded)
    return refuse(prefix + "DETAIL_COUNT_DISAGREE:detail_"
                           "steps=" +
                  std::to_string(detail_steps) + "/" +
                  std::to_string(detail.detail_steps) +
                  ":detail_blocks=" +
                  std::to_string(detail_blocks) + "/" +
                  std::to_string(detail.detail_blocks) +
                  ":max_expanded=" +
                  std::to_string(max_expanded) + "/" +
                  std::to_string(detail.max_expanded));

  tail.push_back("detail_merge steps=" +
                 std::to_string(steps) +
                 " detail_steps=" +
                 std::to_string(detail_steps) +
                 " detail_blocks=" +
                 std::to_string(detail_blocks) +
                 " max_expanded=" +
                 std::to_string(max_expanded));
  tail.push_back(
      "detail_blocks_expanded_nav_one_to_one "
      "a3_online_authorized=false gui=false");
  std::string text = nav_sequence.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.nav_sequence = nav_sequence;
  out.detail = detail;
  out.step_count = steps;
  out.event_count = nav_sequence.event_count;
  out.key_steps = nav_sequence.key_steps;
  out.refusal_steps = nav_sequence.refusal_steps;
  out.focus_moves = nav_sequence.focus_moves;
  out.enter_toggles = nav_sequence.enter_toggles;
  out.detail_steps = detail_steps;
  out.detail_blocks = detail_blocks;
  out.max_expanded = max_expanded;
  out.sequence_hash = nav_sequence.sequence_hash;
  out.text = text;
  out.nav_line_count = nav_sequence.line_count;
  out.line_count = nav_sequence.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : nav_sequence.lines)
    out.lines.push_back(line);
  for (const std::string& line : detail.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_NAV_SEQUENCE_DETAIL_MERGE steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " key_steps=" + std::to_string(out.key_steps) +
      " refusal_steps=" + std::to_string(out.refusal_steps) +
      " focus_moves=" + std::to_string(out.focus_moves) +
      " enter_toggles=" + std::to_string(out.enter_toggles) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " width=" + std::to_string(cfg.width) +
      " nav_lines=" + std::to_string(out.nav_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence=detail_blocks_expanded_nav_one_to_one"
      " missing_extra_duplicate_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance37 nav
// sequence and the advance31 detail sequence from
// the same inputs (same width), then cross-check
// the error-detail expansion merge.
inline AiclNavSequenceDetailMerge
build_aicl_nav_sequence_detail_merge(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclNavSequenceDetailMergeConfig& cfg = {}) {
  const std::string prefix = "AICL_NAV_SEQUENCE_DETAIL_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    AiclNavSequenceDetailMerge out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:nav sequence detail merge "
        "never widens AiPolicy (A3 unauthorized)");
  AiclMergedTextNavSequenceConfig nav_cfg;
  nav_cfg.width = cfg.width;
  nav_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclMergedTextNavSequence nav_sequence =
      build_aicl_merged_text_nav_sequence(inputs, nav_cfg);
  if (!nav_sequence.ok())
    return refuse("NAV_SEQUENCE_REFUSED:" +
                  nav_sequence.error);
  std::vector<AiclNavDetailMergedStepInput> detail_inputs;
  detail_inputs.reserve(inputs.size());
  for (const AiclNavDetailMergedPruneStepInput& in : inputs)
    detail_inputs.push_back(in.merged);
  AiclNavDetailMergedSequenceConfig detail_cfg;
  detail_cfg.width = cfg.width;
  detail_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavDetailMergedSequence detail =
      build_aicl_nav_detail_merged_sequence(detail_inputs,
                                            detail_cfg);
  if (!detail.ok())
    return refuse("DETAIL_REFUSED:" + detail.error);
  return cross_check_aicl_nav_sequence_detail_merge(
      nav_sequence, detail, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance37 chain-tail report joined to the
// advance32 console verify rows, merged into one
// report: tailed text verbatim, console text
// verbatim, formal_assets_present=0 footer last.
struct ImportBatchChainTailConsoleMergeConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
  // Caller must assert the batch is a toy fixture,
  // never a formal asset; written into the lines.
  bool toy_fixture_not_formal = true;
};

struct ImportBatchChainTailConsoleMerge {
  std::string error;  // "" when report + console held
  ImportBatchMergedReportHashChainTail tailed;  // adv37
  ImportBatchHashChainConsole console;          // adv32
  // Tailed text verbatim + console text verbatim +
  // formal footer last, every line exactly
  // cfg.width. Empty on refusal.
  std::string text;
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t tailed_line_count = 0;
  std::int64_t console_line_count = 0;  // 8 on success
  std::int64_t segment_count = 0;       // 5 on success
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::uint64_t report_hash = 0;
  std::uint64_t merged_hash = 0;
  std::uint64_t console_hash = 0;  // FNV-1a, console text
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Row-for-row alignment first, then the merge. Any
// tampered console row, segment, tailed text or
// formal claim refuses by name with no text and no
// lines.
inline ImportBatchChainTailConsoleMerge
render_import_batch_chain_tail_console_merge(
    const ImportBatchMergedReportHashChainTail& tailed,
    const ImportBatchHashChainConsole& console,
    const ImportBatchChainTailConsoleMergeConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchChainTailConsoleMerge out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.tailed = ImportBatchMergedReportHashChainTail{};
    out.console = ImportBatchHashChainConsole{};
    out.text.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.tailed_line_count = 0;
    out.console_line_count = 0;
    out.segment_count = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.report_hash = 0;
    out.merged_hash = 0;
    out.console_hash = 0;
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_TAIL_CONSOLE_MERGE_";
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
  if (!tailed.ok())
    return refuse(prefix + "TAILED_REFUSED:" + tailed.error);
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" + console.error);
  if (tailed.formal_assets_present != 0 ||
      !tailed.toy_fixture_not_formal ||
      tailed.segment_count != 5 ||
      tailed.segments.size() != 5 || tailed.chain_hash == 0 ||
      tailed.merged.verify.segments.size() != 5)
    return refuse(prefix + "TAILED_SHAPE:segments=" +
                  std::to_string(tailed.segment_count) +
                  ":formal_assets_present=" +
                  std::to_string(tailed.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  bool_name(tailed.toy_fixture_not_formal) +
                  ":expected=5/0/true");
  if (console.formal_assets_present != 0 ||
      console.segment_count != 5 || console.rows.size() != 5 ||
      console.chain_hash != tailed.chain_hash ||
      !console.verification.ok() ||
      !console.verification.verified ||
      console.verification.chain_hash != tailed.chain_hash)
    return refuse(prefix + "CONSOLE_SHAPE:segments=" +
                  std::to_string(console.segment_count) +
                  ":rows=" + std::to_string(console.rows.size()) +
                  ":chain_hash=" +
                  advance21_detail::hex64(console.chain_hash) +
                  ":tailed_chain_hash=" +
                  advance21_detail::hex64(tailed.chain_hash) +
                  ":formal_assets_present=" +
                  std::to_string(console.formal_assets_present) +
                  ":expected=5/5/equal/0");
  // Re-verify the whole chain behind the tail.
  const ImportBatchHashChainVerification verification =
      verify_import_batch_hash_chain_segments(
          tailed.segments, tailed.chain_hash);
  if (!verification.ok() || !verification.verified ||
      verification.segment_count != 5 ||
      verification.chain_hash != tailed.chain_hash)
    return refuse(prefix + "CHAIN_VERIFY_REFUSED:" +
                  verification.error);

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  const std::vector<std::string> tailed_lines =
      advance26_detail::split_fixed_lines(tailed.text);
  if (static_cast<std::int64_t>(tailed_lines.size()) !=
          tailed.line_count ||
      tailed_lines.empty())
    return refuse(prefix + "TAILED_LINE_COUNT:lines=" +
                  std::to_string(tailed_lines.size()) + "/" +
                  std::to_string(tailed.line_count));
  for (const std::string& line : tailed_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "TAILED_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  if (trim_right(tailed_lines.back()) != tailed.tail_line ||
      tailed.tail_line.find("chain_tail segments=5") != 0 ||
      tailed.tail_line.find("formal_assets_present=0") ==
          std::string::npos)
    return refuse(prefix + "CHAIN_TAIL_LINE_MISMATCH:expected="
                           "\"" +
                  tailed.tail_line + "\":handed_last_line=\"" +
                  trim_right(tailed_lines.back()) + "\"");
  if (tailed.hash != advance20_detail::fnv1a(tailed.text))
    return refuse(prefix + "TAILED_HASH_DISAGREE:declared=" +
                  advance21_detail::hex64(tailed.hash) +
                  ":recomputed=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(tailed.text)));

  const std::vector<std::string> console_lines =
      advance26_detail::split_fixed_lines(console.text);
  if (console_lines.size() != 8)
    return refuse(prefix + "CONSOLE_LINE_COUNT:lines=" +
                  std::to_string(console_lines.size()) +
                  ":expected=8 (header,columns,5 rows,"
                  "footer)");
  for (const std::string& line : console_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "CONSOLE_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  if (console.hash != advance20_detail::fnv1a(console.text))
    return refuse(prefix + "CONSOLE_HASH_DISAGREE:declared=" +
                  advance21_detail::hex64(console.hash) +
                  ":recomputed=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(console.text)));
  const std::string header = trim_right(console_lines[0]);
  const std::string columns = trim_right(console_lines[1]);
  const std::string console_footer =
      trim_right(console_lines.back());
  // fit_width truncates the long console footer at
  // the fixed width; compare the rendered lines.
  auto rendered = [&width, &trim_right](
                      const std::string& line) {
    return trim_right(fit_width(line, width));
  };
  if (header != rendered("[HASH CHAIN CONSOLE VERIFY] "
                         "segments=5 workers=1,4 "
                         "live_order_excluded=true "
                         "formal_assets_present=0") ||
      columns.find("IDX") != 0 ||
      columns.find("SEGMENT") == std::string::npos ||
      columns.find("PREV_HASH") == std::string::npos ||
      columns.find("HASH") == std::string::npos ||
      console_footer !=
          rendered("chain_verified=true segments=5 "
                   "chain_hash=" +
                   advance21_detail::hex64(tailed.chain_hash) +
                   " formal_assets_present=0 "
                   "real_gpu=NOT_VERIFIED"))
    return refuse(prefix + "CONSOLE_FRAME_DRIFT:header=\"" +
                  header + "\":footer=\"" + console_footer +
                  "\"");
  // Row-for-row alignment: console row i, chain
  // segment i and merged verify row i must agree on
  // index/name/prev/hash/link/payload bytes, and
  // the console text must carry the rows verbatim.
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg =
        tailed.segments[i];
    const ImportBatchMergedReportChainSegmentRow& row =
        tailed.merged.verify.segments[i];
    const std::string& console_row = console.rows[i];
    if (console_lines[2 + i] != console_row)
      return refuse(prefix + "CONSOLE_ROW_TEXT_DISAGREE:"
                             "segment=" +
                    std::to_string(i) + ":name=" + seg.name);
    const std::string want_row = fit_width(
        fit_width(std::to_string(i), 3) + " " +
            fit_width(seg.name, 22) + " " +
            advance21_detail::hex64(seg.prev_hash) + " " +
            advance21_detail::hex64(seg.hash) + " OK   " +
            "payload_bytes=" +
            std::to_string(seg.payload.size()) + " \"" +
            seg.payload + "\"",
        width);
    if (console_row != want_row)
      return refuse(prefix + "CONSOLE_ROW_DISAGREE:segment=" +
                    std::to_string(i) + ":name=" + seg.name +
                    ":row=\"" + trim_right(console_row) +
                    "\":expected=\"" + trim_right(want_row) +
                    "\"");
    if (row.index != static_cast<std::int64_t>(i) ||
        row.name != seg.name || row.prev_hash != seg.prev_hash ||
        row.hash != seg.hash || !row.link_ok ||
        !row.console_row_ok ||
        row.payload_bytes !=
            static_cast<std::int64_t>(seg.payload.size()))
      return refuse(prefix + "VERIFY_ROW_DISAGREE:segment=" +
                    std::to_string(i) + ":name=" + seg.name +
                    ":row=" + row.name + ":link_ok=" +
                    bool_name(row.link_ok) +
                    ":console_row_ok=" +
                    bool_name(row.console_row_ok));
  }

  const std::string footer_line =
      "console_merge rows=5 toy_fixture_not_formal=true "
      "formal_assets_present=0";
  if (footer_line.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                  footer_line + "\":width=" +
                  std::to_string(cfg.width));
  std::string text = tailed.text;
  text += console.text;
  text += fit_width(footer_line, width);
  text += '\n';

  out.tailed = tailed;
  out.console = console;
  out.text = text;
  out.footer_line = footer_line;
  out.tailed_line_count = tailed.line_count;
  out.console_line_count =
      static_cast<std::int64_t>(console_lines.size());
  out.line_count = tailed.line_count + out.console_line_count +
                   1;
  out.segment_count = 5;
  out.chain_hash = tailed.chain_hash;
  out.deterministic_hash = tailed.deterministic_hash;
  out.report_hash = tailed.report_hash;
  out.merged_hash = tailed.merged_hash;
  out.console_hash = console.hash;
  out.deterministic_verdict = tailed.deterministic_verdict;
  out.per_run_hashes_equal = tailed.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : tailed.lines)
    out.lines.push_back(line);
  for (const std::string& line : console.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_CHAIN_TAIL_CONSOLE_MERGE segments=5"
      " segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer console_rows=5 rows_aligned=true"
      " width=" +
      std::to_string(cfg.width) +
      " tailed_lines=" + std::to_string(out.tailed_line_count) +
      " console_lines=" +
      std::to_string(out.console_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " chain_hash_reverified=true"
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " report_hash=" + advance21_detail::hex64(out.report_hash) +
      " merged_hash=" + advance21_detail::hex64(out.merged_hash) +
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " tail_line=\"" + tailed.tail_line +
      "\" footer_line=\"" + footer_line +
      "\" footer_last=true"
      " deterministic_verdict=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Verify one handed-in merged text against the
// tailed report + console: re-render the expected
// text and compare byte for byte. A forged console
// row or footer (or any other byte) refuses by
// name with no text.
inline ImportBatchChainTailConsoleMerge
verify_import_batch_chain_tail_console_merge_text(
    const ImportBatchMergedReportHashChainTail& tailed,
    const ImportBatchHashChainConsole& console,
    const std::string& handed_text,
    const ImportBatchChainTailConsoleMergeConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_TAIL_CONSOLE_MERGE_";
  ImportBatchChainTailConsoleMerge expected =
      render_import_batch_chain_tail_console_merge(
          tailed, console, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchChainTailConsoleMerge out;
    out.error = prefix + error;
    return out;
  };
  if (handed_text.empty())
    return refuse("TEXT_EMPTY:handed merged text is empty");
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

// Reports overload: build the advance37 tailed
// report and the advance32 console from the same
// workers={1,4} reports, then merge. Any other
// worker set refuses by name with no text.
inline ImportBatchChainTailConsoleMerge
render_import_batch_chain_tail_console_merge(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchChainTailConsoleMergeConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CHAIN_TAIL_CONSOLE_MERGE_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchChainTailConsoleMerge out;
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
  ImportBatchMergedReportHashChainTailConfig tail_cfg;
  tail_cfg.width = cfg.width;
  tail_cfg.formal_assets_present = cfg.formal_assets_present;
  tail_cfg.toy_fixture_not_formal = cfg.toy_fixture_not_formal;
  const ImportBatchMergedReportHashChainTail tailed =
      render_import_batch_merged_report_hash_chain_tail(
          reports, worker_counts, tail_cfg);
  if (!tailed.ok()) return refuse("TAILED_REFUSED:" + tailed.error);
  ImportBatchHashChainConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  console_cfg.formal_assets_present =
      cfg.formal_assets_present;
  const ImportBatchHashChainConsole console =
      render_import_batch_hash_chain_console(
          tailed.segments, tailed.chain_hash, console_cfg);
  if (!console.ok())
    return refuse("CONSOLE_REFUSED:" + console.error);
  return render_import_batch_chain_tail_console_merge(
      tailed, console, cfg);
}

}  // namespace wf::milestone
