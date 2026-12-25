// Shuttleforge M8-M11 advance, thirty-fifth cut
// (2026-12-26, based on advance34). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, second round,
//      beach class -- run_vbv_rotate2_beach_encode()
//      is the advance29 rotation at index 6
//      (beach_v17 again, second round of the four
//      classes synthetic_static / camera_motion /
//      beach_v17 / camera_fresh_rerender, after
//      advance34's index 5 camera_motion) with the
//      peak-fallback profile pinned to default_2m
//      (bitrate 2000000, maxrate 2400000, bufsize
//      600000): the VBV bound 3000000 equals the
//      3000000 window cap, so guarantees_window_cap
//      is true, written out explicitly and dual-
//      checked against both the bound and the dry
//      category summary (advance29); guarantees=
//      false, the tight profile or any other profile
//      refuses by name. The frame source must
//      disclose itself synthetic AND derived AND
//      carry the not_original_capture and
//      not_fresh_per_frame_rerender tokens: this
//      cut's frames are a synthetic derived pan-crop,
//      never a fresh per-frame re-render, never an
//      original capture and never the original
//      beach_v17 frames; a capture claim, a fake
//      fresh claim, a missing disclosure token or a
//      replay posing as a real encode (either
//      direction) refuses by name. real_encode is
//      explicit as in advance29-34 (true requires
//      ffmpeg+libx264, false requires
//      observation_replay; the demo runs the real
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
//  M10+: three-localized audit artifacts cross-
//      checked from the raw bytes --
//      cross_check_av_offset_svg_batch_multi3_
//      audit_artifacts() takes the advance34
//      audit_multi(3) JSON (schema
//      wf.m10.svg_batch_tamper_audit_multi3.v1), the
//      export index JSON and the export entries as
//      handed-in artifacts (no audit/export struct
//      is trusted) plus the expected verify hash,
//      and crosses them document by document:
//      identity / hash / bytes / peak (index ==
//      entry == label tail), exactly three
//      mismatched localized documents, neighbours
//      matching, counts / stages / tamper_error /
//      verify_hash / total_bytes agreement. Any
//      forged field refuses by name naming document
//      + field + both values, with no rows and no
//      lines (no half-finished cross-check). A
//      convenience overload extracts the artifacts
//      from one advance34 full-chain result. Pure
//      file/data; real vsync / GPU / audio
//      NOT_VERIFIED.
//
//  AICL+: advance34 event-merge text sequence
//      crossed against the advance27/33 diff event
//      stream, step by step --
//      cross_check_aicl_text_sequence_diff_events()
//      re-parses the fixed-width sequence text
//      (header, [STEP i/N] headers, provenance +
//      verbatim line pairs, sequence_hash scope,
//      a3_online_authorized=false footer) and
//      crosses every text event one-to-one against
//      the merged events and, for sources=both
//      events, against the advance27 expansion-diff
//      change carried on that step (verbatim / kind
//      / id / diff_position); detail-only events
//      must sit on steps that carried no diff.
//      Expand/collapse/prune and deduped/detail-only
//      counts must agree across text, sequence,
//      merge and diff stream, and sequence_hash is
//      re-verified from the text alone; any
//      inconsistency refuses by name with no text
//      and no step rows. The inputs overload builds
//      the advance34 sequence first. AiPolicy is
//      never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo), not done, no
//      GUI.
//
//  M11+: advance34 merged report crossed against
//      the advance31 five-segment hash chain, full
//      segment verification --
//      verify_import_batch_merged_report_chain_
//      full() re-parses the advance34 three-section
//      report text (section order/positions,
//      report_hash scope, formal_assets_present=0
//      footer last, toy fixture not formal) and
//      re-verifies every advance31 segment
//      (name/order, prev linkage from the genesis
//      seed, payload, recomputed hash, final hash
//      == the report chain_hash), the [2/3] console
//      rows against the segments (name/prev/hash/
//      OK/payload_bytes) and the deterministic hash
//      inside the deterministic_report payload.
//      Tampering any segment or any report section
//      refuses by name with no text. The reports
//      overload builds the advance34 report and the
//      advance31 chain from the same workers={1,4}
//      reports (the demo produces them with the
//      real std::thread pool, twice, DONE6/FAILED2,
//      and asserts the verification text and hash
//      are identical across rounds; toy fixture,
//      never formal, written out). Pure text over
//      caller reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance34.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, second round,
// beach_v17 class, default_2m peak fallback pinned,
// guarantees=true (bound 3000000 == cap 3000000).
inline constexpr std::int64_t
    kVbvRotate2BeachBitrateBps = 2'000'000;
inline constexpr std::int64_t
    kVbvRotate2BeachMaxrateBps = 2'400'000;
inline constexpr std::int64_t
    kVbvRotate2BeachBufsizeBits = 600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotate2BeachBoundBps =
    kVbvRotate2BeachMaxrateBps +
    kVbvRotate2BeachBufsizeBits;
inline constexpr const char* kVbvRotate2BeachProfile =
    "default_2m";
inline constexpr const char*
    kVbvRotate2BeachNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate2BeachNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate2BeachEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 6
  std::string profile_name = kVbvRotate2BeachProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always true on a judged result: bound == cap.
  // False only on refusal (no verdict at all).
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate2BeachBoundBps;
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
// rotation index 6 (second round) and default_2m
// (peak fallback). Profile/guarantees/disclosure/
// replay shape refuses by name here; everything
// else (dry batch, category, encoder honesty,
// guarantees dual check against bound AND dry
// summary, held verdict) is the advance29 layer at
// rotation index 6, wrapped by name.
inline VbvRotate2BeachEncode
run_vbv_rotate2_beach_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate2BeachEncode out;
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
  const std::string prefix = "M9_ROTATE2_BEACH_ENCODE_";
  if (vbv_rotate_category(6) != "beach_v17")
    return refuse(prefix + "ROTATION_DRIFT:index=6:selected=" +
                  vbv_rotate_category(6) +
                  ":expected=beach_v17");
  if (obs.category != "beach_v17")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=6:selected=beach_v17"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate2BeachBitrateBps ||
      obs.maxrate_bps != kVbvRotate2BeachMaxrateBps ||
      obs.bufsize_bits != kVbvRotate2BeachBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate2BeachProfile) +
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
      src.find(kVbvRotate2BeachNotCaptureToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate2BeachNotFreshToken) !=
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
                  kVbvRotate2BeachNotCaptureToken + "+" +
                  kVbvRotate2BeachNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 6, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "beach_v17" ||
      rotate.rotation_index != 6 ||
      rotate.vbv_bound_bps != kVbvRotate2BeachBoundBps ||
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
      "M9_ROTATE2_BEACH_ENCODE rotation_index=6"
      " rotation_round=2"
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
  h = hash_mix(h, 6u);  // rotation_index, second round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Three-localized audit artifacts cross-checked
// from the raw bytes: audit_multi(3) JSON x export
// index JSON x export entries, no struct trusted.
struct AvOffsetSvgBatchMulti3AuditArtifacts {
  std::string audit_json;  // schema multi3.v1
  std::string index_json;  // export index bytes
  std::vector<AvOffsetSvgBatchEntry> entries;
  // Clean/restored verify hash the audit must name;
  // 0 refuses (the cross-check never guesses it).
  std::uint64_t expected_verify_hash = 0;
};

struct AvOffsetSvgBatchMulti3AuditCrossCheck {
  std::string error;  // "" when all artifacts agree
  std::vector<AvOffsetSvgBatchMultiLocalizedCrossCheckRow>
      rows;  // empty on refusal, never partial
  std::int64_t document_count = 0;
  std::int64_t hash_checked = 0;
  std::int64_t peak_checked = 0;
  std::int64_t mismatched = 0;   // exactly 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;
  std::uint64_t audit_hash = 0;  // FNV-1a over audit_json
  std::uint64_t index_hash = 0;  // FNV-1a over index_json
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Cross-check the handed-in artifacts document by
// document. Any forged/inconsistent field refuses
// by name naming document + field + both values,
// rows/lines empty (no half-finished cross-check).
inline AvOffsetSvgBatchMulti3AuditCrossCheck
cross_check_av_offset_svg_batch_multi3_audit_artifacts(
    const AvOffsetSvgBatchMulti3AuditArtifacts& artifacts) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  using advance23_detail::JsonValue;
  AvOffsetSvgBatchMulti3AuditCrossCheck out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rows.clear();
    out.document_count = 0;
    out.hash_checked = 0;
    out.peak_checked = 0;
    out.mismatched = 0;
    out.unaffected = 0;
    out.localized_ids.clear();
    out.localized_index_positions.clear();
    out.tamper_offsets.clear();
    out.total_bytes = 0;
    out.verify_hash = 0;
    out.audit_hash = 0;
    out.index_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_CHECK_";
  if (artifacts.expected_verify_hash == 0)
    return refuse(prefix + "EXPECTED_VERIFY_HASH_MISSING:"
                           "expected_verify_hash=0");
  if (artifacts.audit_json.empty() ||
      artifacts.index_json.empty() ||
      artifacts.entries.empty())
    return refuse(prefix + "ARTIFACT_EMPTY:audit_bytes=" +
                  std::to_string(artifacts.audit_json.size()) +
                  ":index_bytes=" +
                  std::to_string(artifacts.index_json.size()) +
                  ":entries=" +
                  std::to_string(artifacts.entries.size()));
  if (artifacts.audit_json.size() >
          kAvOffsetSvgBatchIndexMaxBytes ||
      artifacts.index_json.size() >
          kAvOffsetSvgBatchIndexMaxBytes)
    return refuse(prefix + "ARTIFACT_TOO_LARGE:audit_bytes=" +
                  std::to_string(artifacts.audit_json.size()) +
                  ":index_bytes=" +
                  std::to_string(artifacts.index_json.size()) +
                  ":max=" +
                  std::to_string(
                      kAvOffsetSvgBatchIndexMaxBytes));

  JsonValue audit_root;
  {
    advance23_detail::JsonParser parser(artifacts.audit_json);
    if (!parser.parse(audit_root))
      return refuse(prefix + "AUDIT_JSON_INVALID:" +
                    parser.error);
  }
  JsonValue index_root;
  {
    advance23_detail::JsonParser parser(
        artifacts.index_json);
    if (!parser.parse(index_root))
      return refuse(prefix + "INDEX_JSON_INVALID:" +
                    parser.error);
  }
  auto exact_keys = [&prefix](const JsonValue& object,
                              const std::vector<const char*>&
                                  keys,
                              const char* where)
      -> std::string {
    if (object.type != JsonValue::Type::Object)
      return prefix + "NOT_OBJECT:" + where;
    const std::string err =
        advance23_detail::exact_keys_error(object, keys);
    if (!err.empty()) return prefix + err + ":" + where;
    return "";
  };
  std::string err = exact_keys(
      audit_root,
      {"schema", "document_count", "localized_count",
       "localized", "mismatched", "unaffected",
       "tamper_error", "stages", "audit", "verify_hash",
       "peak_bucket_index_rederived", "real_gpu"},
      "audit");
  if (!err.empty()) return refuse(err);
  err = exact_keys(index_root,
                   {"schema", "document_count", "total_bytes",
                    "documents", "real_gpu"},
                   "index");
  if (!err.empty()) return refuse(err);

  auto get_string = [](const JsonValue& object,
                       const char* key, std::string& value) {
    const JsonValue* v = object.find(key);
    if (v == nullptr || v->type != JsonValue::Type::String)
      return false;
    value = v->str;
    return true;
  };
  auto get_int = [](const JsonValue& object, const char* key,
                    std::int64_t& value) {
    const JsonValue* v = object.find(key);
    return v != nullptr && v->is_integer(value);
  };
  auto parse_hex64 = [](const std::string& text,
                        std::uint64_t& value) {
    if (text.size() != 16) return false;
    value = 0;
    for (const char ch : text) {
      value <<= 4;
      if (ch >= '0' && ch <= '9')
        value |= static_cast<std::uint64_t>(ch - '0');
      else if (ch >= 'a' && ch <= 'f')
        value |= static_cast<std::uint64_t>(ch - 'a' + 10);
      else
        return false;
    }
    return true;
  };

  std::string audit_schema;
  std::string index_schema;
  std::string audit_gpu;
  std::string index_gpu;
  if (!get_string(audit_root, "schema", audit_schema) ||
      audit_schema != kAvOffsetSvgBatchThreeTamperAuditSchema)
    return refuse(prefix + "AUDIT_SCHEMA_UNEXPECTED:schema=" +
                  audit_schema + ":expected=" +
                  kAvOffsetSvgBatchThreeTamperAuditSchema);
  if (!get_string(index_root, "schema", index_schema) ||
      index_schema != kAvOffsetSvgBatchIndexSchema)
    return refuse(prefix + "INDEX_SCHEMA_UNEXPECTED:schema=" +
                  index_schema + ":expected=" +
                  kAvOffsetSvgBatchIndexSchema);
  if (!get_string(audit_root, "real_gpu", audit_gpu) ||
      audit_gpu != "NOT_VERIFIED" ||
      !get_string(index_root, "real_gpu", index_gpu) ||
      index_gpu != "NOT_VERIFIED")
    return refuse(prefix + "REAL_GPU_CLAIM:audit=" + audit_gpu +
                  ":index=" + index_gpu +
                  ":expected=NOT_VERIFIED");
  const JsonValue* rederived =
      audit_root.find("peak_bucket_index_rederived");
  if (rederived == nullptr ||
      rederived->type != JsonValue::Type::Bool ||
      rederived->boolean)
    return refuse(prefix +
                  "PEAK_REDERIVED_CLAIM:expected=false");

  std::int64_t audit_count = -1;
  std::int64_t index_count = -1;
  std::int64_t index_total_bytes = -1;
  std::int64_t localized_count = -1;
  std::int64_t audit_mismatched = -1;
  std::int64_t audit_unaffected = -1;
  if (!get_int(audit_root, "document_count", audit_count) ||
      !get_int(index_root, "document_count", index_count) ||
      !get_int(index_root, "total_bytes",
               index_total_bytes) ||
      !get_int(audit_root, "localized_count",
               localized_count) ||
      !get_int(audit_root, "mismatched", audit_mismatched) ||
      !get_int(audit_root, "unaffected", audit_unaffected))
    return refuse(prefix + "COUNT_FIELD_INVALID");
  const JsonValue& audit_rows = *audit_root.find("audit");
  const JsonValue& index_docs = *index_root.find("documents");
  const JsonValue& localized_arr =
      *audit_root.find("localized");
  if (audit_rows.type != JsonValue::Type::Array ||
      index_docs.type != JsonValue::Type::Array ||
      localized_arr.type != JsonValue::Type::Array)
    return refuse(prefix + "ROWS_NOT_ARRAY");
  const std::int64_t documents =
      static_cast<std::int64_t>(audit_rows.items.size());
  if (documents < 4 || audit_count != documents ||
      index_count != documents ||
      static_cast<std::int64_t>(index_docs.items.size()) !=
          documents ||
      static_cast<std::int64_t>(artifacts.entries.size()) !=
          documents)
    return refuse(prefix + "DOCUMENT_COUNT_MISMATCH:audit_json=" +
                  std::to_string(audit_count) +
                  ":audit_rows=" + std::to_string(documents) +
                  ":index_json=" +
                  std::to_string(index_count) +
                  ":index_documents=" +
                  std::to_string(index_docs.items.size()) +
                  ":entries=" +
                  std::to_string(artifacts.entries.size()) +
                  ":minimum=4");
  if (localized_count != 3 ||
      localized_arr.items.size() != 3 ||
      audit_mismatched != 3 ||
      audit_unaffected != documents - 3)
    return refuse(prefix + "MISMATCH_COUNT_MISMATCH:audit_json_"
                           "localized_count=" +
                  std::to_string(localized_count) +
                  ":localized_entries=" +
                  std::to_string(localized_arr.items.size()) +
                  ":mismatched=" +
                  std::to_string(audit_mismatched) +
                  ":unaffected=" +
                  std::to_string(audit_unaffected) +
                  ":documents=" + std::to_string(documents) +
                  ":expected=localized3/mismatched3/"
                  "unaffected" +
                  std::to_string(documents - 3));

  struct LocalizedClaim {
    std::string id;
    std::string file;
    std::string path;
    std::int64_t pos = -1;
    std::int64_t offset = -1;
  };
  std::vector<LocalizedClaim> claims;
  for (std::size_t k = 0; k < 3; ++k) {
    const JsonValue& entry = localized_arr.items[k];
    err = exact_keys(entry,
                     {"id", "file", "path", "index_position",
                      "tamper_offset"},
                     "audit.localized[]");
    if (!err.empty())
      return refuse(err + ":slot=" + std::to_string(k));
    LocalizedClaim claim;
    if (!get_string(entry, "id", claim.id) ||
        !get_string(entry, "file", claim.file) ||
        !get_string(entry, "path", claim.path) ||
        !get_int(entry, "index_position", claim.pos) ||
        !get_int(entry, "tamper_offset", claim.offset))
      return refuse(prefix + "LOCALIZED_FIELD_INVALID:slot=" +
                    std::to_string(k));
    if (claim.id.empty() || claim.file.empty() ||
        claim.path.empty() || claim.pos < 0 ||
        claim.pos >= documents ||
        advance22_detail::has_control_char(claim.id) ||
        advance22_detail::has_control_char(claim.file) ||
        advance22_detail::has_control_char(claim.path))
      return refuse(prefix + "LOCALIZED_CLAIM_INVALID:slot=" +
                    std::to_string(k) + ":id=" + claim.id +
                    ":index_position=" +
                    std::to_string(claim.pos) +
                    ":documents=" + std::to_string(documents));
    claims.push_back(claim);
  }
  {
    std::set<std::string> claim_ids;
    bool order_ok = true;
    for (std::size_t k = 0; k < claims.size(); ++k) {
      if (!claim_ids.insert(claims[k].id).second)
        order_ok = false;
      if (k > 0 && claims[k].pos <= claims[k - 1].pos)
        order_ok = false;
    }
    if (!order_ok)
      return refuse(prefix + "LOCALIZED_ORDER_INVALID:ids=" +
                    claims[0].id + "," + claims[1].id + "," +
                    claims[2].id + ":positions=" +
                    std::to_string(claims[0].pos) + "," +
                    std::to_string(claims[1].pos) + "," +
                    std::to_string(claims[2].pos) +
                    ":expected=distinct_ids_strictly_"
                    "increasing_positions");
  }
  std::string tamper_error;
  const std::string want_tamper =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" + claims[0].id;
  if (!get_string(audit_root, "tamper_error", tamper_error) ||
      tamper_error.rfind(want_tamper, 0) != 0)
    return refuse(prefix + "TAMPER_ERROR_UNEXPECTED:expected=" +
                  want_tamper + ":actual=" + tamper_error);
  const JsonValue& stages = *audit_root.find("stages");
  const std::vector<std::string>& want_stages =
      av_offset_svg_batch_three_tamper_stages();
  bool stages_ok =
      stages.type == JsonValue::Type::Array &&
      stages.items.size() == want_stages.size();
  for (std::size_t i = 0; stages_ok && i < want_stages.size();
       ++i)
    stages_ok = stages.items[i].type ==
                    JsonValue::Type::String &&
                stages.items[i].str == want_stages[i];
  if (!stages_ok)
    return refuse(prefix + "STAGES_UNEXPECTED:expected="
                           "export,index,verify_clean,"
                           "tamper_x3,verify_refused,"
                           "localized_x3,restore_x3,"
                           "verify_restored");
  std::string verify_hash_text;
  std::uint64_t verify_hash = 0;
  if (!get_string(audit_root, "verify_hash",
                  verify_hash_text) ||
      !parse_hex64(verify_hash_text, verify_hash))
    return refuse(prefix + "VERIFY_HASH_FORMAT:verify_hash=" +
                  verify_hash_text);
  if (verify_hash != artifacts.expected_verify_hash)
    return refuse(prefix + "VERIFY_HASH_MISMATCH:audit_json=" +
                  verify_hash_text + ":expected=" +
                  advance21_detail::hex64(
                      artifacts.expected_verify_hash));

  std::vector<AvOffsetSvgBatchMultiLocalizedCrossCheckRow>
      rows;
  std::int64_t sum_bytes = 0;
  std::int64_t mismatched_seen = 0;
  std::set<std::string> ids;
  for (std::int64_t i = 0; i < documents; ++i) {
    const JsonValue& a =
        audit_rows.items[static_cast<std::size_t>(i)];
    const JsonValue& d =
        index_docs.items[static_cast<std::size_t>(i)];
    const AvOffsetSvgBatchEntry& e =
        artifacts.entries[static_cast<std::size_t>(i)];
    const std::string at =
        ":index=" + std::to_string(i) + ":id=" + e.id;
    err = exact_keys(a,
                     {"id", "file", "path", "index_position",
                      "match", "expected_hash", "actual_hash",
                      "expected_bytes", "actual_bytes"},
                     "audit.audit[]");
    if (!err.empty()) return refuse(err + at);
    err = exact_keys(d,
                     {"id", "file", "bytes", "hash", "peak_ms",
                      "peak_t_s", "peak_bucket_index",
                      "label"},
                     "index.documents[]");
    if (!err.empty()) return refuse(err + at);

    std::string a_id, a_file, a_path, a_expected_hash_text,
        a_actual_hash_text;
    std::string d_id, d_file, d_hash_text, d_label;
    std::int64_t a_pos = -1, a_expected_bytes = -1,
                 a_actual_bytes = -1;
    std::int64_t d_bytes = -1, d_bucket = -1;
    const JsonValue* a_match = a.find("match");
    const JsonValue* d_peak_ms = d.find("peak_ms");
    const JsonValue* d_peak_t = d.find("peak_t_s");
    if (!get_string(a, "id", a_id) ||
        !get_string(a, "file", a_file) ||
        !get_string(a, "path", a_path) ||
        !get_string(a, "expected_hash",
                    a_expected_hash_text) ||
        !get_string(a, "actual_hash", a_actual_hash_text) ||
        !get_int(a, "index_position", a_pos) ||
        !get_int(a, "expected_bytes", a_expected_bytes) ||
        !get_int(a, "actual_bytes", a_actual_bytes) ||
        a_match == nullptr ||
        a_match->type != JsonValue::Type::Bool ||
        !get_string(d, "id", d_id) ||
        !get_string(d, "file", d_file) ||
        !get_string(d, "hash", d_hash_text) ||
        !get_string(d, "label", d_label) ||
        !get_int(d, "bytes", d_bytes) ||
        !get_int(d, "peak_bucket_index", d_bucket) ||
        d_peak_ms == nullptr ||
        d_peak_ms->type != JsonValue::Type::Number ||
        d_peak_t == nullptr ||
        d_peak_t->type != JsonValue::Type::Number)
      return refuse(prefix + "ROW_FIELD_INVALID" + at);
    if (!ids.insert(a_id).second)
      return refuse(prefix + "ID_DUPLICATE" + at);
    if (a_id != d_id || a_id != e.id || a_file != d_file ||
        a_file != e.file_name || a_pos != i)
      return refuse(prefix + "IDENTITY_MISMATCH" + at +
                    ":audit_id=" + a_id + ":index_id=" + d_id +
                    ":audit_file=" + a_file +
                    ":index_file=" + d_file +
                    ":entry_file=" + e.file_name +
                    ":audit_index_position=" +
                    std::to_string(a_pos));
    if (a_path.empty() ||
        advance22_detail::has_control_char(a_path) ||
        a_path.size() < a_file.size() ||
        a_path.compare(a_path.size() - a_file.size(),
                       a_file.size(), a_file) != 0)
      return refuse(prefix + "AUDIT_PATH_MISMATCH" + at +
                    ":path=" + a_path + ":file=" + a_file);

    std::uint64_t a_expected_hash = 0, a_actual_hash = 0,
                  d_hash = 0;
    if (!parse_hex64(a_expected_hash_text, a_expected_hash) ||
        !parse_hex64(a_actual_hash_text, a_actual_hash) ||
        !parse_hex64(d_hash_text, d_hash))
      return refuse(prefix + "HASH_FORMAT_INVALID" + at +
                    ":audit_expected=" + a_expected_hash_text +
                    ":audit_actual=" + a_actual_hash_text +
                    ":index=" + d_hash_text);
    if (a_expected_hash != d_hash || d_hash != e.hash)
      return refuse(prefix + "HASH_MISMATCH" + at +
                    ":audit_expected_hash=" +
                    a_expected_hash_text +
                    ":index_hash=" + d_hash_text +
                    ":entry_hash=" +
                    advance21_detail::hex64(e.hash));
    if (a_expected_bytes != d_bytes || d_bytes != e.bytes ||
        d_bytes <= 0 || a_actual_bytes <= 0)
      return refuse(prefix + "BYTES_MISMATCH" + at +
                    ":audit_expected_bytes=" +
                    std::to_string(a_expected_bytes) +
                    ":index_bytes=" + std::to_string(d_bytes) +
                    ":entry_bytes=" + std::to_string(e.bytes) +
                    ":audit_actual_bytes=" +
                    std::to_string(a_actual_bytes));
    const bool match_consistent =
        a_match->boolean ==
        (a_actual_hash == a_expected_hash &&
         a_actual_bytes == a_expected_bytes);
    if (!match_consistent)
      return refuse(prefix + "AUDIT_MATCH_FLAG_INCONSISTENT" +
                    at + ":match=" +
                    bool_name(a_match->boolean) +
                    ":actual_hash=" + a_actual_hash_text +
                    ":expected_hash=" + a_expected_hash_text);
    const LocalizedClaim* claim = nullptr;
    for (const LocalizedClaim& c : claims)
      if (c.pos == i) claim = &c;
    const bool is_localized = claim != nullptr;
    if (is_localized &&
        (a_id != claim->id || a_file != claim->file ||
         a_path != claim->path || a_match->boolean ||
         a_actual_hash == a_expected_hash ||
         a_actual_bytes != a_expected_bytes))
      return refuse(prefix + "LOCALIZED_ROW_MISMATCH" + at +
                    ":localized_id=" + claim->id +
                    ":match=" + bool_name(a_match->boolean) +
                    ":actual_bytes=" +
                    std::to_string(a_actual_bytes) +
                    ":expected_bytes=" +
                    std::to_string(a_expected_bytes) +
                    ":one_byte_tamper_same_size=true");
    if (is_localized &&
        (claim->offset < 0 ||
         claim->offset >= a_expected_bytes))
      return refuse(prefix + "TAMPER_OFFSET_INVALID" + at +
                    ":tamper_offset=" +
                    std::to_string(claim->offset) +
                    ":expected_bytes=" +
                    std::to_string(a_expected_bytes));
    if (!is_localized && !a_match->boolean)
      return refuse(prefix + "NEIGHBOUR_MISMATCHED" + at +
                    ":localized=" + claims[0].id + "," +
                    claims[1].id + "," + claims[2].id);
    if (!a_match->boolean) ++mismatched_seen;

    const double peak_ms = d_peak_ms->number;
    const double peak_t_s = d_peak_t->number;
    if (!std::isfinite(peak_ms) || !std::isfinite(peak_t_s) ||
        !std::isfinite(e.peak_ms) ||
        !std::isfinite(e.peak_t_s) || d_bucket < 0)
      return refuse(prefix + "PEAK_INVALID" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":peak_bucket_index=" +
                    std::to_string(d_bucket));
    if (d_bucket != e.peak_bucket_index)
      return refuse(prefix + "PEAK_BUCKET_MISMATCH" + at +
                    ":index_peak_bucket_index=" +
                    std::to_string(d_bucket) +
                    ":entry_peak_bucket_index=" +
                    std::to_string(e.peak_bucket_index));
    if (std::abs(peak_ms - e.peak_ms) > 0.0006 ||
        std::abs(peak_t_s - e.peak_t_s) > 0.0006)
      return refuse(prefix + "PEAK_MISMATCH" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":entry_peak_ms=" +
                    fmt_fixed(e.peak_ms, 3) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":entry_peak_t_s=" +
                    fmt_fixed(e.peak_t_s, 3));
    if (d_label != e.label || d_label.empty() ||
        advance22_detail::has_control_char(d_label))
      return refuse(prefix + "LABEL_MISMATCH" + at +
                    ":index_label=\"" + d_label +
                    "\":entry_label=\"" + e.label + "\"");
    double label_peak_ms = 0.0, label_peak_t_s = 0.0;
    if (!advance23_detail::parse_peak_label(
            d_label, label_peak_ms, label_peak_t_s))
      return refuse(prefix + "PEAK_LABEL_UNPARSEABLE" + at +
                    ":label=\"" + d_label + "\"");
    if (std::abs(label_peak_ms - peak_ms) > 0.0051 ||
        std::abs(label_peak_t_s - peak_t_s) > 0.0051)
      return refuse(prefix + "PEAK_LABEL_MISMATCH" + at +
                    ":index_peak_ms=" + fmt_fixed(peak_ms, 3) +
                    ":label_peak_ms=" +
                    fmt_fixed(label_peak_ms, 2) +
                    ":index_peak_t_s=" +
                    fmt_fixed(peak_t_s, 3) +
                    ":label_peak_t_s=" +
                    fmt_fixed(label_peak_t_s, 2));

    AvOffsetSvgBatchMultiLocalizedCrossCheckRow row;
    row.id = a_id;
    row.file_name = a_file;
    row.index_position = i;
    row.hash = d_hash;
    row.bytes = d_bytes;
    row.peak_ms = peak_ms;
    row.peak_t_s = peak_t_s;
    row.peak_bucket_index = d_bucket;
    row.audit_match = a_match->boolean;
    row.localized = is_localized;
    row.tamper_offset = is_localized ? claim->offset : -1;
    rows.push_back(row);
    sum_bytes += d_bytes;
  }
  if (mismatched_seen != 3)
    return refuse(prefix + "MISMATCHED_COUNT:count=" +
                  std::to_string(mismatched_seen) +
                  ":expected=3");
  if (sum_bytes != index_total_bytes)
    return refuse(prefix + "TOTAL_BYTES_MISMATCH:sum=" +
                  std::to_string(sum_bytes) +
                  ":index_total_bytes=" +
                  std::to_string(index_total_bytes));

  out.rows = rows;
  out.document_count = documents;
  out.hash_checked = documents;
  out.peak_checked = documents;
  out.mismatched = mismatched_seen;
  out.unaffected = documents - mismatched_seen;
  for (const LocalizedClaim& c : claims) {
    out.localized_ids.push_back(c.id);
    out.localized_index_positions.push_back(c.pos);
    out.tamper_offsets.push_back(c.offset);
  }
  out.total_bytes = sum_bytes;
  out.verify_hash = verify_hash;
  out.audit_hash = advance20_detail::fnv1a(artifacts.audit_json);
  out.index_hash = advance20_detail::fnv1a(artifacts.index_json);
  for (const AvOffsetSvgBatchMultiLocalizedCrossCheckRow&
           row : rows)
    out.lines.push_back(
        "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_DOCUMENT id=" +
        row.id + " file=" + row.file_name +
        " index_position=" +
        std::to_string(row.index_position) +
        " hash=" + advance21_detail::hex64(row.hash) +
        " hash_match=true bytes=" +
        std::to_string(row.bytes) +
        " peak_ms=" + fmt_fixed(row.peak_ms, 3) +
        " peak_t_s=" + fmt_fixed(row.peak_t_s, 3) +
        " peak_bucket_index=" +
        std::to_string(row.peak_bucket_index) +
        " peak_match=true audit_match=" +
        bool_name(row.audit_match) +
        " localized=" + bool_name(row.localized) +
        " neighbour_match=" +
        bool_name(!row.localized && row.audit_match) +
        " tamper_offset=" +
        std::to_string(row.tamper_offset));
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_CHECK schema=" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      " documents=" + std::to_string(documents) +
      " hash_checked=" + std::to_string(out.hash_checked) +
      " peak_checked=" + std::to_string(out.peak_checked) +
      " localized_count=3 localized_ids=" + claims[0].id +
      "," + claims[1].id + "," + claims[2].id +
      " localized_index_positions=" +
      std::to_string(claims[0].pos) + "," +
      std::to_string(claims[1].pos) + "," +
      std::to_string(claims[2].pos) + " tamper_offsets=" +
      std::to_string(claims[0].offset) + "," +
      std::to_string(claims[1].offset) + "," +
      std::to_string(claims[2].offset) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " neighbours_match=true stages=8"
      " tamper_error_first=" + claims[0].id +
      " total_bytes=" + std::to_string(sum_bytes) +
      " verify_hash=" + verify_hash_text +
      " audit_hash=" + advance21_detail::hex64(out.audit_hash) +
      " index_hash=" + advance21_detail::hex64(out.index_hash) +
      " artifacts_trusted_structs=false"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_str(h, artifacts.audit_json);
  h = hash_str(h, artifacts.index_json);
  h = hash_mix(h, verify_hash);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Convenience overload: extract the raw artifacts
// from one advance34 full-chain result (the chain
// itself must have held; its structs are still not
// trusted by the cross-check above).
inline AvOffsetSvgBatchMulti3AuditCrossCheck
cross_check_av_offset_svg_batch_multi3_audit_artifacts(
    const AvOffsetSvgBatchFullChainMultiLocalized& full) {
  if (!full.ok()) {
    AvOffsetSvgBatchMulti3AuditCrossCheck out;
    out.error = "M10_SVG_BATCH_MULTI3_AUDIT_CROSS_CHECK_"
                "FULL_CHAIN_REFUSED:" +
                full.error;
    return out;
  }
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = full.audit.json;
  artifacts.index_json = full.chain.exported.index_json;
  artifacts.entries = full.chain.exported.entries;
  artifacts.expected_verify_hash = full.verify_hash;
  return cross_check_av_offset_svg_batch_multi3_audit_artifacts(
      artifacts);
}

// ============================ AICL+ =========================
// Advance34 text sequence x advance27/33 diff
// event stream, crossed step by step.
struct AiclTextSequenceDiffCrossConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclTextSequenceDiffStepRow {
  std::int64_t step_index = -1;
  std::string label;
  std::string key;
  std::int64_t text_events = 0;
  std::int64_t diff_events = 0;  // advance27 changes
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::int64_t deduped_events = 0;      // sources=both
  std::int64_t detail_only_events = 0;  // no diff carried
  std::int64_t first_sequence = -1;     // -1: no events
  std::int64_t last_sequence = -1;
  std::uint64_t hash = 0;  // FNV-1a over the step text
};

struct AiclTextSequenceDiffCrossCheck {
  std::string error;  // "" when text and diff agree
  std::vector<AiclTextSequenceDiffStepRow> steps;
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t diff_events = 0;
  std::int64_t deduped_events = 0;
  std::int64_t detail_only_events = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  std::uint64_t sequence_hash = 0;  // re-verified
  // Fixed-width verification summary; empty on
  // refusal (no half cross-check text).
  std::string text;
  std::int64_t line_count = 0;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Re-parse one advance34 text sequence and cross
// every text event one-to-one against the merged
// events and the advance27 diff changes carried on
// the inputs. Any inconsistency refuses by name
// with no text and no step rows.
inline AiclTextSequenceDiffCrossCheck
cross_check_aicl_text_sequence_diff_events(
    const AiclEventMergeTextSequence& sequence,
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclTextSequenceDiffCrossConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclTextSequenceDiffCrossCheck out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.steps.clear();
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
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_TEXT_SEQUENCE_DIFF_CROSS_CHECK_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:text/diff cross-check "
                  "never widens AiPolicy (A3 "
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
      sequence.a3_online_authorized ||
      sequence.merge.ai_policy_widened ||
      sequence.merge.a3_online_authorized ||
      sequence.merge.prune.ai_policy_widened ||
      sequence.merge.prune.a3_online_authorized)
    return refuse(prefix + "POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  const AiclDetailDiffEventMerge& merge = sequence.merge;
  if (sequence.step_count <= 0 ||
      static_cast<std::int64_t>(inputs.size()) !=
          sequence.step_count ||
      static_cast<std::int64_t>(sequence.steps.size()) !=
          sequence.step_count ||
      merge.step_count != sequence.step_count ||
      sequence.event_count !=
          static_cast<std::int64_t>(merge.events.size()) ||
      sequence.event_count <= 0 ||
      sequence.deduped_events != merge.deduped_events ||
      sequence.detail_only_events !=
          merge.detail_only_events ||
      sequence.expand_events != merge.expand_events ||
      sequence.collapse_events != merge.collapse_events ||
      sequence.prune_events != merge.prune_events ||
      merge.diff_events != merge.deduped_events ||
      merge.deduped_events + merge.detail_only_events !=
          sequence.event_count ||
      sequence.expand_events + sequence.collapse_events +
              sequence.prune_events !=
          sequence.event_count)
    return refuse(prefix + "SEQUENCE_SHAPE:steps=" +
                  std::to_string(sequence.step_count) +
                  ":inputs=" + std::to_string(inputs.size()) +
                  ":events=" +
                  std::to_string(sequence.event_count) +
                  ":deduped=" +
                  std::to_string(sequence.deduped_events) +
                  ":detail_only=" +
                  std::to_string(sequence.detail_only_events));

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> text_lines =
      advance26_detail::split_fixed_lines(sequence.text);
  if (static_cast<std::int64_t>(text_lines.size()) !=
          sequence.line_count ||
      text_lines.size() < 3)
    return refuse(prefix + "TEXT_LINE_COUNT:lines=" +
                  std::to_string(text_lines.size()) +
                  ":declared=" +
                  std::to_string(sequence.line_count));
  for (const std::string& line : text_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "TEXT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":sequence text width must equal "
                    "cfg.width");
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  const std::string want_header =
      "[EVENT MERGE TEXT SEQUENCE] steps=" +
      std::to_string(sequence.step_count) +
      " events=" + std::to_string(sequence.event_count) +
      " deduped=" + std::to_string(sequence.deduped_events) +
      " detail_only=" +
      std::to_string(sequence.detail_only_events) +
      " a3_online_authorized=false";
  if (trim_right(text_lines.front()) != want_header)
    return refuse(prefix + "TEXT_HEADER_DRIFT:header=\"" +
                  trim_right(text_lines.front()) +
                  "\":expected=\"" + want_header + "\"");
  if (trim_right(text_lines.back()) !=
      "a3_online_authorized=false ai_policy_widened=false"
      " real_gpu=NOT_VERIFIED")
    return refuse(prefix + "TEXT_FOOTER_DRIFT:footer=\"" +
                  trim_right(text_lines.back()) +
                  "\":a3_online_authorized=false required");
  // sequence_hash re-verified from the text alone:
  // FNV-1a over every line before the hash line.
  {
    std::string preimage;
    for (std::size_t i = 0; i + 2 < text_lines.size(); ++i) {
      preimage += text_lines[i];
      preimage += '\n';
    }
    const std::uint64_t recomputed =
        advance20_detail::fnv1a(preimage);
    const std::string want_hash_line =
        "sequence_hash=" +
        advance21_detail::hex64(recomputed) +
        " sequence_hash_scope=lines_before_this_line"
        " correspondence=one_to_one";
    if (recomputed != sequence.sequence_hash ||
        trim_right(text_lines[text_lines.size() - 2]) !=
            want_hash_line)
      return refuse(prefix + "SEQUENCE_HASH_DRIFT:struct=" +
                    advance21_detail::hex64(
                        sequence.sequence_hash) +
                    ":fnv1a_preimage=" +
                    advance21_detail::hex64(recomputed) +
                    ":hash_line=\"" +
                    trim_right(
                        text_lines[text_lines.size() - 2]) +
                    "\"");
    if (sequence.hash !=
        advance20_detail::fnv1a(sequence.text))
      return refuse(prefix + "TEXT_HASH_DRIFT:struct=" +
                    advance21_detail::hex64(sequence.hash) +
                    ":fnv1a_text=" +
                    advance21_detail::hex64(
                        advance20_detail::fnv1a(
                            sequence.text)));
  }

  // Parse "<kind>:<id>[:key=value...]" exactly as
  // the advance33 merge does (ids contain ':').
  auto parse_event = [](const std::string& event,
                        std::string& kind, std::string& id) {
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
        if (id.find('=', colon) == std::string::npos) break;
        id = id.substr(0, colon);
      }
      return !id.empty() &&
             !advance22_detail::has_control_char(id) &&
             !advance22_detail::has_control_char(event);
    }
    return false;
  };

  std::vector<AiclTextSequenceDiffStepRow> rows;
  std::int64_t expand = 0, collapse = 0, prune = 0;
  std::int64_t deduped = 0, detail_only = 0, diff_total = 0;
  std::size_t text_cursor = 1;   // after the header
  std::size_t event_cursor = 0;  // merged events, in order
  for (std::int64_t s = 0; s < sequence.step_count; ++s) {
    const AiclEventMergeTextStep& step =
        sequence.steps[static_cast<std::size_t>(s)];
    const AiclNavDetailMergedPruneStep& prune_step =
        merge.prune.steps[static_cast<std::size_t>(s)];
    const std::string at = ":step_index=" + std::to_string(s) +
                           ":step=" + step.label;
    if (step.step_index != s || step.label != prune_step.label ||
        step.key != prune_step.key || step.event_count < 0 ||
        step.hash != advance20_detail::fnv1a(step.text))
      return refuse(prefix + "STEP_SHAPE" + at +
                    ":key=" + step.key +
                    ":events=" +
                    std::to_string(step.event_count));
    // Merged events of this step, in sequence order.
    std::vector<const AiclDetailDiffMergedEvent*> step_events;
    while (event_cursor < merge.events.size() &&
           merge.events[event_cursor].step_index == s) {
      step_events.push_back(&merge.events[event_cursor]);
      ++event_cursor;
    }
    if (static_cast<std::int64_t>(step_events.size()) !=
        step.event_count)
      return refuse(prefix + "STEP_EVENT_COUNT_DRIFT" + at +
                    ":text_step_events=" +
                    std::to_string(step.event_count) +
                    ":merged_events=" +
                    std::to_string(step_events.size()));
    const std::int64_t first_seq =
        step_events.empty() ? -1
                            : step_events.front()->sequence;
    const std::int64_t last_seq =
        step_events.empty() ? -1
                            : step_events.back()->sequence;
    if (step.first_sequence != first_seq ||
        step.last_sequence != last_seq)
      return refuse(prefix + "STEP_SEQUENCE_RANGE_DRIFT" + at +
                    ":declared=" +
                    std::to_string(step.first_sequence) +
                    ".." + std::to_string(step.last_sequence) +
                    ":merged=" + std::to_string(first_seq) +
                    ".." + std::to_string(last_seq));
    // Text block for this step: [STEP] header plus
    // provenance/verbatim pairs, exactly rebuilt.
    std::vector<std::string> want_lines;
    want_lines.push_back(
        "[STEP " + std::to_string(s) + "/" +
        std::to_string(sequence.step_count) + "] label=" +
        step.label + " key=" + step.key + " events=" +
        std::to_string(step_events.size()) + " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(first_seq) + ".." +
                   std::to_string(last_seq)) +
        " marker=" +
        (step_events.empty() ? std::string("[-]")
                             : std::string("[*]")));
    for (const AiclDetailDiffMergedEvent* e : step_events) {
      want_lines.push_back(
          "  seq=" + std::to_string(e->sequence) +
          " step_index=" + std::to_string(e->step_index) +
          " kind=" + e->kind +
          " marker=" + aicl_event_merge_marker(e->kind) +
          " sources=" + e->sources);
      want_lines.push_back("    event=" + e->event);
    }
    const std::vector<std::string> step_text_lines =
        advance26_detail::split_fixed_lines(step.text);
    if (step_text_lines.size() != want_lines.size() ||
        text_cursor + want_lines.size() + 2 >
            text_lines.size())
      return refuse(prefix + "STEP_TEXT_LINE_COUNT" + at +
                    ":step_lines=" +
                    std::to_string(step_text_lines.size()) +
                    ":expected=" +
                    std::to_string(want_lines.size()));
    for (std::size_t k = 0; k < want_lines.size(); ++k) {
      if (want_lines[k].size() > width ||
          trim_right(step_text_lines[k]) != want_lines[k] ||
          trim_right(text_lines[text_cursor + k]) !=
              want_lines[k])
        return refuse(prefix + "EVENT_TEXT_CORRESPONDENCE" +
                      at + ":line=" + std::to_string(k) +
                      ":text=\"" +
                      trim_right(text_lines[text_cursor + k]) +
                      "\":expected=\"" + want_lines[k] +
                      "\":event<->text one-to-one required");
    }
    text_cursor += want_lines.size();

    // Advance27 diff stream carried on this step.
    const AiclPanelExpansionDiff& diff =
        inputs[static_cast<std::size_t>(s)].merged.nav.diff;
    const bool has_diff = diff.hash != 0;
    if (has_diff && !diff.ok())
      return refuse(prefix + "DIFF_REFUSED" + at +
                    ":diff_error=" + diff.error);
    if (diff.ai_policy_widened || diff.a3_online_authorized)
      return refuse(prefix + "DIFF_POLICY_WIDENED" + at +
                    ":a3_online_authorized=false required");
    const std::int64_t step_diff_events =
        has_diff ? static_cast<std::int64_t>(
                       diff.expansion_changes.size())
                 : 0;
    if (!has_diff && !diff.expansion_changes.empty())
      return refuse(prefix + "DIFF_UNHASHED_CHANGES" + at +
                    ":changes=" +
                    std::to_string(
                        diff.expansion_changes.size()) +
                    ":diff_hash=0");
    {
      std::set<std::string> seen;
      for (const AiclPanelExpansionChange& change :
           diff.expansion_changes) {
        std::string kind, id;
        if (!parse_event(change.event, kind, id) ||
            kind != change.cause || id != change.id ||
            !seen.insert(kind + ":" + id).second)
          return refuse(prefix + "DIFF_EVENT_SHAPE" + at +
                        ":id=" + change.id +
                        ":cause=" + change.cause +
                        ":event=" + change.event);
      }
    }

    AiclTextSequenceDiffStepRow row;
    row.step_index = s;
    row.label = step.label;
    row.key = step.key;
    row.text_events =
        static_cast<std::int64_t>(step_events.size());
    row.diff_events = step_diff_events;
    row.first_sequence = first_seq;
    row.last_sequence = last_seq;
    row.hash = step.hash;
    std::int64_t last_diff_position = -1;
    for (std::size_t k = 0; k < step_events.size(); ++k) {
      const AiclDetailDiffMergedEvent& e = *step_events[k];
      const std::string eat =
          at + ":seq=" + std::to_string(e.sequence) +
          ":id=" + e.id;
      if (e.sequence !=
              static_cast<std::int64_t>(event_cursor) -
                  static_cast<std::int64_t>(
                      step_events.size()) +
                  static_cast<std::int64_t>(k) + 1 ||
          e.step_label != step.label || e.key != step.key ||
          e.detail_position != static_cast<std::int64_t>(k) ||
          aicl_event_merge_marker(e.kind).empty())
        return refuse(prefix + "EVENT_SHAPE" + eat +
                      ":kind=" + e.kind +
                      ":detail_position=" +
                      std::to_string(e.detail_position));
      std::string kind, id;
      if (!parse_event(e.event, kind, id) || kind != e.kind ||
          id != e.id)
        return refuse(prefix + "EVENT_PARSE_DRIFT" + eat +
                      ":kind=" + e.kind + ":event=" + e.event);
      if (e.kind == "ENTER_EXPAND") ++row.expand_events;
      if (e.kind == "ENTER_COLLAPSE") ++row.collapse_events;
      if (e.kind == "ENTER_TOGGLE_PRUNED") ++row.prune_events;
      if (e.sources == "both") {
        ++row.deduped_events;
        if (!has_diff || e.diff_position < 0 ||
            e.diff_position >= step_diff_events ||
            e.diff_position <= last_diff_position)
          return refuse(prefix + "DIFF_POSITION_DRIFT" + eat +
                        ":diff_position=" +
                        std::to_string(e.diff_position) +
                        ":diff_events=" +
                        std::to_string(step_diff_events) +
                        ":previous=" +
                        std::to_string(last_diff_position));
        last_diff_position = e.diff_position;
        const AiclPanelExpansionChange& change =
            diff.expansion_changes[static_cast<std::size_t>(
                e.diff_position)];
        if (change.event != e.event ||
            change.cause != e.kind || change.id != e.id)
          return refuse(prefix + "DIFF_EVENT_MISMATCH" + eat +
                        ":text_event=" + e.event +
                        ":diff_event=" + change.event +
                        ":diff_cause=" + change.cause +
                        ":diff_id=" + change.id);
      } else if (e.sources == "detail_transition") {
        ++row.detail_only_events;
        if (e.diff_position != -1 || has_diff)
          return refuse(prefix + "DETAIL_ONLY_WITH_DIFF" +
                        eat + ":diff_position=" +
                        std::to_string(e.diff_position) +
                        ":step_carried_diff=" +
                        (has_diff ? "true" : "false") +
                        ":detail-only events sit only on "
                        "steps that carried no diff");
      } else {
        return refuse(prefix + "EVENT_SOURCE_UNKNOWN" + eat +
                      ":sources=" + e.sources);
      }
    }
    if (row.deduped_events != step_diff_events)
      return refuse(prefix + "DIFF_COUNT_DRIFT" + at +
                    ":diff_events=" +
                    std::to_string(step_diff_events) +
                    ":deduped_text_events=" +
                    std::to_string(row.deduped_events) +
                    ":every diff event must appear exactly "
                    "once in the text");
    expand += row.expand_events;
    collapse += row.collapse_events;
    prune += row.prune_events;
    deduped += row.deduped_events;
    detail_only += row.detail_only_events;
    diff_total += step_diff_events;
    rows.push_back(std::move(row));
  }
  if (event_cursor != merge.events.size() ||
      text_cursor + 2 != text_lines.size())
    return refuse(prefix + "TEXT_TAIL_DRIFT:events_rendered=" +
                  std::to_string(event_cursor) +
                  ":events=" +
                  std::to_string(merge.events.size()) +
                  ":text_cursor=" +
                  std::to_string(text_cursor) +
                  ":lines=" + std::to_string(text_lines.size()));
  if (expand != sequence.expand_events ||
      collapse != sequence.collapse_events ||
      prune != sequence.prune_events ||
      deduped != sequence.deduped_events ||
      detail_only != sequence.detail_only_events ||
      diff_total != merge.diff_events ||
      diff_total != deduped)
    return refuse(prefix + "COUNT_DRIFT:expand=" +
                  std::to_string(expand) + "/" +
                  std::to_string(sequence.expand_events) +
                  ":collapse=" + std::to_string(collapse) +
                  "/" +
                  std::to_string(sequence.collapse_events) +
                  ":prune=" + std::to_string(prune) + "/" +
                  std::to_string(sequence.prune_events) +
                  ":deduped=" + std::to_string(deduped) +
                  "/" +
                  std::to_string(sequence.deduped_events) +
                  ":detail_only=" +
                  std::to_string(detail_only) + "/" +
                  std::to_string(
                      sequence.detail_only_events) +
                  ":diff=" + std::to_string(diff_total) +
                  "/" + std::to_string(merge.diff_events));

  std::vector<std::string> rendered;
  rendered.push_back(
      "[TEXT SEQUENCE x DIFF CROSS] steps=" +
      std::to_string(sequence.step_count) +
      " events=" + std::to_string(sequence.event_count) +
      " diff=" + std::to_string(diff_total) +
      " a3_online_authorized=false");
  for (const AiclTextSequenceDiffStepRow& row : rows)
    rendered.push_back(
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
                   std::to_string(row.last_sequence)));
  rendered.push_back(
      "sequence_hash=" +
      advance21_detail::hex64(sequence.sequence_hash) +
      " sequence_hash_reverified=true");
  rendered.push_back(
      "a3_online_authorized=false ai_policy_widened=false"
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

  out.steps = rows;
  out.step_count = sequence.step_count;
  out.event_count = sequence.event_count;
  out.diff_events = diff_total;
  out.deduped_events = deduped;
  out.detail_only_events = detail_only;
  out.expand_events = expand;
  out.collapse_events = collapse;
  out.prune_events = prune;
  out.sequence_hash = sequence.sequence_hash;
  out.text = text;
  out.line_count = static_cast<std::int64_t>(rendered.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const AiclTextSequenceDiffStepRow& row : rows)
    out.lines.push_back(
        "AICL_TEXT_SEQUENCE_DIFF_STEP step_index=" +
        std::to_string(row.step_index) + " step=" + row.label +
        " key=" + row.key +
        " text_events=" + std::to_string(row.text_events) +
        " diff_events=" + std::to_string(row.diff_events) +
        " expand=" + std::to_string(row.expand_events) +
        " collapse=" + std::to_string(row.collapse_events) +
        " prune=" + std::to_string(row.prune_events) +
        " deduped=" + std::to_string(row.deduped_events) +
        " detail_only=" +
        std::to_string(row.detail_only_events));
  out.lines.push_back(
      "AICL_TEXT_SEQUENCE_DIFF_CROSS_CHECK steps=" +
      std::to_string(out.step_count) +
      " events=" + std::to_string(out.event_count) +
      " diff_events=" + std::to_string(out.diff_events) +
      " deduped_events=" + std::to_string(out.deduped_events) +
      " detail_only_events=" +
      std::to_string(out.detail_only_events) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " width=" + std::to_string(cfg.width) +
      " sequence_hash=" +
      advance21_detail::hex64(out.sequence_hash) +
      " sequence_hash_reverified=true"
      " correspondence=event_text_diff_one_to_one"
      " ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: build the advance34 text
// sequence first (same width), then cross it
// against the diff stream carried on the inputs.
inline AiclTextSequenceDiffCrossCheck
build_aicl_text_sequence_diff_cross_check(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclTextSequenceDiffCrossConfig& cfg = {}) {
  const std::string prefix =
      "AICL_TEXT_SEQUENCE_DIFF_CROSS_CHECK_";
  if (cfg.ai_policy_widened) {
    AiclTextSequenceDiffCrossCheck out;
    out.error = prefix +
                "AI_POLICY_WIDENED:text/diff cross-check "
                "never widens AiPolicy (A3 unauthorized)";
    return out;
  }
  AiclEventMergeTextSequenceConfig sequence_cfg;
  sequence_cfg.width = cfg.width;
  sequence_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclEventMergeTextSequence sequence =
      build_aicl_event_merge_text_sequence(inputs,
                                           sequence_cfg);
  if (!sequence.ok()) {
    AiclTextSequenceDiffCrossCheck out;
    out.error = prefix + "SEQUENCE_REFUSED:" + sequence.error;
    return out;
  }
  return cross_check_aicl_text_sequence_diff_events(
      sequence, inputs, cfg);
}

// ============================ M11+ ==========================
// Advance34 merged report x advance31 five-segment
// hash chain, full segment verification.
struct ImportBatchMergedReportChainFullVerifyConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
  // Caller must assert the batch is a toy fixture,
  // never a formal asset; written into the text.
  bool toy_fixture_not_formal = true;
};

struct ImportBatchMergedReportChainSegmentRow {
  std::int64_t index = -1;
  std::string name;
  std::uint64_t prev_hash = 0;
  std::uint64_t hash = 0;
  std::int64_t payload_bytes = 0;
  bool link_ok = false;
  bool console_row_ok = false;
};

struct ImportBatchMergedReportChainFullVerify {
  std::string error;  // "" when report and chain agree
  std::vector<ImportBatchMergedReportChainSegmentRow>
      segments;  // empty on refusal, never partial
  std::int64_t segment_count = 0;  // 5 on success
  std::int64_t section_count = 0;  // 3 on success
  std::int64_t merged_line_count = 0;
  std::int64_t console_line_count = 0;  // 8
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::uint64_t merged_hash = 0;
  std::uint64_t report_hash = 0;  // re-verified
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  // Fixed-width verification summary; empty on
  // refusal (tamper any segment/section, no text).
  std::string text;
  std::int64_t line_count = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Re-parse one advance34 three-section report and
// re-verify every advance31 segment against it.
// Any tampered segment or report section refuses
// by name with no text and no segment rows.
inline ImportBatchMergedReportChainFullVerify
verify_import_batch_merged_report_chain_full(
    const ImportBatchMergedChainConsoleReport& report,
    const std::vector<ImportBatchHashChainSegment>& segments,
    const ImportBatchMergedReportChainFullVerifyConfig& cfg =
        {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchMergedReportChainFullVerify out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.segments.clear();
    out.segment_count = 0;
    out.section_count = 0;
    out.merged_line_count = 0;
    out.console_line_count = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.merged_hash = 0;
    out.report_hash = 0;
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.text.clear();
    out.line_count = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_MERGED_REPORT_CHAIN_FULL_VERIFY_";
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
      report.merged.formal_assets_present != 0 ||
      report.console.formal_assets_present != 0 ||
      !report.toy_fixture_not_formal)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:report=" +
                  std::to_string(
                      report.formal_assets_present) +
                  ":merged=" +
                  std::to_string(
                      report.merged.formal_assets_present) +
                  ":console=" +
                  std::to_string(
                      report.console.formal_assets_present) +
                  ":toy_fixture_not_formal=" +
                  bool_name(report.toy_fixture_not_formal) +
                  ":expected=0/0/0/true");
  if (report.chain_hash == 0 ||
      report.deterministic_hash == 0 ||
      report.merged_hash == 0 || report.report_hash == 0 ||
      report.text.empty() || report.line_count <= 0 ||
      report.console_line_count != 8 ||
      report.merged_line_count <= 0 ||
      report.console.rows.size() != 5 ||
      report.console.segment_count != 5 ||
      !report.console.verification.verified)
    return refuse(prefix + "REPORT_SHAPE:lines=" +
                  std::to_string(report.line_count) +
                  ":merged_lines=" +
                  std::to_string(report.merged_line_count) +
                  ":console_lines=" +
                  std::to_string(report.console_line_count) +
                  ":console_rows=" +
                  std::to_string(report.console.rows.size()) +
                  ":chain_hash=" +
                  advance21_detail::hex64(report.chain_hash));
  if (report.chain_hash != report.merged.chain_hash ||
      report.chain_hash != report.console.chain_hash ||
      report.deterministic_hash !=
          report.merged.deterministic_hash ||
      report.merged_hash != report.merged.merged_hash)
    return refuse(prefix + "REPORT_HASH_DISAGREE:chain=" +
                  advance21_detail::hex64(report.chain_hash) +
                  ":merged_chain=" +
                  advance21_detail::hex64(
                      report.merged.chain_hash) +
                  ":console_chain=" +
                  advance21_detail::hex64(
                      report.console.chain_hash));

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> lines =
      advance26_detail::split_fixed_lines(report.text);
  const std::int64_t want_lines =
      1 + 1 + report.merged_line_count + 1 + 8 + 1 + 1 + 1;
  if (static_cast<std::int64_t>(lines.size()) !=
          report.line_count ||
      report.line_count != want_lines)
    return refuse(prefix + "SECTION_LINE_COUNT:lines=" +
                  std::to_string(lines.size()) +
                  ":declared=" +
                  std::to_string(report.line_count) +
                  ":expected=" + std::to_string(want_lines) +
                  ":header+[1/3]+merged+[2/3]+console8+"
                  "[3/3]+report_hash+footer");
  for (const std::string& line : lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "REPORT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":report text width must equal "
                    "cfg.width");
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };
  const std::size_t merged_at = 2;
  const std::size_t console_section =
      merged_at +
      static_cast<std::size_t>(report.merged_line_count);
  const std::size_t console_at = console_section + 1;
  const std::size_t verdict_at = console_at + 8;
  const std::size_t report_hash_at = verdict_at + 1;
  auto section_drift = [&](const char* what,
                           const std::string& line) {
    return refuse(prefix + "SECTION_DRIFT:" + what +
                  ":line=\"" + trim_right(line) + "\"");
  };
  if (trim_right(lines[0]) !=
      "[MERGED+CONSOLE REPORT] workers=1,4 sections=3 "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0")
    return section_drift("header", lines[0]);
  if (trim_right(lines[1]) !=
      "[1/3 ADVANCE33 MERGED TEXT] lines=" +
          std::to_string(report.merged_line_count) +
          " merged_hash=" +
          advance21_detail::hex64(report.merged_hash))
    return section_drift("section_1_of_3", lines[1]);
  // The [1/3] section body is the advance33 merged
  // text verbatim, footer formal=0 included.
  {
    std::string merged_body;
    for (std::int64_t i = 0; i < report.merged_line_count;
         ++i) {
      merged_body +=
          lines[merged_at + static_cast<std::size_t>(i)];
      merged_body += '\n';
    }
    if (merged_body != report.merged.text)
      return refuse(prefix + "MERGED_SECTION_NOT_VERBATIM:"
                             "section_1_of_3 body differs "
                             "from the advance33 merged "
                             "text");
    if (lines[merged_at].rfind(
            "[CHAIN+DETERMINISTIC MERGED]", 0) != 0 ||
        lines[merged_at].find("formal_assets_present=0") ==
            std::string::npos ||
        lines[console_section - 1].rfind(
            "formal_assets_present=0 ", 0) != 0 ||
        lines[console_section - 1].find(
            "real_gpu=NOT_VERIFIED") == std::string::npos)
      return section_drift("merged_header_or_footer",
                           lines[merged_at]);
  }
  if (trim_right(lines[console_section]) !=
      "[2/3 ADVANCE32 CHAIN CONSOLE VERIFY ROWS] "
      "segments=5 link_ok=5 chain_hash=" +
          advance21_detail::hex64(report.chain_hash))
    return section_drift("section_2_of_3",
                         lines[console_section]);
  {
    std::string console_body;
    for (std::size_t i = 0; i < 8; ++i) {
      console_body += lines[console_at + i];
      console_body += '\n';
    }
    if (console_body != report.console.text ||
        lines[console_at].rfind(
            "[HASH CHAIN CONSOLE VERIFY]", 0) != 0 ||
        lines[console_at + 7].find("chain_verified=true") ==
            std::string::npos ||
        lines[console_at + 7].find(
            advance21_detail::hex64(report.chain_hash)) ==
            std::string::npos ||
        lines[console_at + 7].find(
            "formal_assets_present=0") == std::string::npos)
      return section_drift("console_body",
                           lines[console_at]);
  }
  if (trim_right(lines[verdict_at]) !=
      "[3/3 CONSOLIDATED VERDICT] chain_hash=" +
          advance21_detail::hex64(report.chain_hash) +
          " deterministic_hash=" +
          advance21_detail::hex64(report.deterministic_hash))
    return section_drift("section_3_of_3", lines[verdict_at]);
  if (trim_right(lines.back()) !=
      "formal_assets_present=0 toy_fixture_not_formal=true"
      " real_gpu=NOT_VERIFIED")
    return section_drift("footer_formal_assets_present_0",
                         lines.back());
  // report_hash re-verified from the text alone.
  {
    std::string preimage;
    for (std::size_t i = 0; i < report_hash_at; ++i) {
      preimage += lines[i];
      preimage += '\n';
    }
    const std::uint64_t recomputed =
        advance20_detail::fnv1a(preimage);
    const std::string want_hash_line =
        "report_hash=" + advance21_detail::hex64(recomputed) +
        " report_hash_scope=lines_before_this_line"
        " deterministic=" +
        bool_name(report.deterministic_verdict);
    if (recomputed != report.report_hash ||
        trim_right(lines[report_hash_at]) != want_hash_line)
      return refuse(prefix + "REPORT_HASH_DRIFT:struct=" +
                    advance21_detail::hex64(
                        report.report_hash) +
                    ":fnv1a_preimage=" +
                    advance21_detail::hex64(recomputed) +
                    ":hash_line=\"" +
                    trim_right(lines[report_hash_at]) + "\"");
    if (report.hash != advance20_detail::fnv1a(report.text))
      return refuse(prefix + "TEXT_HASH_DRIFT:struct=" +
                    advance21_detail::hex64(report.hash) +
                    ":fnv1a_text=" +
                    advance21_detail::hex64(
                        advance20_detail::fnv1a(report.text)));
  }

  // Advance31 chain: every segment re-verified
  // (name/order, prev linkage, payload, recomputed
  // hash, final == report chain_hash), first via
  // the advance31 verifier, then row by row here
  // against the [2/3] console rows.
  const ImportBatchHashChainVerification verified =
      verify_import_batch_hash_chain_segments(
          segments, report.chain_hash);
  if (!verified.ok() || !verified.verified ||
      verified.segment_count != 5 ||
      verified.chain_hash != report.chain_hash)
    return refuse(prefix + "SEGMENT_CHAIN_REFUSED:" +
                  verified.error);
  const std::vector<std::string>& names =
      import_batch_hash_chain_segment_names();
  std::vector<ImportBatchMergedReportChainSegmentRow> rows;
  std::uint64_t prev = kHashSeed;
  for (std::size_t i = 0; i < segments.size(); ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const std::string at = ":segment=" + std::to_string(i) +
                           ":name=" + seg.name;
    if (seg.name != names[i] || seg.payload.empty() ||
        advance22_detail::has_control_char(seg.payload) ||
        seg.prev_hash != prev ||
        seg.hash != import_batch_hash_chain_segment_hash(
                        seg.prev_hash, seg.name, seg.payload))
      return refuse(prefix + "SEGMENT_TAMPERED" + at +
                    ":expected_name=" + names[i] +
                    ":prev_hash=" +
                    advance21_detail::hex64(seg.prev_hash) +
                    ":expected_prev=" +
                    advance21_detail::hex64(prev) +
                    ":hash=" +
                    advance21_detail::hex64(seg.hash) +
                    ":recomputed=" +
                    advance21_detail::hex64(
                        import_batch_hash_chain_segment_hash(
                            seg.prev_hash, seg.name,
                            seg.payload)));
    const std::string& console_row = lines[console_at + 2 + i];
    const bool console_ok =
        console_row == report.console.rows[i] &&
        console_row.find(seg.name) != std::string::npos &&
        console_row.find(
            advance21_detail::hex64(seg.prev_hash)) !=
            std::string::npos &&
        console_row.find(advance21_detail::hex64(seg.hash)) !=
            std::string::npos &&
        console_row.find(" OK ") != std::string::npos &&
        console_row.find("payload_bytes=" +
                         std::to_string(seg.payload.size())) !=
            std::string::npos;
    if (!console_ok)
      return refuse(prefix + "CONSOLE_ROW_DISAGREE" + at +
                    ":row=\"" + trim_right(console_row) +
                    "\":segment prev/hash/name/OK/"
                    "payload_bytes must all ride the "
                    "[2/3] row");
    ImportBatchMergedReportChainSegmentRow row;
    row.index = static_cast<std::int64_t>(i);
    row.name = seg.name;
    row.prev_hash = seg.prev_hash;
    row.hash = seg.hash;
    row.payload_bytes =
        static_cast<std::int64_t>(seg.payload.size());
    row.link_ok = true;
    row.console_row_ok = true;
    rows.push_back(std::move(row));
    prev = seg.hash;
  }
  if (prev != report.chain_hash)
    return refuse(prefix + "FINAL_HASH_MISMATCH:chain_hash=" +
                  advance21_detail::hex64(prev) +
                  ":report_chain_hash=" +
                  advance21_detail::hex64(report.chain_hash));
  // Payload cross-fields: genesis + verdict footer
  // carry formal=0, deterministic_report carries
  // the report deterministic hash.
  if (segments[0].payload.find("formal_assets_present=0") ==
          std::string::npos ||
      segments[1].payload.find(
          "deterministic_hash=" +
          advance21_detail::hex64(
              report.deterministic_hash)) ==
          std::string::npos ||
      segments[4].payload.find("formal_assets_present=0") ==
          std::string::npos ||
      segments[4].payload.find("real_gpu=NOT_VERIFIED") ==
          std::string::npos ||
      segments[4].payload.find(
          std::string("deterministic=") +
          bool_name(report.deterministic_verdict)) ==
          std::string::npos)
    return refuse(prefix + "SEGMENT_PAYLOAD_CROSS_DRIFT:"
                           "genesis/verdict formal=0 and "
                           "deterministic_hash must agree "
                           "with the report");

  std::vector<std::string> rendered;
  rendered.push_back(
      "[MERGED REPORT x CHAIN FULL VERIFY] sections=3"
      " segments=5 formal_assets_present=0");
  for (const ImportBatchMergedReportChainSegmentRow& row :
       rows)
    rendered.push_back(
        "seg=" + std::to_string(row.index) + " " + row.name +
        " prev=" + advance21_detail::hex64(row.prev_hash) +
        " hash=" + advance21_detail::hex64(row.hash) +
        " OK bytes=" + std::to_string(row.payload_bytes));
  rendered.push_back(
      "chain_hash=" +
      advance21_detail::hex64(report.chain_hash) +
      " report_hash=" +
      advance21_detail::hex64(report.report_hash) +
      " report_hash_reverified=true");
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

  out.segments = rows;
  out.segment_count = 5;
  out.section_count = 3;
  out.merged_line_count = report.merged_line_count;
  out.console_line_count = report.console_line_count;
  out.chain_hash = report.chain_hash;
  out.deterministic_hash = report.deterministic_hash;
  out.merged_hash = report.merged_hash;
  out.report_hash = report.report_hash;
  out.deterministic_verdict = report.deterministic_verdict;
  out.per_run_hashes_equal = report.per_run_hashes_equal;
  out.toy_fixture_not_formal = true;
  out.formal_assets_present = 0;
  out.text = text;
  out.line_count = static_cast<std::int64_t>(rendered.size());
  out.hash = advance20_detail::fnv1a(out.text);
  for (const ImportBatchMergedReportChainSegmentRow& row :
       rows)
    out.lines.push_back(
        "M11_MERGED_REPORT_CHAIN_SEGMENT index=" +
        std::to_string(row.index) + " name=" + row.name +
        " prev_hash=" +
        advance21_detail::hex64(row.prev_hash) +
        " hash=" + advance21_detail::hex64(row.hash) +
        " payload_bytes=" + std::to_string(row.payload_bytes) +
        " link_ok=true console_row_ok=true");
  out.lines.push_back(
      "M11_MERGED_REPORT_CHAIN_FULL_VERIFY workers=1,4"
      " sections=3 segments=5 link_ok=5 console_rows_ok=5"
      " width=" + std::to_string(cfg.width) +
      " report_lines=" + std::to_string(report.line_count) +
      " merged_lines=" + std::to_string(out.merged_line_count) +
      " console_lines=" +
      std::to_string(out.console_line_count) +
      " chain_hash=" + advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " merged_hash=" + advance21_detail::hex64(out.merged_hash) +
      " report_hash=" + advance21_detail::hex64(out.report_hash) +
      " report_hash_reverified=true"
      " verify_text_hash=" + advance21_detail::hex64(out.hash) +
      " deterministic=" + bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Reports overload: build the advance34 merged
// report and the advance31 hash chain from the
// same workers={1,4} reports, cross their chain
// hashes, then full-verify. Any other worker set
// refuses by name with no text.
inline ImportBatchMergedReportChainFullVerify
verify_import_batch_merged_report_chain_full(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchMergedReportChainFullVerifyConfig& cfg =
        {}) {
  auto refuse = [](const std::string& error) {
    ImportBatchMergedReportChainFullVerify out;
    out.error = error;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_MERGED_REPORT_CHAIN_FULL_VERIFY_";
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
  report_cfg.formal_assets_present = cfg.formal_assets_present;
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
    return refuse(prefix + "CHAIN_REPORT_DISAGREE:"
                           "chain_hash=" +
                  advance21_detail::hex64(chain.chain_hash) +
                  ":report_chain_hash=" +
                  advance21_detail::hex64(report.chain_hash) +
                  ":segments=" +
                  std::to_string(chain.segments.size()) +
                  ":formal_assets_present=" +
                  std::to_string(chain.formal_assets_present));
  return verify_import_batch_merged_report_chain_full(
      report, chain.segments, cfg);
}

}  // namespace wf::milestone
