// Shuttleforge M8-M11 advance, thirty-ninth cut
// (2026-12-26, based on advance38). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, third round,
//      beach class -- run_vbv_rotate3_beach_encode()
//      is the advance29 rotation at index 10
//      (beach_v17 again, third round of the four
//      classes synthetic_static / camera_motion /
//      beach_v17 / camera_fresh_rerender, after
//      advance38's index 9 camera_motion) with the
//      peak-fallback profile pinned to default_2m
//      (bitrate 2000000, maxrate 2400000, bufsize
//      600000): the VBV bound 3000000 equals the
//      3000000 window cap, so guarantees_window_cap
//      is true, written out explicitly and dual-
//      checked against both the bound and the dry
//      category summary (advance29); guarantees=
//      false, the tight profile or any other profile
//      refuses by name. Frame source is synthetic +
//      derived pan-crop, disclosed verbatim: never a
//      fresh per-frame re-render, never an original
//      capture, never the original beach_v17 frames;
//      capture / fresh claims and an undisclosed
//      source refuse by name. real_encode is
//      explicit as in advance29-38 (true requires
//      ffmpeg+libx264, false requires
//      observation_replay, either impersonation
//      refuses by name; the demo runs the real
//      ffmpeg encode over derived pan-crop frames,
//      the unit test replays an observation and says
//      so, real_encode=false). held = measured worst
//      sliding-1s window <= cap && PSNR >= floor; a
//      measured miss is a held=false verdict, not a
//      refusal. Legacy red 3031632 stays retained
//      held=false on every result, refusals
//      included. Hardware encode / real GPU
//      NOT_VERIFIED.
//
//  M10+: advance38 sixteen-stage batch export index
//      joined to an audit export cross-check --
//      run_av_offset_svg_batch_multi3_audit_export_
//      cross() runs the advance38 chain (sixteen
//      stages), exports the audit_multi(3) JSON to
//      its own directory (audit_export, read back
//      from disk), then crosses audit export x
//      index/entries (audit_index_entries_cross_
//      check): handed audit bytes byte-equal to the
//      chain audit, handed index bytes byte-equal
//      to the batch index, handed entries field by
//      field against the batch entries, and the
//      advance35 artifacts cross-check over the raw
//      audit JSON x index JSON x entries with no
//      struct trusted for the JSON side (identity /
//      hash / bytes / peak, exactly three mismatched
//      localized documents, counts / verify_hash /
//      total_bytes agreement). Eighteen stages
//      total. Any forged audit/index/entry refuses
//      by name with no lines, no stages and no JSON
//      (no half product); the one-call run removes
//      the audit file it just wrote if the cross-
//      check refuses. Pure file/data; real vsync /
//      GPU / audio NOT_VERIFIED.
//
//  AICL+: advance38 error-detail merge joined to
//      the advance34 event-stream text --
//      build_aicl_detail_merge_event_text() builds
//      the advance38 detail merge and the advance34
//      event merge text sequence from the same step
//      inputs, then cross-checks them one-to-one:
//      step/event counts and every event (sequence /
//      step / kind / id / verbatim text / sources)
//      in the event-stream text against the events
//      carried inside the detail merge's nav
//      sequence, per-step event rows against the
//      detail steps (label/key, expanded detail ids
//      unchanged), and the event-stream text lines
//      themselves (header, per-step blocks,
//      sequence_hash scope, a3 footer). The output
//      text is the advance38 text verbatim plus one
//      event line per event, an event summary and
//      an a3_online_authorized=false footer last.
//      Missing / extra / duplicate / forged events
//      refuse by name with no text. AiPolicy is
//      never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo: online_
//      allowed=false, authorize=AiOnlineDenied),
//      not done, no GUI.
//
//  M11+: advance38 merged verify text joined to
//      the five-segment hash chain, full-segment
//      re-verification -- render_import_batch_
//      console_merge_chain_full() takes the
//      advance38 console merge (tailed + console +
//      formal footer) plus the five chain segments,
//      re-verifies every segment (name/order, prev
//      linkage, payload, recomputed hash, final
//      hash == chain_hash) through the advance31
//      verifier, crosses each segment against the
//      console rows and the merged verify rows
//      inside the advance38 text, then appends one
//      chain-full line per segment and a
//      formal_assets_present=0 footer as the last
//      line (toy fixture, not formal, written out).
//      Tampering any segment, row or footer refuses
//      by name with no text; the verify overload
//      additionally cross-checks a handed-in text
//      byte for byte. The reports overload builds
//      the advance38 merge from the same
//      workers={1,4} reports (the demo produces
//      them with the real std::thread pool, twice,
//      and asserts the merged text and hash are
//      identical across rounds, formal=0). Pure
//      text over caller reports; real GPU
//      NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance38.h"

namespace wf::milestone {

// beach_v17 class, default_2m peak fallback pinned,
// guarantees=true (bound 3000000 == cap 3000000).
inline constexpr std::int64_t
    kVbvRotate3BeachBitrateBps = 2'000'000;
inline constexpr std::int64_t
    kVbvRotate3BeachMaxrateBps = 2'400'000;
inline constexpr std::int64_t
    kVbvRotate3BeachBufsizeBits = 600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotate3BeachBoundBps =
    kVbvRotate3BeachMaxrateBps +
    kVbvRotate3BeachBufsizeBits;
inline constexpr const char* kVbvRotate3BeachProfile =
    "default_2m";
inline constexpr const char*
    kVbvRotate3BeachNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate3BeachNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate3BeachEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 10
  std::string profile_name = kVbvRotate3BeachProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always true on a judged result: bound == cap.
  // False only on refusal (no verdict at all).
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate3BeachBoundBps;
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
// rotation index 10 (third round) and default_2m
// (peak fallback). Profile/guarantees/disclosure/
// replay shape refuses by name here; everything
// else (dry batch, category, encoder honesty,
// guarantees dual check against bound AND dry
// summary, held verdict) is the advance29 layer at
// rotation index 10, wrapped by name.
inline VbvRotate3BeachEncode
run_vbv_rotate3_beach_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate3BeachEncode out;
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
  const std::string prefix = "M9_ROTATE3_BEACH_ENCODE_";
  if (vbv_rotate_category(6) != "beach_v17")
    return refuse(prefix + "ROTATION_DRIFT:index=10:selected=" +
                  vbv_rotate_category(6) +
                  ":expected=beach_v17");
  if (obs.category != "beach_v17")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=10:selected=beach_v17"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate3BeachBitrateBps ||
      obs.maxrate_bps != kVbvRotate3BeachMaxrateBps ||
      obs.bufsize_bits != kVbvRotate3BeachBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate3BeachProfile) +
                  ":peak_fallback=true"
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
                           "category=beach_v17"
                           ":profile=default_2m"
                           ":peak_fallback=true"
                           ":vbv_bound_bps=3000000"
                           ":window_cap_bps=3000000"
                           ":bound_equals_cap=true"
                           ":guarantees_window_cap=true"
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
  // not_original_capture + not_fresh token, never a
  // capture claim, never a fresh-rerender claim.
  // Impersonation (capture/fresh claim) is named
  // before a merely missing token. The negated
  // tokens themselves are not claims.
  const std::string& src = obs.frame_source;
  const bool has_not_capture =
      src.find(kVbvRotate3BeachNotCaptureToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate3BeachNotFreshToken) !=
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
      !has_not_capture || !has_not_fresh)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  src +
                  ":must carry synthetic+derived+" +
                  kVbvRotate3BeachNotCaptureToken + "+" +
                  kVbvRotate3BeachNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 10, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "beach_v17" ||
      rotate.rotation_index != 10 ||
      rotate.vbv_bound_bps != kVbvRotate3BeachBoundBps ||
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
      "M9_ROTATE3_BEACH_ENCODE rotation_index=10"
      " rotation_round=3"
      " selected_category=beach_v17"
      " profile=default_2m peak_fallback=true frame_source=" +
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
  h = hash_mix(h, 10u);  // rotation_index, third round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance38 sixteen-stage batch export index joined
// to an audit export cross-check: audit export read
// back from disk, then audit x index/entries crossed
// from the raw bytes (eighteen stages total).
struct AvOffsetSvgBatchMulti3AuditExportCross {
  std::string error;  // "" when chain + audit held
  AvOffsetSvgBatchMulti3BatchExportIndex base;  // adv38
  AvOffsetSvgBatchMulti3AuditCrossCheck cross;  // adv35
  // Audit export JSON bytes, cross-checked. Empty
  // on refusal, never partial.
  std::string audit_json;
  std::string index_json;  // empty on refusal
  // Pinned eighteen-stage reporting list on success
  // (the advance38 sixteen, then audit_export,
  // audit_index_entries_cross_check). Empty on
  // refusal.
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
  std::uint64_t verify_hash = 0;  // == clean hash
  std::uint64_t audit_hash = 0;   // FNV-1a over audit
  std::uint64_t index_hash = 0;   // FNV-1a over index
  std::uint64_t batch_hash = 0;   // batch export hash
  std::string tamper_error;       // as in audit JSON
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Pinned stage list for this layer (eighteen): the
// advance38 sixteen stages, then the audit export
// and the audit x index/entries cross-check.
inline const std::vector<std::string>&
av_offset_svg_batch_multi3_audit_export_cross_stages() {
  static const std::vector<std::string> kStages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check_artifacts",
      "reverify",      "audit_json_export",
      "audit_json_cross_check", "batch_export",
      "batch_index_json", "batch_index_cross_check",
      "audit_export",  "audit_index_entries_cross_check"};
  return kStages;
}

// Held advance38 result + handed-in audit JSON,
// index JSON and entries -> byte equality against
// the chain/batch, entry-by-entry agreement, then
// the advance35 raw-artifacts cross-check. Any
// forged audit/index/entry refuses by name with no
// lines, no stages and no JSON (no half product);
// disk is never touched here.
inline AvOffsetSvgBatchMulti3AuditExportCross
cross_check_av_offset_svg_batch_multi3_audit_export_cross(
    AvOffsetSvgBatchMulti3BatchExportIndex base,
    const std::string& audit_json,
    const std::string& index_json,
    const std::vector<AvOffsetSvgBatchEntry>& entries) {
  using namespace advance17_detail;
  using advance20_detail::fmt_fixed;
  AvOffsetSvgBatchMulti3AuditExportCross out;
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
      "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BATCH_EXPORT_INDEX_REFUSED:" +
                  out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages !=
          av_offset_svg_batch_multi3_batch_export_index_stages() ||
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
                  ":expected=16 stages,documents>=4,"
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
  if (audit_json != out.base.full.json)
    return refuse(prefix + "AUDIT_BYTES_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(audit_json.size()) +
                  ":chain_audit_bytes=" +
                  std::to_string(out.base.full.json.size()) +
                  ":first_diff_offset=" +
                  std::to_string(
                      first_diff(audit_json, out.base.full.json)));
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
    const AvOffsetSvgBatchEntry& c = out.base.batch.entries[i];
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
  // Raw artifacts cross-check (advance35): audit
  // JSON x index JSON x entries, no struct trusted
  // for the JSON side.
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
      av_offset_svg_batch_multi3_audit_export_cross_stages();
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
        "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS_STAGE "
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
      "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
      " stage_list=export,index,verify_clean,tamper_x3,"
      "verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check,"
      "batch_export,batch_index_json,"
      "batch_index_cross_check,audit_export,"
      "audit_index_entries_cross_check"
      " document_ids=" +
      document_ids +
      " audit_schema=" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      " audit_bytes=" + std::to_string(out.audit_json.size()) +
      " audit_bytes_equal_chain=true"
      " index_schema=" +
      std::string(kAvOffsetSvgBatchIndexSchema) +
      " index_bytes=" + std::to_string(out.index_json.size()) +
      " index_bytes_equal_batch=true"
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

// Full chain in one call: advance38 sixteen stages
// (chain_dir + batch_dir), then the audit export
// into audit_dir/audit.json (never clobbering an
// existing file), read back from disk and crossed
// against the batch index/entries. Any refusal
// leaves no lines/stages/JSON; the audit file
// written by this call is removed if the cross-
// check refuses (no half product on disk either).
inline AvOffsetSvgBatchMulti3AuditExportCross
run_av_offset_svg_batch_multi3_audit_export_cross(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& chain_dir,
    const std::filesystem::path& batch_dir,
    const std::filesystem::path& audit_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_AUDIT_EXPORT_CROSS_";
  AvOffsetSvgBatchMulti3BatchExportIndex base =
      run_av_offset_svg_batch_multi3_batch_export_index(
          items, chain_dir, batch_dir, cfg);
  if (!base.ok()) {
    AvOffsetSvgBatchMulti3AuditExportCross out;
    out.error = prefix + "BATCH_EXPORT_INDEX_REFUSED:" +
                base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path audit_path =
      audit_dir / "audit.json";
  std::error_code ec;
  if (std::filesystem::exists(audit_path, ec)) {
    AvOffsetSvgBatchMulti3AuditExportCross out;
    out.error = prefix + "AUDIT_EXPORT_TARGET_EXISTS:path=" +
                audit_path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(audit_dir, ec);
  {
    std::ofstream out_file(audit_path,
                           std::ios::binary | std::ios::trunc);
    if (out_file) out_file << base.full.json;
    if (!out_file) {
      std::filesystem::remove(audit_path, ec);
      AvOffsetSvgBatchMulti3AuditExportCross out;
      out.error = prefix + "AUDIT_EXPORT_WRITE_FAILED:path=" +
                  audit_path.string();
      out.base = std::move(base);
      return out;
    }
  }
  std::string audit_on_disk;
  {
    std::ifstream in(audit_path, std::ios::binary);
    if (in)
      audit_on_disk.assign(
          std::istreambuf_iterator<char>(in),
          std::istreambuf_iterator<char>());
    if (!in || audit_on_disk.empty()) {
      std::filesystem::remove(audit_path, ec);
      AvOffsetSvgBatchMulti3AuditExportCross out;
      out.error = prefix + "AUDIT_READ_FAILED:path=" +
                  audit_path.string();
      out.base = std::move(base);
      return out;
    }
  }
  const std::string index_json = base.index_json;
  const std::vector<AvOffsetSvgBatchEntry> entries =
      base.batch.entries;
  AvOffsetSvgBatchMulti3AuditExportCross out =
      cross_check_av_offset_svg_batch_multi3_audit_export_cross(
          std::move(base), audit_on_disk, index_json, entries);
  if (!out.ok()) std::filesystem::remove(audit_path, ec);
  return out;
}

// ============================ AICL+ =========================
// Advance38 error-detail merge joined to the
// advance34 event-stream text: events in the text
// correspond one-to-one with the detail merge's
// nav/cross rows and the caller expected events,
// event tail lines appended, a3 footer last.
struct AiclDetailMergeEventTextConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclDetailMergeEventText {
  std::string error;  // "" when detail and events agree
  AiclNavSequenceDetailMerge detail_merge;  // advance38
  AiclEventMergeTextSequence event_text;    // advance34
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t detail_steps = 0;
  std::int64_t detail_blocks = 0;
  std::int64_t max_expanded = 0;
  std::int64_t deduped_events = 0;
  std::int64_t detail_only_events = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::uint64_t sequence_hash = 0;
  // Advance38 text verbatim + one event line per
  // event + event summary + a3 footer last, every
  // line exactly cfg.width. Empty on refusal (no
  // partial result).
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t detail_line_count = 0;
  std::int64_t event_line_count = 0;  // advance34 lines
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Cross-check one held advance38 detail merge
// against one held advance34 event-stream text over
// the same step inputs. Any missing / extra /
// duplicate / forged event, text line or count
// refuses by name with no text and no lines.
inline AiclDetailMergeEventText
cross_check_aicl_detail_merge_event_text(
    const AiclNavSequenceDetailMerge& detail_merge,
    const AiclEventMergeTextSequence& event_text,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailMergeEventTextConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclDetailMergeEventText out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.detail_merge = AiclNavSequenceDetailMerge{};
    out.event_text = AiclEventMergeTextSequence{};
    out.step_count = 0;
    out.event_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.deduped_events = 0;
    out.detail_only_events = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.sequence_hash = 0;
    out.text.clear();
    out.line_count = 0;
    out.detail_line_count = 0;
    out.event_line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_DETAIL_MERGE_EVENT_TEXT_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:detail merge event "
                  "text never widens AiPolicy (A3 "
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
  if (!detail_merge.ok())
    return refuse(prefix + "DETAIL_MERGE_REFUSED:" +
                  detail_merge.error);
  if (!event_text.ok())
    return refuse(prefix + "EVENT_TEXT_REFUSED:" +
                  event_text.error);
  if (detail_merge.ai_policy_widened ||
      detail_merge.a3_online_authorized ||
      event_text.ai_policy_widened ||
      event_text.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const std::int64_t steps =
      static_cast<std::int64_t>(inputs.size());
  const std::vector<AiclDetailDiffMergedEvent>& events =
      event_text.merge.events;
  if (steps < 2 || detail_merge.step_count != steps ||
      event_text.step_count != steps ||
      static_cast<std::int64_t>(event_text.steps.size()) !=
          steps ||
      detail_merge.event_count != event_text.event_count ||
      static_cast<std::int64_t>(events.size()) !=
          event_text.event_count ||
      detail_merge.sequence_hash != event_text.sequence_hash)
    return refuse(prefix + "COUNT_DISAGREE:inputs=" +
                  std::to_string(steps) +
                  ":detail_steps=" +
                  std::to_string(detail_merge.step_count) +
                  ":event_steps=" +
                  std::to_string(event_text.step_count) +
                  ":detail_events=" +
                  std::to_string(detail_merge.event_count) +
                  ":text_events=" +
                  std::to_string(event_text.event_count) +
                  ":sequence_hash_equal=" +
                  advance20_detail::bool_name(
                      detail_merge.sequence_hash ==
                      event_text.sequence_hash));
  const AiclCrossEventTextMerge& merged =
      detail_merge.nav_sequence.merged;
  if (merged.event_count != event_text.event_count ||
      merged.deduped_events != event_text.deduped_events ||
      merged.detail_only_events !=
          event_text.detail_only_events ||
      merged.expand_events != event_text.expand_events ||
      merged.collapse_events != event_text.collapse_events ||
      merged.prune_events != event_text.prune_events ||
      merged.cross.steps.size() != inputs.size())
    return refuse(prefix + "EVENT_KIND_COUNT_DISAGREE:"
                           "deduped=" +
                  std::to_string(event_text.deduped_events) +
                  "/" + std::to_string(merged.deduped_events) +
                  ":detail_only=" +
                  std::to_string(event_text.detail_only_events) +
                  "/" +
                  std::to_string(merged.detail_only_events) +
                  ":expand=" +
                  std::to_string(event_text.expand_events) +
                  "/" + std::to_string(merged.expand_events) +
                  ":collapse=" +
                  std::to_string(event_text.collapse_events) +
                  "/" + std::to_string(merged.collapse_events) +
                  ":prune=" +
                  std::to_string(event_text.prune_events) +
                  "/" + std::to_string(merged.prune_events));

  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  // Event-stream text itself: header, [STEP] blocks,
  // provenance + verbatim pairs extracted in text
  // order, sequence_hash line, a3 footer last.
  const std::vector<std::string> text_lines =
      advance26_detail::split_fixed_lines(event_text.text);
  if (static_cast<std::int64_t>(text_lines.size()) !=
          event_text.line_count ||
      text_lines.size() < 3)
    return refuse(prefix + "EVENT_TEXT_LINE_COUNT:lines=" +
                  std::to_string(text_lines.size()) + "/" +
                  std::to_string(event_text.line_count));
  for (const std::string& line : text_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "EVENT_TEXT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
  const std::string want_header =
      "[EVENT MERGE TEXT SEQUENCE] steps=" +
      std::to_string(steps) +
      " events=" + std::to_string(events.size()) +
      " deduped=" + std::to_string(event_text.deduped_events) +
      " detail_only=" +
      std::to_string(event_text.detail_only_events) +
      " a3_online_authorized=false";
  if (trim_right(text_lines.front()) !=
      trim_right(fit_width(want_header, width)))
    return refuse(prefix + "EVENT_TEXT_HEADER_DISAGREE:\""
                           "handed=\"" +
                  trim_right(text_lines.front()) +
                  "\":expected=\"" + want_header + "\"");
  if (trim_right(text_lines.back()).find(
          "a3_online_authorized=false") != 0)
    return refuse(prefix + "EVENT_TEXT_FOOTER_DISAGREE:"
                           "handed_last_line=\"" +
                  trim_right(text_lines.back()) + "\"");
  std::vector<std::string> text_provenance;
  std::vector<std::string> text_verbatim;
  std::int64_t step_headers = 0;
  for (const std::string& line : text_lines) {
    const std::string trimmed = trim_right(line);
    if (trimmed.rfind("[STEP ", 0) == 0) ++step_headers;
    if (trimmed.rfind("  seq=", 0) == 0)
      text_provenance.push_back(trimmed);
    if (trimmed.rfind("    event=", 0) == 0)
      text_verbatim.push_back(trimmed.substr(10));
  }
  if (step_headers != steps ||
      text_provenance.size() != events.size() ||
      text_verbatim.size() != events.size())
    return refuse(prefix + "EVENT_TEXT_CORRESPONDENCE:"
                           "step_headers=" +
                  std::to_string(step_headers) +
                  ":provenance_lines=" +
                  std::to_string(text_provenance.size()) +
                  ":verbatim_lines=" +
                  std::to_string(text_verbatim.size()) +
                  ":expected=" + std::to_string(steps) + "/" +
                  std::to_string(events.size()) + "/" +
                  std::to_string(events.size()));

  // Per-event and per-step one-to-one correspondence
  // against the detail merge cross rows, the detail
  // steps and the caller expected events.
  std::set<std::string> seen_events;
  std::vector<std::string> tail;
  std::size_t cursor = 0;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedStepInput& in = inputs[i].merged;
    const AiclTextSequenceDiffStepRow& row =
        merged.cross.steps[i];
    const std::string at = ":step=" + in.nav.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + in.nav.key;
    if (row.step_index != static_cast<std::int64_t>(i) ||
        row.label != in.nav.label || row.key != in.nav.key ||
        detail_merge.detail.steps[i].label != in.nav.label ||
        detail_merge.detail.steps[i].detail_ids !=
            in.expected_detail_ids ||
        event_text.steps[i].label != in.nav.label ||
        event_text.steps[i].key != in.nav.key)
      return refuse(prefix + "STEP_IDENTITY_DISAGREE" + at +
                    ":cross=" + row.label + "/" + row.key +
                    ":detail=" +
                    detail_merge.detail.steps[i].label +
                    ":event_text=" + event_text.steps[i].label +
                    "/" + event_text.steps[i].key);
    std::vector<std::string> step_verbatim;
    std::int64_t expand = 0, collapse = 0, prune = 0;
    std::int64_t deduped = 0, detail_only = 0;
    while (cursor < events.size() &&
           events[cursor].step_index ==
               static_cast<std::int64_t>(i)) {
      const AiclDetailDiffMergedEvent& e = events[cursor];
      const std::string eat =
          at + ":seq=" + std::to_string(e.sequence);
      // Same verbatim text on a later step is a real
      // re-expand, not a duplicate; duplicate means
      // the same event twice on one step.
      if (!seen_events
               .insert(std::to_string(e.step_index) + ":" +
                       e.event)
               .second)
        return refuse(prefix + "EVENT_DUPLICATE" + eat +
                      ":event=" + e.event);
      if (e.sequence != static_cast<std::int64_t>(cursor) + 1 ||
          e.step_label != in.nav.label || e.key != in.nav.key ||
          aicl_event_merge_marker(e.kind).empty() ||
          e.event.find(e.id) == std::string::npos ||
          (e.sources != "both" &&
           e.sources != "detail_transition"))
        return refuse(prefix + "EVENT_SHAPE_DISAGREE" + eat +
                      ":kind=" + e.kind + ":id=" + e.id +
                      ":event=" + e.event +
                      ":sources=" + e.sources);
      const std::string want_provenance =
          "  seq=" + std::to_string(e.sequence) +
          " step_index=" + std::to_string(e.step_index) +
          " kind=" + e.kind +
          " marker=" + aicl_event_merge_marker(e.kind) +
          " sources=" + e.sources;
      if (text_provenance[cursor] !=
              trim_right(fit_width(want_provenance, width)) ||
          text_verbatim[cursor] != e.event)
        return refuse(prefix + "EVENT_TEXT_DISAGREE" + eat +
                      ":text_event=" + text_verbatim[cursor] +
                      ":expected=" + e.event);
      if (e.kind == "ENTER_EXPAND") ++expand;
      if (e.kind == "ENTER_COLLAPSE") ++collapse;
      if (e.kind == "ENTER_TOGGLE_PRUNED") ++prune;
      if (e.sources == "both")
        ++deduped;
      else
        ++detail_only;
      step_verbatim.push_back(e.event);
      tail.push_back("event seq=" + std::to_string(e.sequence) +
                     " step=" + e.step_label +
                     " kind=" + e.kind + " id=" + e.id +
                     " sources=" + e.sources);
      ++cursor;
    }
    if (step_verbatim != inputs[i].expected_events)
      return refuse(prefix + "EXPECTED_EVENTS_DISAGREE" + at +
                    ":events=" +
                    std::to_string(step_verbatim.size()) +
                    ":expected=" +
                    std::to_string(inputs[i].expected_events.size()) +
                    ":first=" +
                    (step_verbatim.empty()
                         ? std::string("none")
                         : step_verbatim.front()) +
                    ":expected_first=" +
                    (inputs[i].expected_events.empty()
                         ? std::string("none")
                         : inputs[i].expected_events.front()));
    const std::int64_t first_seq =
        step_verbatim.empty()
            ? -1
            : events[cursor - step_verbatim.size()].sequence;
    const std::int64_t last_seq =
        step_verbatim.empty() ? -1 : events[cursor - 1].sequence;
    if (row.text_events !=
            static_cast<std::int64_t>(step_verbatim.size()) ||
        row.expand_events != expand ||
        row.collapse_events != collapse ||
        row.prune_events != prune ||
        row.deduped_events != deduped ||
        row.detail_only_events != detail_only ||
        row.first_sequence != first_seq ||
        row.last_sequence != last_seq ||
        event_text.steps[i].event_count !=
            static_cast<std::int64_t>(step_verbatim.size()) ||
        event_text.steps[i].first_sequence != first_seq ||
        event_text.steps[i].last_sequence != last_seq)
      return refuse(prefix + "STEP_EVENT_COUNT_DISAGREE" + at +
                    ":text_events=" +
                    std::to_string(row.text_events) + "/" +
                    std::to_string(step_verbatim.size()) +
                    ":expand=" + std::to_string(row.expand_events) +
                    "/" + std::to_string(expand) +
                    ":collapse=" +
                    std::to_string(row.collapse_events) + "/" +
                    std::to_string(collapse) +
                    ":prune=" + std::to_string(row.prune_events) +
                    "/" + std::to_string(prune));
  }
  if (event_text.hash !=
      advance20_detail::fnv1a(event_text.text))
    return refuse(prefix + "EVENT_TEXT_HASH_DISAGREE:declared=" +
                  advance21_detail::hex64(event_text.hash));
  if (cursor != events.size())
    return refuse(prefix + "EVENT_STEP_UNRENDERED:rendered=" +
                  std::to_string(cursor) +
                  ":events=" + std::to_string(events.size()));

  tail.push_back("event_merge steps=" + std::to_string(steps) +
                 " events=" + std::to_string(events.size()) +
                 " deduped=" +
                 std::to_string(event_text.deduped_events) +
                 " detail_only=" +
                 std::to_string(event_text.detail_only_events));
  tail.push_back(
      "detail_merge_event_text_one_to_one "
      "a3_online_authorized=false gui=false");
  std::string text = detail_merge.text;
  for (const std::string& line : tail) {
    if (line.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                    line + "\":width=" +
                    std::to_string(cfg.width));
    text += fit_width(line, width);
    text += '\n';
  }

  out.detail_merge = detail_merge;
  out.event_text = event_text;
  out.step_count = steps;
  out.event_count = event_text.event_count;
  out.detail_steps = detail_merge.detail_steps;
  out.detail_blocks = detail_merge.detail_blocks;
  out.max_expanded = detail_merge.max_expanded;
  out.deduped_events = event_text.deduped_events;
  out.detail_only_events = event_text.detail_only_events;
  out.expand_events = event_text.expand_events;
  out.collapse_events = event_text.collapse_events;
  out.prune_events = event_text.prune_events;
  out.sequence_hash = event_text.sequence_hash;
  out.text = text;
  out.detail_line_count = detail_merge.line_count;
  out.event_line_count = event_text.line_count;
  out.line_count = detail_merge.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : detail_merge.lines)
    out.lines.push_back(line);
  for (const std::string& line : event_text.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "AICL_DETAIL_MERGE_EVENT_TEXT steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " deduped_events=" + std::to_string(out.deduped_events) +
      " detail_only_events=" +
      std::to_string(out.detail_only_events) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" + std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " width=" + std::to_string(cfg.width) +
      " detail_lines=" + std::to_string(out.detail_line_count) +
      " event_text_lines=" +
      std::to_string(out.event_line_count) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " correspondence=detail_merge_event_text_one_to_one"
      " missing_extra_duplicate_refused=true"
      " ai_policy_widened=false"
      " a3_online_authorized=false gui=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance38 detail merge
// and the advance34 event-stream text from the same
// inputs (same width), then cross-check them.
inline AiclDetailMergeEventText
build_aicl_detail_merge_event_text(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclDetailMergeEventTextConfig& cfg = {}) {
  const std::string prefix = "AICL_DETAIL_MERGE_EVENT_TEXT_";
  auto refuse = [&prefix](const std::string& error) {
    AiclDetailMergeEventText out;
    out.error = prefix + error;
    return out;
  };
  if (cfg.ai_policy_widened)
    return refuse(
        "AI_POLICY_WIDENED:detail merge event text "
        "never widens AiPolicy (A3 unauthorized)");
  AiclNavSequenceDetailMergeConfig detail_cfg;
  detail_cfg.width = cfg.width;
  detail_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclNavSequenceDetailMerge detail_merge =
      build_aicl_nav_sequence_detail_merge(inputs, detail_cfg);
  if (!detail_merge.ok())
    return refuse("DETAIL_MERGE_REFUSED:" + detail_merge.error);
  AiclEventMergeTextSequenceConfig event_cfg;
  event_cfg.width = cfg.width;
  event_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclEventMergeTextSequence event_text =
      build_aicl_event_merge_text_sequence(inputs, event_cfg);
  if (!event_text.ok())
    return refuse("EVENT_TEXT_REFUSED:" + event_text.error);
  return cross_check_aicl_detail_merge_event_text(
      detail_merge, event_text, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance38 merged verify text joined to the
// five-segment hash chain, full-segment
// re-verification: advance38 text verbatim, one
// chain-full line per segment, formal footer last.
struct ImportBatchConsoleMergeChainFullConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
  // Caller must assert the batch is a toy fixture,
  // never a formal asset; written into the lines.
  bool toy_fixture_not_formal = true;
};

struct ImportBatchConsoleMergeChainFull {
  std::string error;  // "" when merge + chain held
  ImportBatchChainTailConsoleMerge merged;  // advance38
  std::vector<ImportBatchHashChainSegment> segments;
  ImportBatchHashChainVerification verification;  // adv31
  // Advance38 text verbatim + five chain-full lines
  // + summary + formal footer last, every line
  // exactly cfg.width. Empty on refusal.
  std::string text;
  std::string footer_line;  // trimmed, as rendered
  std::int64_t line_count = 0;
  std::int64_t merged_line_count = 0;
  std::int64_t segment_count = 0;  // 5 on success
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::uint64_t report_hash = 0;
  std::uint64_t merged_hash = 0;
  std::uint64_t console_hash = 0;
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Full-segment re-verification first, then the
// merge. Any tampered segment, console row, merged
// text or formal claim refuses by name with no text
// and no lines.
inline ImportBatchConsoleMergeChainFull
render_import_batch_console_merge_chain_full(
    const ImportBatchChainTailConsoleMerge& merged,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchConsoleMergeChainFullConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchConsoleMergeChainFull out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = ImportBatchChainTailConsoleMerge{};
    out.segments.clear();
    out.verification = ImportBatchHashChainVerification{};
    out.text.clear();
    out.footer_line.clear();
    out.line_count = 0;
    out.merged_line_count = 0;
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
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_FULL_";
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
      merged.tailed.segments.size() != 5 ||
      merged.console.rows.size() != 5 ||
      merged.tailed.merged.verify.segments.size() != 5)
    return refuse(prefix + "MERGED_SHAPE:segments=" +
                  std::to_string(merged.segment_count) +
                  ":formal_assets_present=" +
                  std::to_string(merged.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  bool_name(merged.toy_fixture_not_formal) +
                  ":expected=5/0/true");
  const std::vector<std::string>& names =
      import_batch_hash_chain_segment_names();
  if (segments.size() != 5)
    return refuse(prefix + "SEGMENT_COUNT:segments=" +
                  std::to_string(segments.size()) +
                  ":expected=5");
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const ImportBatchHashChainSegment& held =
        merged.tailed.segments[i];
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
  // Re-verify every segment of the chain (advance31
  // verifier: name/order, prev linkage from the
  // genesis seed, payload, recomputed hash, final
  // hash == chain_hash).
  const ImportBatchHashChainVerification verification =
      verify_import_batch_hash_chain_segments(
          segments, merged.chain_hash);
  if (!verification.ok() || !verification.verified ||
      verification.segment_count != 5 ||
      verification.chain_hash != merged.chain_hash)
    return refuse(prefix + "CHAIN_VERIFY_REFUSED:" +
                  verification.error);
  // Re-render the advance38 merge and compare byte
  // for byte: a tampered merged text refuses here.
  ImportBatchChainTailConsoleMergeConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.formal_assets_present = cfg.formal_assets_present;
  merged_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchChainTailConsoleMerge expected =
      render_import_batch_chain_tail_console_merge(
          merged.tailed, merged.console, merged_cfg);
  if (!expected.ok())
    return refuse(prefix + "MERGED_RERENDER_REFUSED:" +
                  expected.error);
  if (merged.text != expected.text ||
      merged.hash != expected.hash ||
      merged.footer_line != expected.footer_line ||
      merged.line_count != expected.line_count)
    return refuse(prefix + "MERGED_TEXT_DISAGREE:handed_"
                           "bytes=" +
                  std::to_string(merged.text.size()) +
                  ":expected_bytes=" +
                  std::to_string(expected.text.size()) +
                  ":handed_hash=" +
                  advance21_detail::hex64(merged.hash) +
                  ":expected_hash=" +
                  advance21_detail::hex64(expected.hash));
  // Row-for-row: console row i and merged verify
  // row i against segment i, all five segments.
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const ImportBatchMergedReportChainSegmentRow& row =
        merged.tailed.merged.verify.segments[i];
    const std::string& console_row = merged.console.rows[i];
    if (console_row.find(seg.name) == std::string::npos ||
        console_row.find(advance21_detail::hex64(seg.prev_hash)) ==
            std::string::npos ||
        console_row.find(advance21_detail::hex64(seg.hash)) ==
            std::string::npos ||
        row.index != static_cast<std::int64_t>(i) ||
        row.name != seg.name || row.prev_hash != seg.prev_hash ||
        row.hash != seg.hash || !row.link_ok ||
        !row.console_row_ok ||
        row.payload_bytes !=
            static_cast<std::int64_t>(seg.payload.size()))
      return refuse(prefix + "ROW_DISAGREE:segment=" +
                    std::to_string(i) + ":name=" + seg.name +
                    ":row=" + row.name +
                    ":link_ok=" + bool_name(row.link_ok) +
                    ":console_row_ok=" +
                    bool_name(row.console_row_ok));
  }

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  std::vector<std::string> tail;
  for (std::size_t i = 0; i < 5; ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    tail.push_back("chain_full i=" + std::to_string(i) + " " +
                   seg.name + " prev=" +
                   advance21_detail::hex64(seg.prev_hash) +
                   " hash=" + advance21_detail::hex64(seg.hash) +
                   " ok=true bytes=" +
                   std::to_string(seg.payload.size()));
  }
  tail.push_back("chain_full segments=5 chain_hash=" +
                 advance21_detail::hex64(merged.chain_hash) +
                 " verified=true");
  const std::string footer_line =
      "chain_full_merge segments=5 "
      "toy_fixture_not_formal=true formal_assets_present=0";
  tail.push_back(footer_line);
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
  out.segments = segments;
  out.verification = verification;
  out.text = text;
  out.footer_line = footer_line;
  out.merged_line_count = merged.line_count;
  out.line_count = merged.line_count +
                   static_cast<std::int64_t>(tail.size());
  out.segment_count = 5;
  out.chain_hash = merged.chain_hash;
  out.deterministic_hash = merged.deterministic_hash;
  out.report_hash = merged.report_hash;
  out.merged_hash = merged.merged_hash;
  out.console_hash = merged.console_hash;
  out.deterministic_verdict = merged.deterministic_verdict;
  out.per_run_hashes_equal = merged.per_run_hashes_equal;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const std::string& line : merged.lines)
    out.lines.push_back(line);
  for (const std::string& line : verification.lines)
    out.lines.push_back(line);
  out.lines.push_back(
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_FULL segments=5"
      " segment_names=genesis_canonical,"
      "deterministic_report,stream_counts,terminal_table,"
      "verdict_footer segments_reverified=5"
      " console_rows=5 rows_aligned=true"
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
      " console_hash=" +
      advance21_detail::hex64(out.console_hash) +
      " footer_line=\"" + footer_line +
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
// advance38 merge + segments: re-render the expected
// text and compare byte for byte. A forged segment
// line or footer (or any other byte) refuses by
// name with no text.
inline ImportBatchConsoleMergeChainFull
verify_import_batch_console_merge_chain_full_text(
    const ImportBatchChainTailConsoleMerge& merged,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const std::string& handed_text,
    const ImportBatchConsoleMergeChainFullConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_FULL_";
  ImportBatchConsoleMergeChainFull expected =
      render_import_batch_console_merge_chain_full(
          merged, segments, cfg);
  if (!expected.ok()) return expected;
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchConsoleMergeChainFull out;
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

// Reports overload: build the advance38 console
// merge from the same workers={1,4} reports, then
// re-verify the full five-segment chain. Any other
// worker set refuses by name with no text.
inline ImportBatchConsoleMergeChainFull
render_import_batch_console_merge_chain_full(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchConsoleMergeChainFullConfig& cfg = {}) {
  const std::string prefix =
      "IMPORT_BATCH_CONSOLE_MERGE_CHAIN_FULL_";
  auto refuse = [&prefix](const std::string& error) {
    ImportBatchConsoleMergeChainFull out;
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
  ImportBatchChainTailConsoleMergeConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.formal_assets_present = cfg.formal_assets_present;
  merged_cfg.toy_fixture_not_formal =
      cfg.toy_fixture_not_formal;
  const ImportBatchChainTailConsoleMerge merged =
      render_import_batch_chain_tail_console_merge(
          reports, worker_counts, merged_cfg);
  if (!merged.ok())
    return refuse("MERGED_REFUSED:" + merged.error);
  return render_import_batch_console_merge_chain_full(
      merged, merged.tailed.segments, cfg);
}

}  // namespace wf::milestone
