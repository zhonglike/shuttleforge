// Shuttleforge M8-M11 advance, thirty-first cut
// (2026-12-26, based on advance30). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, beach class --
//      run_vbv_rotate_beach_encode() is the advance29
//      rotation at index 2 (beach_v17, the class
//      after advance30's camera_motion). The beach
//      peak rule falls back to default_2m (bitrate
//      2000000, maxrate 2400000, bufsize 600000):
//      the VBV bound 3000000 equals the 3000000
//      window cap, so guarantees_window_cap is true,
//      written out explicitly and checked both
//      against the bound and against the dry
//      category summary (advance29 dual check); a
//      guarantees=false claim, the tight_2p5m
//      profile or any other profile refuses by
//      name. The frame source must disclose itself
//      derived/synthetic AND carry the
//      not_fresh_per_frame_rerender token: this
//      cut's frames are derived/synthetic, never a
//      fresh per-frame re-render, never the
//      original beach_v17 frames and never an
//      implied capture. real_encode is explicit as
//      in advance29/30 (true requires
//      ffmpeg+libx264, false requires
//      observation_replay; the demo runs the real
//      ffmpeg encode, the unit test replays an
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
//  M10+: two-tamper audit JSON, multi-localized --
//      render_av_offset_svg_batch_two_tamper_audit_
//      json() extends the advance27 single-localized
//      audit JSON shape to the advance30 two-
//      document localization: fixed key order
//      (schema, document_count, localized_count,
//      localized[{id,file,path,index_position,
//      tamper_offset}...], mismatched, unaffected,
//      tamper_error, stages[], audit[],
//      verify_hash, peak_bucket_index_rederived,
//      real_gpu), localized entries in index order.
//      The chain is re-validated strictly before
//      any byte is emitted (exact stage list, two
//      distinct localized ids at strictly increasing
//      index positions matching the audit rows and
//      the exported index entries, exactly those
//      rows mismatched with changed hashes, every
//      neighbour matching, match-flag/hash/bytes
//      consistency, tamper offsets inside their
//      documents, tamper_error naming the first
//      localized id, clean/restored/reverified hash
//      agreement); any forged or inconsistent field
//      refuses by name with empty JSON and no lines
//      (no half-finished audit). The rendered key
//      order is also self-checked before return.
//      Pure data; real vsync / GPU / audio
//      NOT_VERIFIED.
//
//  AICL+: nav sequence + error-detail merged text --
//      build_aicl_nav_detail_merged_sequence() runs
//      the advance30 marker+keyboard-nav sequence
//      and, per step, merges the advance24 error-
//      detail expansion blocks for exactly the
//      expanded rows under that step's marker panel
//      text (one merged text per step, plus one
//      whole-sequence merged text). The caller
//      supplies the detail inputs (rollback state /
//      active version, never inferred) and the
//      expected detail id set in panel order; a
//      missing input for an expanded row, an extra
//      input for a collapsed row, a duplicate, an
//      expected-set mismatch or a refused detail
//      render refuses the whole sequence by name
//      with no partial steps/text. Detail blocks
//      and detail summary lines are asserted per
//      expanded row in panel order (header id,
//      named error, rollback state); a step with no
//      expansion carries an explicit expanded=0
//      detail section, never invented detail. The
//      demo drives it from real .aicl files (three
//      packages) through the real poll + keyboard
//      navigation + Enter toggle path. AiPolicy is
//      never widened, A3 online channel still
//      unauthorized (a3_online_authorized=false),
//      not done, no GUI.
//
//  M11+: event-stream merge + deterministic hash
//      chain -- render_import_batch_progress_
//      stream_hash_chain() takes the workers=1 and
//      workers=4 progress reports of one batch (the
//      demo produces them with the real std::thread
//      pool, twice, and asserts the canonical hash
//      and the chain hash agree across both full
//      rounds), renders the advance30 dual-text +
//      progress-stream merge, and chains five
//      deterministic segments (genesis canonical
//      hash, deterministic report hash, per-run
//      stream kind counts, terminal table, verdict
//      footer) where each segment hash mixes the
//      previous segment hash, the segment name and
//      its payload. Live event order is excluded
//      from every payload, so the chain hash is a
//      deterministic record, not a live-order
//      fingerprint. verify_import_batch_hash_
//      chain_segments() recomputes the linkage: a
//      tampered payload, prev-hash, segment hash,
//      order, count or final hash refuses by name
//      naming the segment, with no lines. Differing
//      canonical hashes / counts / terminal tables
//      render deterministic=false, never softened;
//      a nonzero formal count or a worker set other
//      than {1,4} refuses by name with no text.
//      formal_assets_present=0 footer stays the
//      last line of the merged text. Pure text over
//      caller reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance30.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, beach_v17 class,
// default_2m peak fallback pinned, guarantees=true.
inline constexpr std::int64_t kVbvRotateBeachBitrateBps =
    2'000'000;
inline constexpr std::int64_t kVbvRotateBeachMaxrateBps =
    2'400'000;
inline constexpr std::int64_t kVbvRotateBeachBufsizeBits =
    600'000;
// maxrate + bufsize = 3000000 == window cap.
inline constexpr std::int64_t kVbvRotateBeachBoundBps =
    kVbvRotateBeachMaxrateBps + kVbvRotateBeachBufsizeBits;
inline constexpr const char* kVbvRotateBeachProfile =
    "default_2m";
inline constexpr const char* kVbvRotateBeachNotFreshToken =
    "not_fresh_per_frame_rerender";

struct VbvRotateBeachEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 2
  std::string profile_name = kVbvRotateBeachProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always true on a judged result: bound == cap.
  // False only on refusal (no verdict at all).
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotateBeachBoundBps;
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
// default_2m (peak fallback). Profile/guarantees/
// disclosure shape refuses by name here; everything
// else (dry batch, category, encoder honesty,
// guarantees dual check against bound AND dry
// summary, held verdict) is the advance29 layer at
// rotation index 2, wrapped by name.
inline VbvRotateBeachEncode run_vbv_rotate_beach_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotateBeachEncode out;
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
  const std::string prefix = "M9_ROTATE_BEACH_ENCODE_";
  if (vbv_rotate_category(2) != "beach_v17")
    return refuse(prefix + "ROTATION_DRIFT:index=2:selected=" +
                  vbv_rotate_category(2) +
                  ":expected=beach_v17");
  if (obs.category != "beach_v17")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=2:selected=beach_v17"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotateBeachBitrateBps ||
      obs.maxrate_bps != kVbvRotateBeachMaxrateBps ||
      obs.bufsize_bits != kVbvRotateBeachBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotateBeachProfile) +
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
                           ":bound_within_cap=true"
                           ":guarantees_window_cap=true");
  // Frame disclosure: derived/synthetic (advance29
  // re-checks) plus the explicit not-fresh token; a
  // fresh-rerender claim on this path refuses.
  if (obs.frame_source.find("per_frame_rerender") !=
          std::string::npos &&
      obs.frame_source.find(kVbvRotateBeachNotFreshToken) ==
          std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_FRESH_CLAIM:frame_"
                           "source=" +
                  obs.frame_source +
                  ":this cut is derived/synthetic, never a "
                  "fresh per-frame re-render");
  if (obs.frame_source.find(kVbvRotateBeachNotFreshToken) ==
      std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  obs.frame_source +
                  ":must carry derived/synthetic and " +
                  kVbvRotateBeachNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 2, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "beach_v17" ||
      rotate.rotation_index != 2 ||
      rotate.vbv_bound_bps != kVbvRotateBeachBoundBps ||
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
      "M9_ROTATE_BEACH_ENCODE rotation_index=2"
      " selected_category=beach_v17"
      " profile=default_2m peak_fallback=true frame_source=" +
      obs.frame_source +
      " fresh_per_frame_rerender=false"
      " original_beach_v17_frames=false"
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
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=true
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Two-tamper audit JSON with multi-localized entries.
inline constexpr const char*
    kAvOffsetSvgBatchTwoTamperAuditSchema =
        "wf.m10.svg_batch_tamper_audit_multi.v1";

struct AvOffsetSvgBatchLocalizedEntry {
  std::string id;
  std::string file;
  std::string path;
  std::int64_t index_position = -1;
  std::int64_t tamper_offset = -1;
};

struct AvOffsetSvgBatchTwoTamperAuditJson {
  std::string error;  // "" when the audit rendered
  std::string json;   // empty on refusal, never partial
  std::int64_t document_count = 0;
  // Index order, exactly the two localized documents.
  std::vector<AvOffsetSvgBatchLocalizedEntry> localized;
  std::int64_t mismatched = 0;   // 2 on success
  std::int64_t unaffected = 0;   // documents - 2
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over json bytes
  bool ok() const { return error.empty(); }
};

// Render one advance30 two-tamper chain as the
// multi-localized audit JSON. Fixed key order,
// built by hand (see cut header). The chain is
// re-validated strictly before any byte is emitted;
// a forged/inconsistent chain refuses by name with
// empty JSON and no lines.
inline AvOffsetSvgBatchTwoTamperAuditJson
render_av_offset_svg_batch_two_tamper_audit_json(
    const AvOffsetSvgBatchTwoTamperChain& chain) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  AvOffsetSvgBatchTwoTamperAuditJson out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.json.clear();
    out.document_count = 0;
    out.localized.clear();
    out.mismatched = 0;
    out.unaffected = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_TWO_TAMPER_AUDIT_JSON_";
  if (!chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" + chain.error);
  const std::vector<std::string> want_stages = {
      "export",       "index",
      "verify_clean", "document_tamper_x2",
      "verify_refused", "tamper_localized_x2",
      "document_restore_x2", "verify_restored",
      "reverify"};
  if (chain.stages != want_stages)
    return refuse(prefix + "STAGES_UNEXPECTED:stages=" +
                  std::to_string(chain.stages.size()) +
                  ":expected=9");
  if (chain.audit.size() < 3)
    return refuse(prefix + "AUDIT_TOO_SMALL:documents=" +
                  std::to_string(chain.audit.size()) +
                  ":minimum=3");
  if (chain.document_count !=
          static_cast<std::int64_t>(chain.audit.size()) ||
      chain.exported.entries.size() != chain.audit.size())
    return refuse(prefix + "DOCUMENT_COUNT_MISMATCH:declared=" +
                  std::to_string(chain.document_count) +
                  ":audit=" +
                  std::to_string(chain.audit.size()) +
                  ":exported=" +
                  std::to_string(
                      chain.exported.entries.size()));
  if (chain.localized_ids.size() != 2 ||
      chain.localized_index_positions.size() != 2 ||
      chain.tamper_offsets.size() != 2)
    return refuse(prefix + "LOCALIZED_COUNT_INVALID:ids=" +
                  std::to_string(chain.localized_ids.size()) +
                  ":positions=" +
                  std::to_string(
                      chain.localized_index_positions.size()) +
                  ":offsets=" +
                  std::to_string(chain.tamper_offsets.size()) +
                  ":expected=2/2/2");
  if (chain.localized_ids[0].empty() ||
      chain.localized_ids[1].empty() ||
      chain.localized_ids[0] == chain.localized_ids[1])
    return refuse(prefix + "LOCALIZED_ID_INVALID:ids=" +
                  chain.localized_ids[0] + "," +
                  chain.localized_ids[1] +
                  ":two distinct ids required");
  if (chain.mismatched_ids != chain.localized_ids)
    return refuse(prefix + "MISMATCHED_SET_UNEXPECTED:"
                           "mismatched_count=" +
                  std::to_string(chain.mismatched_ids.size()) +
                  ":localized=" + chain.localized_ids[0] +
                  "," + chain.localized_ids[1]);
  if (chain.mismatched != 2 ||
      chain.unaffected != chain.document_count - 2)
    return refuse(prefix + "COUNTS_UNEXPECTED:mismatched=" +
                  std::to_string(chain.mismatched) +
                  ":unaffected=" +
                  std::to_string(chain.unaffected) +
                  ":documents=" +
                  std::to_string(chain.document_count) +
                  ":expected=2/" +
                  std::to_string(chain.document_count - 2));
  if (chain.localized_index_positions[0] < 0 ||
      chain.localized_index_positions[1] <=
          chain.localized_index_positions[0] ||
      chain.localized_index_positions[1] >=
          chain.document_count)
    return refuse(prefix + "LOCALIZED_POSITIONS_INVALID:"
                           "positions=" +
                  std::to_string(
                      chain.localized_index_positions[0]) +
                  "," +
                  std::to_string(
                      chain.localized_index_positions[1]) +
                  ":expected=strictly_increasing_in_range");
  const std::string want_tamper_error =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" +
      chain.localized_ids[0];
  if (chain.tamper_error.rfind(want_tamper_error, 0) != 0)
    return refuse(prefix + "TAMPER_ERROR_UNEXPECTED:expected=" +
                  want_tamper_error +
                  ":actual=" + chain.tamper_error);
  if (!chain.clean.ok() || !chain.restored.ok() ||
      !chain.reverified.ok() ||
      chain.clean.hash != chain.restored.hash ||
      chain.clean.hash != chain.reverified.hash ||
      chain.clean.documents.size() != chain.audit.size() ||
      chain.reverified.documents.size() !=
          chain.audit.size())
    return refuse(prefix + "VERIFY_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(chain.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(chain.restored.hash) +
                  ":reverified=" +
                  advance21_detail::hex64(
                      chain.reverified.hash));

  const std::set<std::string> localized_set(
      chain.localized_ids.begin(), chain.localized_ids.end());
  std::set<std::string> ids;
  std::int64_t mismatched = 0;
  std::vector<AvOffsetSvgBatchLocalizedEntry> localized;
  for (std::size_t i = 0; i < chain.audit.size(); ++i) {
    const AvOffsetSvgBatchDocumentAudit& a = chain.audit[i];
    const AvOffsetSvgBatchEntry& e = chain.exported.entries[i];
    const std::string at = ":index=" + std::to_string(i) +
                           ":id=" + a.id;
    if (a.id.empty() || a.file_name.empty() ||
        a.path.empty() ||
        advance22_detail::has_control_char(a.id) ||
        advance22_detail::has_control_char(a.file_name) ||
        advance22_detail::has_control_char(a.path))
      return refuse(prefix + "AUDIT_ROW_SHAPE" + at);
    if (!ids.insert(a.id).second)
      return refuse(prefix + "AUDIT_ID_DUPLICATE" + at);
    if (a.index_position != static_cast<std::int64_t>(i))
      return refuse(prefix + "AUDIT_INDEX_POSITION" + at +
                    ":declared=" +
                    std::to_string(a.index_position));
    // Audit row must agree with the exported index
    // entry at the same position (no forged rows).
    if (e.id != a.id || e.file_name != a.file_name ||
        e.bytes != a.expected_bytes ||
        e.hash != a.expected_hash)
      return refuse(prefix + "AUDIT_INDEX_ENTRY_MISMATCH" +
                    at + ":index_id=" + e.id +
                    ":index_file=" + e.file_name);
    if (a.expected_bytes <= 0 || a.actual_bytes <= 0)
      return refuse(prefix + "AUDIT_BYTES_INVALID" + at +
                    ":expected=" +
                    std::to_string(a.expected_bytes) +
                    ":actual=" +
                    std::to_string(a.actual_bytes));
    const bool hash_match = a.actual_hash == a.expected_hash;
    const bool bytes_match =
        a.actual_bytes == a.expected_bytes;
    if (a.matches != (hash_match && bytes_match))
      return refuse(prefix + "AUDIT_MATCH_FLAG_INCONSISTENT" +
                    at + ":match=" + bool_name(a.matches) +
                    ":hash_match=" + bool_name(hash_match) +
                    ":bytes_match=" + bool_name(bytes_match));
    const bool is_localized = localized_set.count(a.id) != 0;
    if (is_localized && a.matches)
      return refuse(prefix + "LOCALIZED_ROW_MATCHES" + at);
    if (!is_localized && !a.matches)
      return refuse(prefix + "NEIGHBOUR_MISMATCHED" + at +
                    ":localized=" + chain.localized_ids[0] +
                    "," + chain.localized_ids[1]);
    if (is_localized && hash_match)
      return refuse(prefix + "LOCALIZED_HASH_UNCHANGED" + at);
    if (!a.matches) ++mismatched;
  }
  if (mismatched != 2)
    return refuse(prefix + "MISMATCHED_COUNT:count=" +
                  std::to_string(mismatched) +
                  ":expected=2");
  // Localized entries in index order, each pinned to
  // its audit row and tamper offset.
  for (std::size_t k = 0; k < 2; ++k) {
    const std::int64_t pos =
        chain.localized_index_positions[k];
    const AvOffsetSvgBatchDocumentAudit& a =
        chain.audit[static_cast<std::size_t>(pos)];
    if (a.id != chain.localized_ids[k] || a.matches)
      return refuse(prefix + "LOCALIZED_ROW_DRIFT:slot=" +
                    std::to_string(k) + ":id=" + a.id +
                    ":expected_id=" + chain.localized_ids[k] +
                    ":index_position=" + std::to_string(pos));
    const std::int64_t offset = chain.tamper_offsets[k];
    if (offset < 0 || offset >= a.expected_bytes)
      return refuse(prefix + "TAMPER_OFFSET_INVALID:id=" +
                    a.id + ":tamper_offset=" +
                    std::to_string(offset) +
                    ":expected_bytes=" +
                    std::to_string(a.expected_bytes));
    AvOffsetSvgBatchLocalizedEntry entry;
    entry.id = a.id;
    entry.file = a.file_name;
    entry.path = a.path;
    entry.index_position = pos;
    entry.tamper_offset = offset;
    localized.push_back(std::move(entry));
  }

  out.document_count = chain.document_count;
  out.localized = localized;
  out.mismatched = mismatched;
  out.unaffected = out.document_count - mismatched;
  std::string json = "{\"schema\":\"";
  json += kAvOffsetSvgBatchTwoTamperAuditSchema;
  json += "\",\"document_count\":" +
          std::to_string(out.document_count) +
          ",\"localized_count\":2,\"localized\":[";
  for (std::size_t k = 0; k < localized.size(); ++k) {
    const AvOffsetSvgBatchLocalizedEntry& e = localized[k];
    if (k > 0) json += ",";
    json += "{\"id\":\"" +
            advance22_detail::json_escape(e.id) +
            "\",\"file\":\"" +
            advance22_detail::json_escape(e.file) +
            "\",\"path\":\"" +
            advance22_detail::json_escape(e.path) +
            "\",\"index_position\":" +
            std::to_string(e.index_position) +
            ",\"tamper_offset\":" +
            std::to_string(e.tamper_offset) + "}";
  }
  json += "],\"mismatched\":" + std::to_string(out.mismatched) +
          ",\"unaffected\":" + std::to_string(out.unaffected) +
          ",\"tamper_error\":\"" +
          advance22_detail::json_escape(chain.tamper_error) +
          "\",\"stages\":[";
  for (std::size_t i = 0; i < chain.stages.size(); ++i) {
    if (i > 0) json += ",";
    json += "\"" +
            advance22_detail::json_escape(chain.stages[i]) +
            "\"";
  }
  json += "],\"audit\":[";
  for (std::size_t i = 0; i < chain.audit.size(); ++i) {
    const AvOffsetSvgBatchDocumentAudit& a = chain.audit[i];
    if (i > 0) json += ",";
    json += "{\"id\":\"" +
            advance22_detail::json_escape(a.id) +
            "\",\"file\":\"" +
            advance22_detail::json_escape(a.file_name) +
            "\",\"path\":\"" +
            advance22_detail::json_escape(a.path) +
            "\",\"index_position\":" +
            std::to_string(a.index_position) +
            ",\"match\":" + bool_name(a.matches) +
            ",\"expected_hash\":\"" +
            advance21_detail::hex64(a.expected_hash) +
            "\",\"actual_hash\":\"" +
            advance21_detail::hex64(a.actual_hash) +
            "\",\"expected_bytes\":" +
            std::to_string(a.expected_bytes) +
            ",\"actual_bytes\":" +
            std::to_string(a.actual_bytes) + "}";
  }
  json += "],\"verify_hash\":\"" +
          advance21_detail::hex64(chain.clean.hash) +
          "\",\"peak_bucket_index_rederived\":false"
          ",\"real_gpu\":\"NOT_VERIFIED\"}\n";
  // Fixed key order self-check: top-level keys must
  // appear in exactly the documented order.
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
      const std::size_t found = json.find(key, at);
      if (found == std::string::npos)
        return refuse(prefix + "KEY_ORDER_DRIFT:key=" + key);
      at = found + std::string(key).size();
    }
  }
  out.json = json;
  out.hash = advance20_detail::fnv1a(out.json);
  out.lines.push_back(
      "M10_SVG_BATCH_TWO_TAMPER_AUDIT_JSON schema=" +
      std::string(kAvOffsetSvgBatchTwoTamperAuditSchema) +
      " documents=" + std::to_string(out.document_count) +
      " localized_count=2 localized_ids=" + localized[0].id +
      "," + localized[1].id + " localized_index_positions=" +
      std::to_string(localized[0].index_position) + "," +
      std::to_string(localized[1].index_position) +
      " tamper_offsets=" +
      std::to_string(localized[0].tamper_offset) + "," +
      std::to_string(localized[1].tamper_offset) +
      " mismatched=" + std::to_string(out.mismatched) +
      " unaffected=" + std::to_string(out.unaffected) +
      " json_bytes=" + std::to_string(out.json.size()) +
      " audit_hash=" + advance21_detail::hex64(out.hash) +
      " verify_hash=" +
      advance21_detail::hex64(chain.clean.hash) +
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  return out;
}

// ============================ AICL+ =========================
// Nav sequence with error-detail blocks merged under
// each step's marker panel text.
struct AiclNavDetailMergedStepInput {
  AiclMarkerKeyboardNavStepInput nav;
  // Detail inputs for exactly the expanded rows of
  // this step (rollback state caller-supplied).
  std::vector<AiclPanelErrorDetailInput> detail_inputs;
  // Caller expectation: detail ids in panel order,
  // must equal the step's expanded set.
  std::vector<std::string> expected_detail_ids;
};

struct AiclNavDetailMergedStep {
  std::string label;
  std::string key;
  AiclMarkerKeyboardNavStep nav_step;
  AiclPanelExpandedCursorText detail;
  std::vector<std::string> detail_ids;    // panel order
  std::vector<std::string> detail_lines;  // panel order
  // Marker panel text, then the detail section:
  // header, one ERROR DETAIL block per expanded
  // row (advance24 lines verbatim), footer. Every
  // line exactly cfg.width. Empty on refusal.
  std::string merged_text;
  std::uint64_t merged_hash = 0;  // FNV-1a over merged
};

struct AiclNavDetailMergedSequenceConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclNavDetailMergedSequence {
  std::string error;  // "" when every step asserted
  AiclMarkerKeyboardNavSequence nav_sequence;
  std::vector<AiclNavDetailMergedStep> steps;
  std::int64_t step_count = 0;
  std::int64_t detail_steps = 0;   // expanded > 0
  std::int64_t detail_blocks = 0;  // total blocks
  std::int64_t max_expanded = 0;
  // Whole-sequence merged text: per-step header line
  // plus that step's merged text, in step order.
  std::string merged_text;  // empty on refusal
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Advance30 nav validation first (marker/glyph/
// focus/transition assertions), then per-step
// detail merge. All-or-nothing: the first refusing
// step refuses the whole sequence by name (step
// label + index + inner error / expected vs
// actual), no partial steps or text.
inline AiclNavDetailMergedSequence
build_aicl_nav_detail_merged_sequence(
    const std::vector<AiclNavDetailMergedStepInput>& inputs,
    const AiclNavDetailMergedSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  AiclNavDetailMergedSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.nav_sequence = AiclMarkerKeyboardNavSequence{};
    out.steps.clear();
    out.step_count = 0;
    out.detail_steps = 0;
    out.detail_blocks = 0;
    out.max_expanded = 0;
    out.merged_text.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_NAV_DETAIL_MERGED_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:nav detail merged "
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
  std::vector<AiclMarkerKeyboardNavStepInput> nav_inputs;
  nav_inputs.reserve(inputs.size());
  for (const AiclNavDetailMergedStepInput& in : inputs)
    nav_inputs.push_back(in.nav);
  AiclMarkerKeyboardNavSequenceConfig nav_cfg;
  nav_cfg.width = cfg.width;
  AiclMarkerKeyboardNavSequence nav_seq =
      build_aicl_marker_keyboard_nav_sequence(nav_inputs,
                                              nav_cfg);
  if (!nav_seq.ok())
    return refuse(prefix + "NAV_SEQUENCE_REFUSED:" +
                  nav_seq.error);
  if (nav_seq.ai_policy_widened ||
      nav_seq.a3_online_authorized ||
      nav_seq.steps.size() != inputs.size())
    return refuse(prefix + "NAV_SEQUENCE_SHAPE:steps=" +
                  std::to_string(nav_seq.steps.size()) +
                  ":inputs=" +
                  std::to_string(inputs.size()));

  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::string merged_all;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclNavDetailMergedStepInput& in = inputs[i];
    const AiclMarkerKeyboardNavStep& nav_step =
        nav_seq.steps[i];
    const std::string at = ":step=" + in.nav.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + in.nav.key;
    const std::vector<std::string>& expanded =
        nav_step.expanded_ids;  // panel order
    if (in.expected_detail_ids != expanded)
      return refuse(prefix + "EXPECTED_DETAIL_MISMATCH" + at +
                    ":expected=" +
                    join_ids(in.expected_detail_ids) +
                    ":expanded=" + join_ids(expanded));
    // Detail inputs must cover exactly the expanded
    // set: no missing, no extra, no duplicate.
    std::set<std::string> input_ids;
    for (const AiclPanelErrorDetailInput& d :
         in.detail_inputs) {
      if (!input_ids.insert(d.row_id).second)
        return refuse(prefix + "DETAIL_INPUT_DUPLICATE" + at +
                      ":id=" + d.row_id);
      if (std::find(expanded.begin(), expanded.end(),
                    d.row_id) == expanded.end())
        return refuse(prefix + "DETAIL_INPUT_EXTRA" + at +
                      ":id=" + d.row_id +
                      ":expanded=" + join_ids(expanded) +
                      ":collapsed rows carry no detail");
    }
    for (const std::string& id : expanded)
      if (input_ids.count(id) == 0)
        return refuse(prefix + "DETAIL_INPUT_MISSING" + at +
                      ":id=" + id +
                      ":rollback_state_not_registered");
    // Advance24 detail render over the same rows /
    // selection / focus the nav step asserted.
    AiclPanelExpandedCursorConfig detail_cfg;
    detail_cfg.width = cfg.width;
    AiclPanelExpandedCursorText detail =
        render_aicl_panel_expanded_cursor_text(
            in.nav.rows, in.nav.selected_id,
            nav_step.focused_after, in.detail_inputs,
            detail_cfg);
    if (!detail.ok())
      return refuse(prefix + "DETAIL_RENDER_REFUSED" + at +
                    ":" + detail.error);
    if (detail.ai_policy_widened ||
        detail.expanded_count !=
            static_cast<std::int64_t>(expanded.size()) ||
        detail.detail_lines.size() != expanded.size() ||
        detail.focused_id != nav_step.focused_after ||
        detail.selected_id != in.nav.selected_id)
      return refuse(prefix + "DETAIL_SHAPE" + at +
                    ":expanded_count=" +
                    std::to_string(detail.expanded_count) +
                    ":detail_lines=" +
                    std::to_string(detail.detail_lines.size()) +
                    ":expected=" +
                    std::to_string(expanded.size()));
    for (std::size_t k = 0; k < expanded.size(); ++k) {
      const std::string want =
          "AICL_PANEL_ERROR_DETAIL id=" + expanded[k] + " ";
      if (detail.detail_lines[k].rfind(want, 0) != 0 ||
          detail.detail_lines[k].find(
              "ai_policy_widened=false") ==
              std::string::npos)
        return refuse(prefix + "DETAIL_LINE_MISMATCH" + at +
                      ":slot=" + std::to_string(k) +
                      ":expected_prefix=" + want);
    }
    // Extract the ERROR DETAIL blocks verbatim from
    // the advance24 text, in panel order.
    std::vector<std::string> block_lines;
    std::vector<std::string> block_ids;
    {
      std::size_t pos = 0;
      bool in_block = false;
      while (pos < detail.text.size()) {
        const std::size_t nl = detail.text.find('\n', pos);
        if (nl == std::string::npos) break;
        const std::string line =
            detail.text.substr(pos, nl - pos);
        pos = nl + 1;
        if (line.rfind("  +-- ERROR DETAIL id=", 0) == 0) {
          if (in_block)
            return refuse(prefix + "DETAIL_BLOCK_UNCLOSED" +
                          at);
          in_block = true;
          const std::size_t id_begin = 22;
          const std::size_t id_end =
              line.find(' ', id_begin);
          block_ids.push_back(
              line.substr(id_begin, id_end - id_begin));
          block_lines.push_back(line);
        } else if (in_block) {
          block_lines.push_back(line);
          if (line.rfind("  +-- id=", 0) == 0)
            in_block = false;
        }
      }
      if (in_block)
        return refuse(prefix + "DETAIL_BLOCK_UNCLOSED" + at);
    }
    if (block_ids != expanded)
      return refuse(prefix + "DETAIL_BLOCK_ORDER" + at +
                    ":blocks=" + join_ids(block_ids) +
                    ":expanded=" + join_ids(expanded));
    for (const std::string& line : block_lines)
      if (line.size() != width)
        return refuse(prefix + "DETAIL_BLOCK_WIDTH" + at +
                      ":width=" +
                      std::to_string(line.size()) +
                      ":expected=" + std::to_string(width));

    AiclNavDetailMergedStep step;
    step.label = in.nav.label;
    step.key = in.nav.key;
    step.detail_ids = expanded;
    step.detail_lines = detail.detail_lines;
    std::string merged = nav_step.marker_text.text;
    if (merged.empty() || merged.back() != '\n')
      return refuse(prefix + "MARKER_TEXT_SHAPE" + at);
    merged += fit_width(
        "[ERROR DETAIL EXPANSION] step=" + in.nav.label +
            " key=" + in.nav.key + " expanded=" +
            std::to_string(expanded.size()) +
            " detail_ids=" + join_ids(expanded),
        width);
    merged += '\n';
    for (const std::string& line : block_lines) {
      merged += line;
      merged += '\n';
    }
    merged += fit_width(
        "detail_expanded=" +
            std::to_string(expanded.size()) +
            " focus=" +
            (nav_step.focused_after.empty()
                 ? std::string("none")
                 : nav_step.focused_after) +
            " ai_policy_widened=false"
            " a3_online_authorized=false",
        width);
    merged += '\n';
    step.merged_text = merged;
    step.merged_hash = advance20_detail::fnv1a(merged);
    step.detail = std::move(detail);
    step.nav_step = nav_step;
    if (!expanded.empty()) ++out.detail_steps;
    out.detail_blocks +=
        static_cast<std::int64_t>(expanded.size());
    out.max_expanded = std::max(
        out.max_expanded,
        static_cast<std::int64_t>(expanded.size()));
    merged_all += "=== step " + in.nav.label +
                  " key=" + in.nav.key +
                  " glyph_sequence=" +
                  nav_step.glyph_sequence + " refused=" +
                  bool_name(nav_step.refused) + " ===\n";
    merged_all += merged;
    out.lines.push_back(
        "AICL_NAV_DETAIL_MERGED_STEP step=" + in.nav.label +
        " index=" + std::to_string(i) + " key=" + in.nav.key +
        " focused_after=" +
        (nav_step.focused_after.empty()
             ? std::string("none")
             : nav_step.focused_after) +
        " expanded=" + std::to_string(expanded.size()) +
        " detail_ids=" + join_ids(expanded) +
        " detail_blocks=" + std::to_string(block_ids.size()) +
        " glyph_sequence=" + nav_step.glyph_sequence +
        " refused=" + bool_name(nav_step.refused) +
        " merged_hash=" +
        advance21_detail::hex64(step.merged_hash) +
        " ai_policy_widened=false"
        " a3_online_authorized=false");
    out.steps.push_back(std::move(step));
  }
  out.step_count = static_cast<std::int64_t>(inputs.size());
  out.merged_text = merged_all;
  out.lines.push_back(
      "AICL_NAV_DETAIL_MERGED_SEQUENCE steps=" +
      std::to_string(out.step_count) + " key_steps=" +
      std::to_string(nav_seq.key_steps) + " refusal_steps=" +
      std::to_string(nav_seq.refusal_steps) +
      " enter_toggles=" +
      std::to_string(nav_seq.enter_toggles) +
      " detail_steps=" + std::to_string(out.detail_steps) +
      " detail_blocks=" + std::to_string(out.detail_blocks) +
      " max_expanded=" + std::to_string(out.max_expanded) +
      " ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  out.nav_sequence = std::move(nav_seq);
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.nav_sequence.hash);
  for (const AiclNavDetailMergedStep& step : out.steps) {
    h = hash_str(h, step.label);
    h = hash_mix(h, step.merged_hash);
    h = hash_mix(h, step.detail.hash);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Progress-stream merge + deterministic hash chain.
struct ImportBatchHashChainSegment {
  std::string name;     // fixed segment name, in order
  std::string payload;  // deterministic content only
  std::uint64_t prev_hash = 0;
  std::uint64_t hash = 0;  // mix(prev, name, payload)
};

struct ImportBatchHashChainVerification {
  std::string error;  // "" when the chain verified
  bool verified = false;
  std::int64_t segment_count = 0;
  std::uint64_t chain_hash = 0;  // last segment hash
  std::vector<std::string> lines;  // empty on refusal
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
import_batch_hash_chain_segment_names() {
  static const std::vector<std::string> kNames = {
      "genesis_canonical", "deterministic_report",
      "stream_counts", "terminal_table", "verdict_footer"};
  return kNames;
}

inline std::uint64_t import_batch_hash_chain_segment_hash(
    std::uint64_t prev_hash, const std::string& name,
    const std::string& payload) {
  using namespace advance17_detail;
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, prev_hash);
  h = hash_str(h, name);
  h = hash_str(h, payload);
  return h;
}

// Recompute the linkage segment by segment. Any
// tampered name/order/payload/prev/hash, a wrong
// segment count or a final hash differing from
// expected_chain_hash refuses by name naming the
// segment, with no lines (no half verdict).
inline ImportBatchHashChainVerification
verify_import_batch_hash_chain_segments(
    const std::vector<ImportBatchHashChainSegment>& segments,
    std::uint64_t expected_chain_hash) {
  using namespace advance17_detail;
  ImportBatchHashChainVerification out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.verified = false;
    out.segment_count = 0;
    out.chain_hash = 0;
    out.lines.clear();
    return out;
  };
  const std::string prefix = "IMPORT_BATCH_HASH_CHAIN_";
  const std::vector<std::string>& names =
      import_batch_hash_chain_segment_names();
  if (segments.size() != names.size())
    return refuse(prefix + "SEGMENT_COUNT:segments=" +
                  std::to_string(segments.size()) +
                  ":expected=" +
                  std::to_string(names.size()));
  if (expected_chain_hash == 0)
    return refuse(prefix + "EXPECTED_HASH_MISSING:"
                           "expected_chain_hash=0");
  std::uint64_t prev = kHashSeed;
  for (std::size_t i = 0; i < segments.size(); ++i) {
    const ImportBatchHashChainSegment& seg = segments[i];
    const std::string at = ":segment=" + std::to_string(i) +
                           ":name=" + seg.name;
    if (seg.name != names[i])
      return refuse(prefix + "SEGMENT_NAME_MISMATCH" + at +
                    ":expected=" + names[i]);
    if (seg.payload.empty() ||
        advance22_detail::has_control_char(seg.payload))
      return refuse(prefix + "SEGMENT_PAYLOAD_INVALID" + at);
    if (seg.prev_hash != prev)
      return refuse(prefix + "SEGMENT_PREV_MISMATCH" + at +
                    ":prev_hash=" +
                    advance21_detail::hex64(seg.prev_hash) +
                    ":expected_prev=" +
                    advance21_detail::hex64(prev));
    const std::uint64_t want =
        import_batch_hash_chain_segment_hash(
            seg.prev_hash, seg.name, seg.payload);
    if (seg.hash != want)
      return refuse(prefix + "SEGMENT_HASH_MISMATCH" + at +
                    ":hash=" +
                    advance21_detail::hex64(seg.hash) +
                    ":recomputed=" +
                    advance21_detail::hex64(want) +
                    ":payload_tampered_or_forged");
    out.lines.push_back(
        "M11_HASH_CHAIN_SEGMENT index=" + std::to_string(i) +
        " name=" + seg.name + " prev_hash=" +
        advance21_detail::hex64(seg.prev_hash) + " hash=" +
        advance21_detail::hex64(seg.hash) + " payload=\"" +
        seg.payload + "\"");
    prev = seg.hash;
  }
  if (prev != expected_chain_hash)
    return refuse(prefix + "FINAL_HASH_MISMATCH:chain_hash=" +
                  advance21_detail::hex64(prev) +
                  ":expected=" +
                  advance21_detail::hex64(
                      expected_chain_hash));
  out.verified = true;
  out.segment_count =
      static_cast<std::int64_t>(segments.size());
  out.chain_hash = prev;
  out.lines.push_back(
      "M11_HASH_CHAIN_VERIFIED segments=" +
      std::to_string(out.segment_count) + " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

struct ImportBatchProgressStreamHashChain {
  std::string error;  // "" when the chain rendered
  ImportBatchDualTextProgressStream stream;  // advance30
  std::vector<ImportBatchHashChainSegment> segments;
  std::uint64_t chain_hash = 0;  // last segment hash
  std::uint64_t canonical_hash = 0;
  bool canonical_equal = false;
  bool deterministic = false;
  int formal_assets_present = 0;  // asserted 0
  // Advance30 merged text, then the chain segment
  // lines, then the formal_assets_present=0 footer
  // carrying the chain hash as the last line.
  std::string merged_text;  // empty on refusal
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // == chain_hash (deterministic)
  bool ok() const { return error.empty(); }
};

// Reports overload: advance30 merge first (its
// workers/formal/stream gates refuse by name), then
// the five deterministic chain segments, self-
// verified before return. Differing runs render
// deterministic=false with a chain over the actual
// payloads, never softened.
inline ImportBatchProgressStreamHashChain
render_import_batch_progress_stream_hash_chain(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressDeterminismReportConfig&
        report_cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {},
    const ImportBatchDeterministicDualTextConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  ImportBatchProgressStreamHashChain out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.stream = ImportBatchDualTextProgressStream{};
    out.segments.clear();
    out.chain_hash = 0;
    out.canonical_hash = 0;
    out.canonical_equal = false;
    out.deterministic = false;
    out.merged_text.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_PROGRESS_STREAM_HASH_CHAIN_";
  ImportBatchDualTextProgressStream stream =
      render_import_batch_dual_text_progress_stream(
          reports, worker_counts, report_cfg, canonical_cfg,
          cfg);
  if (!stream.ok())
    return refuse(prefix + "STREAM_REFUSED:" + stream.error);
  if (stream.formal_assets_present != 0 ||
      stream.runs.size() != 2 || reports.size() != 2)
    return refuse(prefix + "STREAM_SHAPE:runs=" +
                  std::to_string(stream.runs.size()) +
                  ":formal_assets_present=" +
                  std::to_string(
                      stream.formal_assets_present));
  const ImportBatchDeterministicReport& det =
      stream.thread_batch.deterministic_report;
  if (det.per_run_deterministic_hashes.size() != 2 ||
      det.deterministic_hash == 0 ||
      stream.canonical_hash == 0)
    return refuse(prefix + "DETERMINISTIC_SHAPE:"
                           "per_run_hashes=" +
                  std::to_string(
                      det.per_run_deterministic_hashes.size()));

  auto counts_payload =
      [](const ImportBatchProgressStreamRunSummary& s) {
        return "workers=" + std::to_string(s.workers) +
               " events=" + std::to_string(s.event_count) +
               " queued=" + std::to_string(s.queued) +
               " started=" + std::to_string(s.started) +
               " progress=" + std::to_string(s.progress) +
               " terminal=" + std::to_string(s.terminal) +
               " done=" + std::to_string(s.done) +
               " failed=" + std::to_string(s.failed) +
               " cancelled=" + std::to_string(s.cancelled) +
               " timeout=" + std::to_string(s.timeout);
      };
  std::string terminal_payload;
  for (const auto& [id, kind] :
       reports[0].terminal_by_item) {
    if (!terminal_payload.empty()) terminal_payload += ",";
    terminal_payload += id + ":" + kind;
  }
  std::string terminal_payload_4;
  for (const auto& [id, kind] :
       reports[1].terminal_by_item) {
    if (!terminal_payload_4.empty())
      terminal_payload_4 += ",";
    terminal_payload_4 += id + ":" + kind;
  }
  const std::vector<std::string>& names =
      import_batch_hash_chain_segment_names();
  const std::vector<std::string> payloads = {
      "workers=1,4 canonical_hash=" +
          advance21_detail::hex64(stream.canonical_hash) +
          " canonical_equal=" +
          bool_name(stream.canonical_equal) +
          " formal_assets_present=0",
      "deterministic_hash=" +
          advance21_detail::hex64(det.deterministic_hash) +
          " per_run_workers1=" +
          advance21_detail::hex64(
              det.per_run_deterministic_hashes[0]) +
          " per_run_workers4=" +
          advance21_detail::hex64(
              det.per_run_deterministic_hashes[1]) +
          " per_run_hashes_equal=" +
          bool_name(det.per_run_hashes_equal),
      counts_payload(stream.runs[0]) + " | " +
          counts_payload(stream.runs[1]) +
          " stream_counts_equal=" +
          bool_name(stream.stream_counts_equal),
      "workers1=" + terminal_payload +
          " workers4=" + terminal_payload_4 +
          " terminal_equal=" +
          bool_name(stream.terminal_equal),
      std::string("deterministic=") +
          bool_name(stream.deterministic) +
          " canonical_equal=" +
          bool_name(stream.canonical_equal) +
          " stream_counts_equal=" +
          bool_name(stream.stream_counts_equal) +
          " terminal_equal=" +
          bool_name(stream.terminal_equal) +
          " formal_assets_present=0 real_gpu=NOT_VERIFIED"};
  std::vector<ImportBatchHashChainSegment> segments;
  std::uint64_t prev = kHashSeed;
  for (std::size_t i = 0; i < names.size(); ++i) {
    ImportBatchHashChainSegment seg;
    seg.name = names[i];
    seg.payload = payloads[i];
    seg.prev_hash = prev;
    seg.hash = import_batch_hash_chain_segment_hash(
        prev, seg.name, seg.payload);
    prev = seg.hash;
    segments.push_back(std::move(seg));
  }
  const ImportBatchHashChainVerification verified =
      verify_import_batch_hash_chain_segments(segments, prev);
  if (!verified.ok() || !verified.verified)
    return refuse(prefix + "CHAIN_SELF_VERIFY_REFUSED:" +
                  verified.error);

  out.canonical_hash = stream.canonical_hash;
  out.canonical_equal = stream.canonical_equal;
  out.deterministic = stream.deterministic;
  out.formal_assets_present = 0;
  out.chain_hash = prev;
  out.hash = prev;
  std::string merged = stream.merged_text;
  if (merged.empty() || merged.back() != '\n')
    return refuse(prefix + "MERGED_TEXT_SHAPE");
  merged += "[DETERMINISTIC HASH CHAIN] segments=5"
            " live_order_excluded=true\n";
  for (const ImportBatchHashChainSegment& seg : segments)
    merged += "segment=" + seg.name + " prev_hash=" +
              advance21_detail::hex64(seg.prev_hash) +
              " hash=" + advance21_detail::hex64(seg.hash) +
              " payload=\"" + seg.payload + "\"\n";
  merged += "formal_assets_present=0 workers=1,4"
            " canonical_hash=" +
            advance21_detail::hex64(out.canonical_hash) +
            " canonical_equal=" +
            bool_name(out.canonical_equal) +
            " deterministic=" + bool_name(out.deterministic) +
            " chain_hash=" +
            advance21_detail::hex64(out.chain_hash) +
            " chain_segments=5 chain_verified=true"
            " real_gpu=NOT_VERIFIED\n";
  out.merged_text = merged;
  out.lines = verified.lines;
  out.lines.push_back(
      "M11_PROGRESS_STREAM_HASH_CHAIN workers=1,4"
      " canonical_hash=" +
      advance21_detail::hex64(out.canonical_hash) +
      " canonical_equal=" + bool_name(out.canonical_equal) +
      " deterministic=" + bool_name(out.deterministic) +
      " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " chain_segments=5 chain_verified=true"
      " live_order_excluded=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  out.segments = std::move(segments);
  out.stream = std::move(stream);
  return out;
}

}  // namespace wf::milestone
