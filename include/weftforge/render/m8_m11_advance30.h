// Shuttleforge M8-M11 advance, thirtieth cut
// (2026-12-26, based on advance29). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, camera class --
//      run_vbv_rotate_camera_encode() is the
//      advance29 rotation at index 1 (camera_motion,
//      the class after advance29's synthetic_static)
//      with the profile pinned to tight_2p5m
//      (bitrate 2500000, maxrate 2800000, bufsize
//      560000): the VBV bound 3360000 exceeds the
//      3000000 window cap, so guarantees_window_cap
//      is false, written out explicitly and checked
//      both against the bound and against the dry
//      category summary (advance29 dual check); a
//      guarantees=true claim or any other profile
//      refuses by name. The frame source must
//      disclose itself derived/synthetic AND carry
//      the not_fresh_per_frame_rerender token: this
//      cut's frames are derived/synthetic, never a
//      fresh per-frame re-render and never an implied
//      camera capture. real_encode is explicit as in
//      advance29 (true requires ffmpeg+libx264, false
//      requires observation_replay; the demo runs the
//      real ffmpeg encode, the unit test replays an
//      observation and says so). held = measured
//      worst sliding-1s window <= cap && PSNR >=
//      floor; a measured miss is a held=false
//      verdict, not a refusal. Legacy red 3031632
//      stays retained held=false on every result,
//      refusals included. Hardware encode / real
//      GPU NOT_VERIFIED.
//
//  M10+: batch two-document tamper localization --
//      run_av_offset_svg_batch_two_tamper_
//      localization_chain() extends the advance29
//      full chain shape from one tampered document
//      to exactly two (one byte flipped in each of
//      two distinct documents, index untouched):
//      export -> index (on disk byte-identical) ->
//      verify_clean -> document_tamper_x2 ->
//      verify_refused (named HASH_MISMATCH of the
//      first tampered document in index order) ->
//      per-document audit scan localizing BOTH ids
//      with index positions (mismatched=2, the rest
//      unaffected) -> document_restore_x2 ->
//      verify_restored -> fresh reverify, whose hash
//      must equal the clean/restored hash. The
//      advance27 audit JSON / advance28 cross-check
//      layers are single-localized-id shaped and are
//      deliberately NOT reused or faked here; the
//      two-id audit scan is this cut's audit record.
//      Duplicate/unknown/single tamper ids refuse by
//      name before any write; any later stage
//      outside its expected named outcome refuses by
//      name with lines/stages empty (no half result)
//      and both documents restored whenever they
//      were touched. Pure file/data; real vsync /
//      GPU / audio NOT_VERIFIED.
//
//  AICL+: marker sequence + keyboard navigation --
//      build_aicl_marker_keyboard_nav_sequence()
//      overlays keyboard focus movement (ArrowUp /
//      ArrowDown / NextError / Enter, plus poll and
//      initial snapshots) on the advance29 expanded-
//      marker poll sequence over one panel: every
//      step renders the advance28 marker panel text
//      and asserts the marker sequence ([v]/[>] per
//      row), the marker+focus glyph sequence
//      ([v]> focused-expanded, [>]- collapsed-
//      unfocused, ...), the expanded set and the
//      focused id against the caller's expectation,
//      and validates the transition itself (arrows
//      move exactly one row, NextError lands on the
//      first error row strictly after the focus,
//      Enter toggles exactly the focused row, poll
//      may only prune expansions). A boundary key
//      is a recorded refusal step: named error
//      (AT_START / AT_END / NO_NEXT_ERROR /
//      EXPAND_HEALTHY_ROW / DETAIL_INPUT_MISSING)
//      with the snapshot provably unchanged (focus,
//      expanded set, row order). Any mismatch or
//      widened AiPolicy claim refuses the whole
//      sequence by name with no partial steps. The
//      demo drives it from real .aicl files (three
//      packages) through the real poll + toggle
//      path. AiPolicy is never widened, A3 online
//      channel still unauthorized
//      (a3_online_authorized=false), not done, no
//      GUI.
//
//  M11+: dual text + progress event stream merge --
//      render_import_batch_dual_text_progress_
//      stream() takes the workers=1 and workers=4
//      progress reports of one batch (the demo
//      produces them with the real std::thread
//      pool), renders the advance29 full|
//      deterministic dual text, and merges both
//      runs' progress event streams (QUEUED /
//      STARTED / PROGRESS / terminal DONE/FAILED/
//      CANCELLED/TIMEOUT, sequence order) after the
//      dual text, ending with a
//      formal_assets_present=0 footer as the last
//      line. Each stream is re-validated here
//      (advance18 stream rules, kind counts vs the
//      report's counts, terminal kind per item vs
//      the terminal table, live/terminal completed
//      shape); an invalid stream, a nonzero formal
//      count or a worker set other than {1,4}
//      refuses by name with no text. Differing
//      canonical hashes / kind counts / terminal
//      tables render deterministic=false, never
//      softened. The merged text is a record (live
//      event order differs across worker counts);
//      the result hash is over the deterministic
//      summary lines only. Pure text over caller
//      reports; real GPU NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance29.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, camera_motion class,
// tight_2p5m profile pinned, guarantees=false.
inline constexpr std::int64_t kVbvRotateCameraBitrateBps =
    2'500'000;
inline constexpr std::int64_t kVbvRotateCameraMaxrateBps =
    2'800'000;
inline constexpr std::int64_t kVbvRotateCameraBufsizeBits =
    560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotateCameraBoundBps =
    kVbvRotateCameraMaxrateBps + kVbvRotateCameraBufsizeBits;
inline constexpr const char* kVbvRotateCameraProfile =
    "tight_2p5m";
inline constexpr const char* kVbvRotateCameraNotFreshToken =
    "not_fresh_per_frame_rerender";

struct VbvRotateCameraEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 1
  std::string profile_name = kVbvRotateCameraProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotateCameraBoundBps;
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
// at tight_2p5m. Profile/guarantees/disclosure shape
// refuses by name here; everything else (dry batch,
// category, encoder honesty, guarantees dual check,
// held verdict) is the advance29 layer at rotation
// index 1, wrapped by name.
inline VbvRotateCameraEncode run_vbv_rotate_camera_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotateCameraEncode out;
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
  const std::string prefix = "M9_ROTATE_CAMERA_ENCODE_";
  if (vbv_rotate_category(1) != "camera_motion")
    return refuse(prefix + "ROTATION_DRIFT:index=1:selected=" +
                  vbv_rotate_category(1) +
                  ":expected=camera_motion");
  if (obs.category != "camera_motion")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=1:selected=camera_motion"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotateCameraBitrateBps ||
      obs.maxrate_bps != kVbvRotateCameraMaxrateBps ||
      obs.bufsize_bits != kVbvRotateCameraBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotateCameraProfile) +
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
                           ":guarantees_window_cap=false");
  // Frame disclosure: derived/synthetic (advance29
  // re-checks) plus the explicit not-fresh token; a
  // fresh-rerender claim on this path refuses.
  if (obs.frame_source.find("per_frame_rerender") !=
          std::string::npos &&
      obs.frame_source.find(kVbvRotateCameraNotFreshToken) ==
          std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_FRESH_CLAIM:frame_"
                           "source=" +
                  obs.frame_source +
                  ":this cut is derived/synthetic, never a "
                  "fresh per-frame re-render");
  if (obs.frame_source.find(kVbvRotateCameraNotFreshToken) ==
      std::string::npos)
    return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:frame_"
                           "source=" +
                  obs.frame_source +
                  ":must carry derived/synthetic and " +
                  kVbvRotateCameraNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 1, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "camera_motion" ||
      rotate.rotation_index != 1 ||
      rotate.vbv_bound_bps != kVbvRotateCameraBoundBps ||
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
      "M9_ROTATE_CAMERA_ENCODE rotation_index=1"
      " selected_category=camera_motion"
      " profile=tight_2p5m frame_source=" +
      obs.frame_source +
      " fresh_per_frame_rerender=false"
      " real_encode=" + bool_name(obs.real_encode) +
      " encoder=" + obs.encoder +
      " bitrate_bps=2500000 maxrate_bps=2800000"
      " bufsize_bits=560000 vbv_bound_bps=3360000"
      " window_cap_bps=3000000 bound_exceeds_cap=true"
      " guarantees_window_cap=false"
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
  h = hash_mix(h, 3u);  // guarantees_window_cap=false
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Batch two-document tamper localization chain.
struct AvOffsetSvgBatchTwoTamperConfig {
  // Exactly two distinct document ids; one byte is
  // flipped (same size) in each between the clean
  // and restored verifications. Index never touched.
  std::vector<std::string> tamper_ids;
  AvOffsetSvgBatchConfig export_cfg;
  AvOffsetSvgBatchVerifyConfig verify_cfg;
};

struct AvOffsetSvgBatchTwoTamperChain {
  std::string error;  // "" when the whole chain held
  AvOffsetSvgBatchExport exported;
  AvOffsetSvgBatchVerification clean;
  // Named refusal the tampered batch produced
  // (HASH_MISMATCH:<first tampered in index order>).
  std::string tamper_error;
  // Per-document audit while tampered, index order:
  // exactly the two localized documents mismatch.
  std::vector<AvOffsetSvgBatchDocumentAudit> audit;
  std::vector<std::string> mismatched_ids;  // index order
  std::vector<std::string> localized_ids;   // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;  // per localized
  std::int64_t mismatched = 0;   // 2 on success
  std::int64_t unaffected = 0;   // documents - 2
  std::int64_t document_count = 0;
  AvOffsetSvgBatchVerification restored;
  AvOffsetSvgBatchVerification reverified;
  // Execution order, fixed on success.
  std::vector<std::string> stages;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Export -> index -> verify_clean -> tamper x2 ->
// verify_refused -> audit-localize both -> restore
// x2 -> verify_restored -> reverify. Pre-write shape
// refusals (tamper count/duplicate/unknown, too few
// documents, index-name mismatch) leave the
// directory untouched; later refusals restore both
// documents whenever they were touched and return
// no lines/stages/localization (no half result).
inline AvOffsetSvgBatchTwoTamperChain
run_av_offset_svg_batch_two_tamper_localization_chain(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchTwoTamperConfig& cfg) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchTwoTamperChain out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.audit.clear();
    out.mismatched_ids.clear();
    out.localized_ids.clear();
    out.localized_index_positions.clear();
    out.tamper_offsets.clear();
    out.mismatched = 0;
    out.unaffected = 0;
    out.document_count = 0;
    out.stages.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_TWO_TAMPER_CHAIN_";
  if (cfg.tamper_ids.size() != 2)
    return refuse(prefix + "TAMPER_COUNT_INVALID:tamper_"
                           "ids=" +
                  std::to_string(cfg.tamper_ids.size()) +
                  ":expected=2");
  if (cfg.tamper_ids[0].empty() || cfg.tamper_ids[1].empty())
    return refuse(prefix + "TAMPER_ID_EMPTY");
  if (cfg.tamper_ids[0] == cfg.tamper_ids[1])
    return refuse(prefix + "TAMPER_ID_DUPLICATE:tamper_id=" +
                  cfg.tamper_ids[0] +
                  ":two distinct documents required");
  if (items.size() < 3)
    return refuse(prefix + "TOO_FEW_DOCUMENTS:documents=" +
                  std::to_string(items.size()) +
                  ":minimum=3 (two tampered, one "
                  "unaffected)");
  if (cfg.export_cfg.index_file_name !=
      cfg.verify_cfg.index_file_name)
    return refuse(prefix + "INDEX_NAME_MISMATCH:export=" +
                  cfg.export_cfg.index_file_name +
                  ":verify=" +
                  cfg.verify_cfg.index_file_name);
  // Tamper targets resolved before any write, so an
  // unknown id leaves the directory untouched.
  std::vector<const AvOffsetSvgBatchItem*> victims;
  {
    std::string known;
    for (const AvOffsetSvgBatchItem& item : items) {
      if (!known.empty()) known += ",";
      known += item.id;
    }
    for (const std::string& id : cfg.tamper_ids) {
      const AvOffsetSvgBatchItem* victim = nullptr;
      for (const AvOffsetSvgBatchItem& item : items)
        if (item.id == id) victim = &item;
      if (victim == nullptr)
        return refuse(prefix + "TAMPER_ID_UNKNOWN:" + id +
                      ":known=" + known);
      victims.push_back(victim);
    }
  }

  out.exported = export_av_offset_svg_batch(
      items, output_dir, cfg.export_cfg);
  if (!out.exported.ok())
    return refuse(prefix + "EXPORT_REFUSED:" +
                  out.exported.error);
  // Index on disk must be the exact exported bytes.
  auto index_bytes_match = [&]() {
    std::string disk;
    return advance23_detail::read_file_bytes(
               output_dir / cfg.export_cfg.index_file_name,
               disk)
               .empty() &&
           disk == out.exported.index_json;
  };
  if (!index_bytes_match())
    return refuse(prefix + "INDEX_BYTES_MISMATCH:index=" +
                  cfg.export_cfg.index_file_name);

  out.clean =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.clean.ok())
    return refuse(prefix + "CLEAN_VERIFY_REFUSED:" +
                  out.clean.error);
  if (out.clean.documents.size() !=
          out.exported.entries.size() ||
      out.clean.total_bytes != out.exported.total_bytes)
    return refuse(prefix + "CLEAN_VERIFY_SHAPE_MISMATCH:"
                           "documents=" +
                  std::to_string(out.clean.documents.size()) +
                  ":exported=" +
                  std::to_string(out.exported.entries.size()));
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i) {
    const AvOffsetSvgBatchEntry& e = out.exported.entries[i];
    const AvOffsetSvgBatchVerifiedDocument& d =
        out.clean.documents[i];
    if (d.id != e.id || d.file_name != e.file_name ||
        d.bytes != e.bytes || d.hash != e.hash)
      return refuse(prefix + "CLEAN_VERIFY_ENTRY_MISMATCH:" +
                    e.id);
  }

  // Localized ids/positions in index order (not cfg
  // order): verify refuses at the first of these.
  std::vector<std::size_t> victim_positions;
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i)
    for (const AvOffsetSvgBatchItem* victim : victims)
      if (out.exported.entries[i].id == victim->id)
        victim_positions.push_back(i);
  if (victim_positions.size() != 2)
    return refuse(prefix + "TAMPER_NOT_IN_INDEX:found=" +
                  std::to_string(victim_positions.size()) +
                  ":expected=2");
  const std::string first_tampered_id =
      out.exported.entries[victim_positions[0]].id;

  // Read originals, flip one byte in each document
  // (same size; offsets size/2 and size/3 so the two
  // tamper points are distinguishable in the record).
  struct Tampered {
    fs::path path;
    std::string file_name;
    std::string id;
    std::string original;
    std::int64_t offset = -1;
    bool written = false;
  };
  std::vector<Tampered> tampered;
  for (std::size_t k = 0; k < victim_positions.size(); ++k) {
    const AvOffsetSvgBatchEntry& e =
        out.exported.entries[victim_positions[k]];
    Tampered t;
    t.path = output_dir / e.file_name;
    t.file_name = e.file_name;
    t.id = e.id;
    if (!advance23_detail::read_file_bytes(t.path,
                                           t.original)
             .empty() ||
        t.original.size() < 8)
      return refuse(prefix + "TAMPER_READ_FAILED:" +
                    e.file_name);
    std::string flipped = t.original;
    const std::size_t at =
        k == 0 ? flipped.size() / 2 : flipped.size() / 3;
    flipped[at] = flipped[at] == '0' ? '1' : '0';
    if (flipped == t.original ||
        flipped.size() != t.original.size())
      return refuse(prefix + "TAMPER_NO_CHANGE:" +
                    e.file_name);
    t.offset = static_cast<std::int64_t>(at);
    tampered.push_back(std::move(t));
    if (!advance22_detail::write_file_bytes(
            tampered.back().path, flipped)) {
      // Restore whatever was already tampered.
      for (const Tampered& done : tampered)
        if (done.written)
          advance22_detail::write_file_bytes(done.path,
                                             done.original);
      return refuse(prefix + "TAMPER_WRITE_FAILED:" +
                    e.file_name);
    }
    tampered.back().written = true;
  }
  auto restore_both = [&tampered]() {
    bool all = true;
    for (const Tampered& t : tampered)
      if (t.written &&
          !advance22_detail::write_file_bytes(t.path,
                                             t.original))
        all = false;
    return all;
  };

  const AvOffsetSvgBatchVerification tamper_verify =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  out.tamper_error = tamper_verify.error;

  // Audit every document against its index entry
  // while both tampers are in place.
  std::vector<AvOffsetSvgBatchDocumentAudit> audit;
  std::vector<std::string> mismatched_ids;
  std::string audit_error;
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i) {
    const AvOffsetSvgBatchEntry& e = out.exported.entries[i];
    AvOffsetSvgBatchDocumentAudit a;
    a.id = e.id;
    a.file_name = e.file_name;
    a.path = (output_dir / e.file_name).string();
    a.index_position = static_cast<std::int64_t>(i);
    a.expected_hash = e.hash;
    a.expected_bytes = e.bytes;
    std::string disk;
    if (!advance23_detail::read_file_bytes(
             output_dir / e.file_name, disk)
             .empty()) {
      audit_error = prefix + "AUDIT_READ_FAILED:" + e.id;
      break;
    }
    a.actual_bytes = static_cast<std::int64_t>(disk.size());
    a.actual_hash = advance20_detail::fnv1a(disk);
    a.matches = a.actual_hash == a.expected_hash &&
                a.actual_bytes == a.expected_bytes;
    if (!a.matches) mismatched_ids.push_back(a.id);
    audit.push_back(std::move(a));
  }

  // Restore before any verdict, whatever the audit
  // found; a failed restore is its own named refusal.
  if (!restore_both())
    return refuse(prefix + "RESTORE_WRITE_FAILED");
  if (!audit_error.empty()) return refuse(audit_error);
  if (tamper_verify.ok())
    return refuse(prefix + "TAMPER_VERIFIED_CLEAN:first=" +
                  first_tampered_id);
  const std::string expected_refusal =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" +
      first_tampered_id;
  if (tamper_verify.error.rfind(expected_refusal, 0) != 0)
    return refuse(prefix + "TAMPER_WRONG_REFUSAL:expected=" +
                  expected_refusal +
                  ":actual=" + tamper_verify.error);
  if (!tamper_verify.lines.empty() ||
      !tamper_verify.documents.empty())
    return refuse(prefix + "TAMPER_REFUSAL_NOT_EMPTY:first=" +
                  first_tampered_id);
  std::vector<std::string> want_mismatched;
  for (const std::size_t pos : victim_positions)
    want_mismatched.push_back(out.exported.entries[pos].id);
  if (mismatched_ids != want_mismatched) {
    std::string got;
    for (const std::string& id : mismatched_ids) {
      if (!got.empty()) got += ",";
      got += id;
    }
    std::string want;
    for (const std::string& id : want_mismatched) {
      if (!want.empty()) want += ",";
      want += id;
    }
    return refuse(prefix + "LOCALIZATION_MISMATCH:expected=" +
                  want + ":mismatched=" +
                  (got.empty() ? std::string("none") : got));
  }
  if (!index_bytes_match())
    return refuse(prefix + "INDEX_BYTES_MISMATCH_AFTER:"
                           "index=" +
                  cfg.export_cfg.index_file_name +
                  ":index must stay untouched");

  for (const Tampered& t : tampered) {
    std::string disk;
    if (!advance23_detail::read_file_bytes(t.path, disk)
             .empty() ||
        disk != t.original)
      return refuse(prefix + "RESTORE_BYTES_MISMATCH:" +
                    t.file_name);
  }
  out.restored =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.restored.ok())
    return refuse(prefix + "RESTORED_VERIFY_REFUSED:" +
                  out.restored.error);
  if (out.restored.hash != out.clean.hash ||
      out.restored.total_bytes != out.clean.total_bytes)
    return refuse(prefix + "RESTORED_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(out.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(out.restored.hash));
  out.reverified =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.reverified.ok())
    return refuse(prefix + "REVERIFY_REFUSED:" +
                  out.reverified.error);
  if (out.reverified.hash != out.clean.hash ||
      out.reverified.hash != out.restored.hash ||
      out.reverified.total_bytes !=
          out.exported.total_bytes ||
      out.reverified.documents.size() !=
          out.exported.entries.size())
    return refuse(prefix + "REVERIFY_DRIFT:reverified_hash=" +
                  advance21_detail::hex64(out.reverified.hash) +
                  ":clean_hash=" +
                  advance21_detail::hex64(out.clean.hash) +
                  ":restored_hash=" +
                  advance21_detail::hex64(out.restored.hash));
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i) {
    const AvOffsetSvgBatchEntry& e = out.exported.entries[i];
    const AvOffsetSvgBatchVerifiedDocument& d =
        out.reverified.documents[i];
    if (d.id != e.id || d.hash != e.hash ||
        d.bytes != e.bytes ||
        d.peak_bucket_index != e.peak_bucket_index)
      return refuse(prefix + "REVERIFY_ROW_MISMATCH:index=" +
                    std::to_string(i) + ":id=" + e.id +
                    ":reverified_id=" + d.id);
  }

  out.audit = std::move(audit);
  out.mismatched_ids = mismatched_ids;
  out.localized_ids = want_mismatched;
  for (const std::size_t pos : victim_positions)
    out.localized_index_positions.push_back(
        static_cast<std::int64_t>(pos));
  for (const Tampered& t : tampered)
    out.tamper_offsets.push_back(t.offset);
  out.mismatched = 2;
  out.document_count =
      static_cast<std::int64_t>(out.exported.entries.size());
  out.unaffected = out.document_count - 2;
  out.stages = {"export",
                "index",
                "verify_clean",
                "document_tamper_x2",
                "verify_refused",
                "tamper_localized_x2",
                "document_restore_x2",
                "verify_restored",
                "reverify"};
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_TWO_TAMPER_CHAIN_STAGE stage=" + stage +
        " ok=true");
  out.lines.push_back(
      "M10_SVG_BATCH_TWO_TAMPER_EXPORT documents=" +
      std::to_string(out.document_count) + " total_bytes=" +
      std::to_string(out.exported.total_bytes) + " index=" +
      cfg.export_cfg.index_file_name + " index_bytes=" +
      std::to_string(out.exported.index_json.size()) +
      " index_bytes_match=true verify_clean_hash=" +
      advance21_detail::hex64(out.clean.hash));
  for (std::size_t k = 0; k < tampered.size(); ++k)
    out.lines.push_back(
        "M10_SVG_BATCH_TWO_TAMPER_TAMPERED id=" +
        tampered[k].id + " file=" + tampered[k].file_name +
        " index_position=" +
        std::to_string(out.localized_index_positions[k]) +
        " tamper_offset=" +
        std::to_string(tampered[k].offset) +
        " tamper_bytes=1 index_touched=false");
  out.lines.push_back(
      "M10_SVG_BATCH_TWO_TAMPER_VERIFY_REFUSED first_id=" +
      first_tampered_id + " error=\"" + out.tamper_error +
      "\"");
  for (const AvOffsetSvgBatchDocumentAudit& a : out.audit)
    out.lines.push_back(
        "M10_SVG_BATCH_TWO_TAMPER_AUDIT id=" + a.id +
        " file=" + a.file_name + " index_position=" +
        std::to_string(a.index_position) + " match=" +
        bool_name(a.matches) + " expected_hash=" +
        advance21_detail::hex64(a.expected_hash) +
        " actual_hash=" +
        advance21_detail::hex64(a.actual_hash) +
        " expected_bytes=" + std::to_string(a.expected_bytes) +
        " actual_bytes=" + std::to_string(a.actual_bytes));
  out.lines.push_back(
      "M10_SVG_BATCH_TWO_TAMPER_RESTORED restored=2"
      " verify_hash=" +
      advance21_detail::hex64(out.restored.hash) +
      " hash_matches_clean=true bytes_match_export=true"
      " reverify_hash=" +
      advance21_detail::hex64(out.reverified.hash));
  out.lines.push_back(
      "M10_SVG_BATCH_TWO_TAMPER_CHAIN documents=" +
      std::to_string(out.document_count) + " stages=" +
      std::to_string(out.stages.size()) +
      " localized_ids=" + out.localized_ids[0] + "," +
      out.localized_ids[1] + " localized_index_positions=" +
      std::to_string(out.localized_index_positions[0]) + "," +
      std::to_string(out.localized_index_positions[1]) +
      " mismatched=2 unaffected=" +
      std::to_string(out.unaffected) +
      " audit_json_single_id_layer_reused=false"
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.exported.hash);
  h = hash_mix(h, out.clean.hash);
  h = hash_str(h, out.tamper_error);
  for (const AvOffsetSvgBatchDocumentAudit& a : out.audit) {
    h = hash_str(h, a.id);
    h = hash_mix(h, a.actual_hash);
    h = hash_mix(h, a.matches ? 1u : 2u);
  }
  h = hash_mix(h, out.restored.hash);
  h = hash_mix(h, out.reverified.hash);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Expanded-marker sequence + keyboard focus movement.
struct AiclMarkerKeyboardNavStepInput {
  std::string label;  // unique, named in refusals
  // "initial" (first step only), "poll", or a key:
  // ArrowUp / ArrowDown / NextError / Enter.
  std::string key;
  std::vector<AiclPanelRow> rows;  // one panel, fixed order
  std::string selected_id;
  std::string focused_before;  // "" only on initial
  std::string focused_after;
  std::vector<std::string> expanded_ids;
  // Caller expectations, compared exactly.
  std::vector<std::string> expected_expanded_ids;
  std::string expected_focused_id;
  std::string expected_marker_sequence;  // [v]/[>] per row
  // Marker + focus glyph per row, concatenated:
  // "[v]>" expanded+focused, "[>]-" collapsed+unfocused.
  std::string expected_glyph_sequence;
  // "" when the key/poll applied; the named boundary
  // refusal otherwise (snapshot must be unchanged).
  std::string refusal_error;
  AiclPanelExpansionDiff diff;
};

struct AiclMarkerKeyboardNavStep {
  std::string label;
  std::string key;
  AiclPanelExpandedMarkerText marker_text;
  std::string marker_sequence;
  std::string glyph_sequence;
  std::string focused_before;
  std::string focused_after;
  std::vector<std::string> expanded_ids;  // panel order
  bool refused = false;  // boundary key, snapshot kept
  std::string refusal_error;
};

struct AiclMarkerKeyboardNavSequenceConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

struct AiclMarkerKeyboardNavSequence {
  std::string error;  // "" when every step asserted
  std::vector<AiclMarkerKeyboardNavStep> steps;
  std::int64_t step_count = 0;
  std::int64_t key_steps = 0;      // applied keys
  std::int64_t refusal_steps = 0;  // boundary refusals
  std::int64_t focus_moves = 0;    // focus actually moved
  std::int64_t enter_toggles = 0;  // applied Enter steps
  std::vector<std::string> glyph_sequences;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Render + assert one marker/focus snapshot per
// step and validate each transition. All-or-nothing:
// the first refusing/mismatching step refuses the
// whole sequence by name (step label + index +
// expected vs actual / inner error), no partial
// sequence. Boundary-key steps are recorded, not
// sequence refusals, when the named refusal matches
// the boundary and the snapshot is unchanged.
inline AiclMarkerKeyboardNavSequence
build_aicl_marker_keyboard_nav_sequence(
    const std::vector<AiclMarkerKeyboardNavStepInput>&
        inputs,
    const AiclMarkerKeyboardNavSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  AiclMarkerKeyboardNavSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.steps.clear();
    out.step_count = 0;
    out.key_steps = 0;
    out.refusal_steps = 0;
    out.focus_moves = 0;
    out.enter_toggles = 0;
    out.glyph_sequences.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "AICL_MARKER_KEYBOARD_NAV_SEQUENCE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:marker keyboard nav "
                  "sequence never widens AiPolicy (A3 "
                  "unauthorized)");
  if (inputs.size() < 2)
    return refuse(prefix + "TOO_FEW_STEPS:steps=" +
                  std::to_string(inputs.size()) +
                  ":minimum=2");
  if (inputs.size() > 64)
    return refuse(prefix + "TOO_MANY_STEPS:steps=" +
                  std::to_string(inputs.size()) + ":max=64");
  const std::set<std::string> known_keys = {
      "initial", "poll", "ArrowUp", "ArrowDown",
      "NextError", "Enter"};
  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  auto index_of = [](const std::vector<AiclPanelRow>& rows,
                     const std::string& id) {
    for (std::size_t i = 0; i < rows.size(); ++i)
      if (rows[i].id == id)
        return static_cast<std::int64_t>(i);
    return std::int64_t{-1};
  };
  auto is_error_row = [](const AiclPanelRow& r) {
    return r.status_class == AiclPanelStatusClass::Error ||
           !r.error.empty();
  };

  std::set<std::string> labels;
  std::vector<std::string> panel_order;
  std::string prev_focused;
  std::set<std::string> prev_expanded;
  for (std::size_t i = 0; i < inputs.size(); ++i) {
    const AiclMarkerKeyboardNavStepInput& in = inputs[i];
    const std::string at = ":step=" + in.label +
                           ":index=" + std::to_string(i) +
                           ":key=" + in.key;
    if (in.label.empty() || in.label.size() > 64 ||
        advance22_detail::has_control_char(in.label) ||
        in.label.find(' ') != std::string::npos)
      return refuse(prefix + "LABEL_INVALID:index=" +
                    std::to_string(i) + ":label=" + in.label);
    if (!labels.insert(in.label).second)
      return refuse(prefix + "LABEL_DUPLICATE:label=" +
                    in.label);
    if (known_keys.count(in.key) == 0)
      return refuse(prefix + "KEY_UNKNOWN" + at +
                    ":known=initial,poll,ArrowUp,ArrowDown,"
                    "NextError,Enter");
    if (i == 0 && in.key != "initial")
      return refuse(prefix + "FIRST_STEP_NOT_INITIAL" + at);
    if (i > 0 && in.key == "initial")
      return refuse(prefix + "INITIAL_NOT_FIRST" + at);
    if (in.rows.empty())
      return refuse(prefix + "ROWS_EMPTY" + at);
    std::vector<std::string> order;
    for (const AiclPanelRow& r : in.rows) order.push_back(r.id);
    if (i == 0) {
      panel_order = order;
      if (!in.focused_before.empty())
        return refuse(prefix + "INITIAL_FOCUS_BEFORE" + at +
                      ":focused_before=" + in.focused_before +
                      ":expected=none");
      if (!in.expanded_ids.empty())
        return refuse(prefix + "INITIAL_EXPANDED" + at +
                      ":expanded=" + join_ids(in.expanded_ids) +
                      ":expected=none");
    } else if (order != panel_order) {
      return refuse(prefix + "ROW_ORDER_CHANGED" + at +
                    ":expected=" + join_ids(panel_order) +
                    ":actual=" + join_ids(order));
    }
    if (i > 0 && in.focused_before != prev_focused)
      return refuse(prefix + "FOCUS_CONTINUITY" + at +
                    ":focused_before=" +
                    (in.focused_before.empty()
                         ? std::string("none")
                         : in.focused_before) +
                    ":previous_focused_after=" +
                    (prev_focused.empty()
                         ? std::string("none")
                         : prev_focused));
    const std::int64_t before_idx =
        in.focused_before.empty()
            ? -1
            : index_of(in.rows, in.focused_before);
    const std::int64_t after_idx =
        in.focused_after.empty()
            ? -1
            : index_of(in.rows, in.focused_after);
    if ((!in.focused_before.empty() && before_idx < 0) ||
        (!in.focused_after.empty() && after_idx < 0))
      return refuse(prefix + "FOCUS_UNKNOWN_ROW" + at +
                    ":focused_before=" + in.focused_before +
                    ":focused_after=" + in.focused_after);
    if (in.focused_after != in.expected_focused_id)
      return refuse(prefix + "FOCUS_MISMATCH" + at +
                    ":expected=" +
                    (in.expected_focused_id.empty()
                         ? std::string("none")
                         : in.expected_focused_id) +
                    ":actual=" +
                    (in.focused_after.empty()
                         ? std::string("none")
                         : in.focused_after));
    const std::set<std::string> expanded_set(
        in.expanded_ids.begin(), in.expanded_ids.end());
    if (expanded_set.size() != in.expanded_ids.size())
      return refuse(prefix + "EXPANDED_DUPLICATE" + at +
                    ":expanded=" + join_ids(in.expanded_ids));
    const bool refused_step = !in.refusal_error.empty();
    if (refused_step &&
        advance22_detail::has_control_char(in.refusal_error))
      return refuse(prefix + "REFUSAL_ERROR_INVALID" + at);

    // Transition validation.
    if (in.key == "initial" || in.key == "poll") {
      if (refused_step)
        return refuse(prefix + "REFUSAL_KEY_UNEXPECTED" + at +
                      ":refusal_error=" + in.refusal_error);
      if (in.key == "poll") {
        // A poll may prune expansions, never add one
        // (only Enter expands).
        for (const std::string& id : expanded_set)
          if (prev_expanded.count(id) == 0)
            return refuse(prefix + "POLL_EXPANDED_ADDED" + at +
                          ":id=" + id +
                          ":only Enter expands");
      }
    } else if (refused_step) {
      // Boundary refusal: snapshot provably unchanged.
      if (in.focused_after != in.focused_before ||
          expanded_set != prev_expanded)
        return refuse(prefix + "REFUSAL_SNAPSHOT_CHANGED" +
                      at + ":focused_before=" +
                      in.focused_before + ":focused_after=" +
                      in.focused_after + ":expanded=" +
                      join_ids(in.expanded_ids) +
                      ":previous_expanded=" +
                      join_ids(std::vector<std::string>(
                          prev_expanded.begin(),
                          prev_expanded.end())));
      const std::int64_t n =
          static_cast<std::int64_t>(in.rows.size());
      std::string want_needle;
      bool boundary = false;
      if (in.key == "ArrowUp") {
        boundary = before_idx == 0;
        want_needle = "AT_START";
      } else if (in.key == "ArrowDown") {
        boundary = before_idx == n - 1;
        want_needle = "AT_END";
      } else if (in.key == "NextError") {
        boundary = true;
        for (std::int64_t r = before_idx + 1; r < n; ++r)
          if (is_error_row(
                  in.rows[static_cast<std::size_t>(r)]))
            boundary = false;
        want_needle = "NO_NEXT_ERROR";
      } else if (in.key == "Enter") {
        if (before_idx < 0) {
          boundary = true;
          want_needle = "NO_FOCUS";
        } else if (in.rows[static_cast<std::size_t>(before_idx)]
                       .healthy() ||
                   in.rows[static_cast<std::size_t>(before_idx)]
                       .error.empty()) {
          boundary = true;
          want_needle = "EXPAND_HEALTHY_ROW";
        } else {
          // Detail-input-missing is also a named Enter
          // boundary on an error row.
          boundary = true;
          want_needle = "DETAIL_INPUT_MISSING";
        }
      }
      if (!boundary ||
          in.refusal_error.find(want_needle) ==
              std::string::npos)
        return refuse(prefix + "REFUSAL_BOUNDARY_MISMATCH" +
                      at + ":refusal_error=" +
                      in.refusal_error +
                      ":expected_needle=" + want_needle +
                      ":focused_before=" +
                      in.focused_before);
    } else if (in.key == "ArrowUp" || in.key == "ArrowDown") {
      const std::int64_t want =
          before_idx + (in.key == "ArrowDown" ? 1 : -1);
      if (before_idx < 0 || after_idx != want)
        return refuse(prefix + "ARROW_MOVE_MISMATCH" + at +
                      ":focused_before=" +
                      in.focused_before + ":focused_after=" +
                      in.focused_after +
                      ":expected_one_row_" +
                      (in.key == "ArrowDown" ? "down" : "up"));
      if (expanded_set != prev_expanded)
        return refuse(prefix + "ARROW_EXPANDED_CHANGED" + at +
                      ":expanded=" +
                      join_ids(in.expanded_ids));
    } else if (in.key == "NextError") {
      std::int64_t target = -1;
      for (std::int64_t r = before_idx + 1;
           r < static_cast<std::int64_t>(in.rows.size());
           ++r)
        if (is_error_row(in.rows[static_cast<std::size_t>(r)])) {
          target = r;
          break;
        }
      if (target < 0 || after_idx != target)
        return refuse(prefix + "NEXT_ERROR_TARGET_MISMATCH" +
                      at + ":focused_before=" +
                      in.focused_before + ":focused_after=" +
                      in.focused_after + ":expected=" +
                      (target < 0
                           ? std::string("none")
                           : in.rows[static_cast<std::size_t>(
                                         target)]
                                 .id));
      if (expanded_set != prev_expanded)
        return refuse(prefix +
                      "NEXT_ERROR_EXPANDED_CHANGED" + at +
                      ":expanded=" +
                      join_ids(in.expanded_ids));
    } else if (in.key == "Enter") {
      if (in.focused_after != in.focused_before ||
          before_idx < 0)
        return refuse(prefix + "ENTER_FOCUS_MOVED" + at +
                      ":focused_before=" +
                      in.focused_before + ":focused_after=" +
                      in.focused_after);
      std::set<std::string> toggled = prev_expanded;
      if (toggled.count(in.focused_before) != 0)
        toggled.erase(in.focused_before);
      else
        toggled.insert(in.focused_before);
      if (expanded_set != toggled)
        return refuse(prefix + "ENTER_TOGGLE_MISMATCH" + at +
                      ":focused=" + in.focused_before +
                      ":expected_expanded=" +
                      join_ids(std::vector<std::string>(
                          toggled.begin(), toggled.end())) +
                      ":actual_expanded=" +
                      join_ids(in.expanded_ids));
    }

    // Marker panel render + sequence assertions.
    AiclPanelExpandedMarkerConfig marker_cfg;
    marker_cfg.width = cfg.width;
    AiclPanelExpandedMarkerText text =
        render_aicl_panel_expanded_marker_text(
            in.rows, in.selected_id, in.focused_after,
            in.expanded_ids, in.diff, marker_cfg);
    if (!text.ok())
      return refuse(prefix + "STEP_REFUSED" + at + ":" +
                    text.error);
    if (text.ai_policy_widened || text.a3_online_authorized)
      return refuse(prefix + "AI_POLICY_WIDENED" + at +
                    ":ai_policy_widened=" +
                    bool_name(text.ai_policy_widened) +
                    " a3_online_authorized=" +
                    bool_name(text.a3_online_authorized) +
                    ":expected=false/false");
    if (text.expanded_ids != in.expected_expanded_ids)
      return refuse(prefix + "EXPANDED_MISMATCH" + at +
                    ":expected=" +
                    join_ids(in.expected_expanded_ids) +
                    ":actual=" + join_ids(text.expanded_ids));
    std::string marker_sequence;
    std::string glyph_sequence;
    for (const AiclPanelExpandedMarkerRow& m : text.markers) {
      marker_sequence += m.marker;
      glyph_sequence += m.marker;
      glyph_sequence += (m.id == in.focused_after ? '>' : '-');
    }
    if (marker_sequence != in.expected_marker_sequence)
      return refuse(prefix + "MARKER_SEQUENCE_MISMATCH" + at +
                    ":expected=" +
                    in.expected_marker_sequence +
                    ":actual=" + marker_sequence);
    if (glyph_sequence != in.expected_glyph_sequence)
      return refuse(prefix + "GLYPH_SEQUENCE_MISMATCH" + at +
                    ":expected=" + in.expected_glyph_sequence +
                    ":actual=" + glyph_sequence);
    // The panel text itself must carry marker + focus
    // glyph at each row line start, in panel order.
    {
      std::size_t pos = 0;
      for (const AiclPanelExpandedMarkerRow& m :
           text.markers) {
        const std::string needle =
            "\n" + m.marker + " " +
            (m.id == in.focused_after ? ">" : " ");
        const std::size_t found = text.text.find(needle, pos);
        if (found == std::string::npos)
          return refuse(prefix + "GLYPH_NOT_IN_TEXT" + at +
                        ":id=" + m.id +
                        ":marker=" + m.marker);
        pos = found + needle.size();
      }
    }

    AiclMarkerKeyboardNavStep step;
    step.label = in.label;
    step.key = in.key;
    step.marker_sequence = marker_sequence;
    step.glyph_sequence = glyph_sequence;
    step.focused_before = in.focused_before;
    step.focused_after = in.focused_after;
    step.expanded_ids = text.expanded_ids;
    step.refused = refused_step;
    step.refusal_error = in.refusal_error;
    const std::int64_t expanded_count = text.expanded_count;
    step.marker_text = std::move(text);
    if (refused_step) {
      ++out.refusal_steps;
    } else if (in.key != "initial" && in.key != "poll") {
      ++out.key_steps;
      if (in.key == "Enter") ++out.enter_toggles;
    }
    if (!refused_step && i > 0 &&
        in.focused_after != in.focused_before)
      ++out.focus_moves;
    out.glyph_sequences.push_back(glyph_sequence);
    out.lines.push_back(
        "AICL_MARKER_KEYBOARD_NAV_STEP step=" + in.label +
        " index=" + std::to_string(i) + " key=" + in.key +
        " rows=" + std::to_string(in.rows.size()) +
        " focused_before=" +
        (in.focused_before.empty() ? "none"
                                   : in.focused_before) +
        " focused_after=" +
        (in.focused_after.empty() ? "none" : in.focused_after) +
        " expanded=" + std::to_string(expanded_count) +
        " marker_sequence=" + marker_sequence +
        " glyph_sequence=" + glyph_sequence +
        " refused=" + bool_name(refused_step) +
        (refused_step ? " refusal_error=\"" + in.refusal_error +
                            "\""
                      : std::string()) +
        " ai_policy_widened=false"
        " a3_online_authorized=false hash=" +
        advance21_detail::hex64(step.marker_text.hash));
    out.steps.push_back(std::move(step));
    prev_focused = in.focused_after;
    prev_expanded = expanded_set;
  }
  out.step_count = static_cast<std::int64_t>(inputs.size());
  out.lines.push_back(
      "AICL_MARKER_KEYBOARD_NAV_SEQUENCE steps=" +
      std::to_string(out.step_count) + " key_steps=" +
      std::to_string(out.key_steps) + " refusal_steps=" +
      std::to_string(out.refusal_steps) + " focus_moves=" +
      std::to_string(out.focus_moves) + " enter_toggles=" +
      std::to_string(out.enter_toggles) +
      " markers=[v]=expanded,[>]=collapsed"
      " focus_glyph=> ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  std::uint64_t h = kHashSeed;
  for (const AiclMarkerKeyboardNavStep& step : out.steps) {
    h = hash_str(h, step.label);
    h = hash_str(h, step.key);
    h = hash_str(h, step.glyph_sequence);
    h = hash_str(h, step.focused_after);
    h = hash_mix(h, step.refused ? 1u : 2u);
    h = hash_mix(h, step.marker_text.hash);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Dual text merged with both progress event streams.
struct ImportBatchProgressStreamRunSummary {
  int workers = 0;
  std::int64_t event_count = 0;
  std::int64_t queued = 0;
  std::int64_t started = 0;
  std::int64_t progress = 0;
  std::int64_t terminal = 0;
  std::int64_t done = 0;
  std::int64_t failed = 0;
  std::int64_t cancelled = 0;
  std::int64_t timeout = 0;
};

struct ImportBatchDualTextProgressStream {
  std::string error;  // "" when the merge rendered
  ImportBatchDualTextThreadBatch thread_batch;  // advance29
  std::vector<ImportBatchProgressStreamRunSummary> runs;
  std::uint64_t canonical_hash = 0;  // workers=1 run's
  bool canonical_equal = false;
  bool stream_counts_equal = false;
  bool terminal_equal = false;
  bool deterministic = false;
  int formal_assets_present = 0;  // asserted 0
  // Dual text, then both event streams in sequence
  // order, then the formal_assets_present=0 footer
  // as the last line. Empty on refusal.
  std::string merged_text;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // deterministic summary lines
  bool ok() const { return error.empty(); }
};

// Reports overload: workers/formal shape and stream
// re-validation first (named refusals, no text),
// then the advance29 dual text, then the merged
// rendering. Differing runs are a deterministic=
// false verdict with text, never softened.
inline ImportBatchDualTextProgressStream
render_import_batch_dual_text_progress_stream(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressDeterminismReportConfig&
        report_cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {},
    const ImportBatchDeterministicDualTextConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  ImportBatchDualTextProgressStream out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.thread_batch = ImportBatchDualTextThreadBatch{};
    out.runs.clear();
    out.canonical_hash = 0;
    out.canonical_equal = false;
    out.stream_counts_equal = false;
    out.terminal_equal = false;
    out.deterministic = false;
    out.merged_text.clear();
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_DUAL_TEXT_PROGRESS_STREAM_";
  if (worker_counts != std::vector<int>({1, 4}) ||
      reports.size() != 2)
    return refuse(prefix + "WORKERS_1_4_REQUIRED:reports=" +
                  std::to_string(reports.size()) +
                  ":worker_counts=" +
                  std::to_string(worker_counts.size()) +
                  ":expected=workers1,4");
  for (std::size_t i = 0; i < reports.size(); ++i)
    if (reports[i].formal_assets_present != 0)
      return refuse(prefix + "FORMAL_ASSETS_PRESENT:run=" +
                    std::to_string(i) + ":workers=" +
                    std::to_string(worker_counts[i]) +
                    ":formal_assets_present=" +
                    std::to_string(
                        reports[i].formal_assets_present) +
                    ":expected=0");

  // Re-validate each event stream here; the report's
  // own stream_validation_error claim is not trusted.
  std::vector<ImportBatchProgressStreamRunSummary> runs;
  for (std::size_t i = 0; i < reports.size(); ++i) {
    const ImportBatchProgressReport& report = reports[i];
    const std::string at = ":run=" + std::to_string(i) +
                           ":workers=" +
                           std::to_string(worker_counts[i]);
    if (!report.ok())
      return refuse(prefix + "REPORT_REFUSED" + at + ":" +
                    report.error);
    if (!report.stream_validation_error.empty())
      return refuse(prefix + "STREAM_INVALID" + at + ":" +
                    report.stream_validation_error);
    if (report.terminal_by_item.empty())
      return refuse(prefix + "TERMINAL_TABLE_EMPTY" + at);
    std::vector<std::string> schedule_order;
    std::set<std::string> schedule_ids;
    for (const auto& [id, kind] : report.terminal_by_item) {
      (void)kind;
      if (id.empty() ||
          advance22_detail::has_control_char(id) ||
          id.find(' ') != std::string::npos ||
          !schedule_ids.insert(id).second)
        return refuse(prefix + "SCHEDULE_ID_INVALID" + at +
                      ":item=" + id);
      schedule_order.push_back(id);
    }
    const std::string stream_error =
        validate_import_batch_progress_events(report.events,
                                             schedule_order);
    if (!stream_error.empty())
      return refuse(prefix + "STREAM_INVALID" + at + ":" +
                    stream_error);
    ImportBatchProgressStreamRunSummary summary;
    summary.workers = worker_counts[i];
    summary.event_count =
        static_cast<std::int64_t>(report.events.size());
    std::vector<std::string> terminal_kind_by_item(
        schedule_order.size());
    for (const ImportBatchProgressEvent& e : report.events) {
      const std::string kind =
          import_batch_progress_kind_name(e.kind);
      if (advance22_detail::has_control_char(e.detail))
        return refuse(prefix + "EVENT_DETAIL_INVALID" + at +
                      ":sequence=" +
                      std::to_string(e.sequence) +
                      ":item=" + e.item_id);
      if (e.schedule_index < 0 ||
          e.schedule_index >=
              static_cast<int>(schedule_order.size()) ||
          schedule_order[static_cast<std::size_t>(
              e.schedule_index)] != e.item_id)
        return refuse(prefix + "EVENT_SCHEDULE_MISMATCH" +
                      at + ":sequence=" +
                      std::to_string(e.sequence) +
                      ":item=" + e.item_id +
                      ":schedule_index=" +
                      std::to_string(e.schedule_index));
      const bool terminal =
          import_batch_progress_is_terminal(e.kind);
      if (terminal) {
        ++summary.terminal;
        terminal_kind_by_item[static_cast<std::size_t>(
            e.schedule_index)] = kind;
        if (e.total !=
                static_cast<std::int64_t>(
                    schedule_order.size()) ||
            e.completed < 1 ||
            e.completed > e.total ||
            !std::isfinite(e.fraction) ||
            std::abs(e.fraction -
                     static_cast<double>(e.completed) /
                         static_cast<double>(e.total)) >
                1e-9)
          return refuse(prefix + "EVENT_TERMINAL_SHAPE" + at +
                        ":sequence=" +
                        std::to_string(e.sequence) +
                        ":item=" + e.item_id +
                        ":completed=" +
                        std::to_string(e.completed) +
                        ":total=" + std::to_string(e.total) +
                        ":fraction=" +
                        fmt_fixed(e.fraction, 3));
      } else if (e.completed != -1 || e.fraction != -1.0) {
        return refuse(prefix + "EVENT_LIVE_SHAPE" + at +
                      ":sequence=" +
                      std::to_string(e.sequence) +
                      ":item=" + e.item_id + ":kind=" + kind +
                      ":completed=" +
                      std::to_string(e.completed) +
                      ":expected=-1/-1.000");
      }
      switch (e.kind) {
        case ImportBatchProgressKind::Queued:
          ++summary.queued;
          break;
        case ImportBatchProgressKind::Started:
          ++summary.started;
          break;
        case ImportBatchProgressKind::Progress:
          ++summary.progress;
          break;
        case ImportBatchProgressKind::Done:
          ++summary.done;
          break;
        case ImportBatchProgressKind::Failed:
          ++summary.failed;
          break;
        case ImportBatchProgressKind::Cancelled:
          ++summary.cancelled;
          break;
        case ImportBatchProgressKind::Timeout:
          ++summary.timeout;
          break;
      }
    }
    const std::int64_t items =
        static_cast<std::int64_t>(schedule_order.size());
    if (summary.queued != items ||
        summary.terminal != items || summary.started <= 0 ||
        summary.progress <= 0)
      return refuse(prefix + "STREAM_SHAPE" + at +
                    ":items=" + std::to_string(items) +
                    ":queued=" + std::to_string(summary.queued) +
                    ":started=" +
                    std::to_string(summary.started) +
                    ":progress=" +
                    std::to_string(summary.progress) +
                    ":terminal=" +
                    std::to_string(summary.terminal) +
                    ":expected=queued/terminal=items,"
                    "started/progress>0");
    for (std::size_t k = 0; k < schedule_order.size(); ++k)
      if (terminal_kind_by_item[k] !=
          report.terminal_by_item[k].second)
        return refuse(prefix + "TERMINAL_KIND_MISMATCH" + at +
                      ":item=" + schedule_order[k] +
                      ":stream=" + terminal_kind_by_item[k] +
                      ":table=" +
                      report.terminal_by_item[k].second);
    // Report kind counts must match the stream itself.
    const std::pair<const char*, std::int64_t> counted[] = {
        {"QUEUED", summary.queued},
        {"STARTED", summary.started},
        {"PROGRESS", summary.progress},
        {"DONE", summary.done},
        {"FAILED", summary.failed},
        {"CANCELLED", summary.cancelled},
        {"TIMEOUT", summary.timeout}};
    for (const auto& [name, count] : counted) {
      const auto it = report.event_kind_counts.find(name);
      const std::int64_t claimed =
          it == report.event_kind_counts.end() ? 0 : it->second;
      if (claimed != count)
        return refuse(prefix + "STREAM_COUNTS_MISMATCH" + at +
                      ":kind=" + name + ":claimed=" +
                      std::to_string(claimed) +
                      ":stream=" + std::to_string(count));
    }
    for (const auto& [name, count] :
         report.event_kind_counts) {
      (void)count;
      bool known = false;
      for (const auto& [known_name, known_count] : counted) {
        (void)known_count;
        if (name == known_name) known = true;
      }
      if (!known)
        return refuse(prefix + "STREAM_COUNTS_UNKNOWN_KIND" +
                      at + ":kind=" + name);
    }
    runs.push_back(summary);
  }

  ImportBatchDualTextThreadBatch thread_batch =
      render_import_batch_dual_text_thread_batch(
          reports, worker_counts, report_cfg, canonical_cfg,
          cfg);
  if (!thread_batch.ok())
    return refuse(prefix + "THREAD_BATCH_REFUSED:" +
                  thread_batch.error);
  if (thread_batch.formal_assets_present != 0 ||
      thread_batch.dual.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:dual=" +
                  std::to_string(
                      thread_batch.dual.formal_assets_present) +
                  ":expected=0");

  out.runs = runs;
  out.canonical_hash = thread_batch.canonical_hash;
  out.canonical_equal = thread_batch.canonical_equal;
  const ImportBatchProgressStreamRunSummary& a = runs[0];
  const ImportBatchProgressStreamRunSummary& b = runs[1];
  out.stream_counts_equal =
      a.event_count == b.event_count && a.queued == b.queued &&
      a.started == b.started && a.progress == b.progress &&
      a.terminal == b.terminal && a.done == b.done &&
      a.failed == b.failed && a.cancelled == b.cancelled &&
      a.timeout == b.timeout;
  out.terminal_equal =
      reports[0].terminal_by_item ==
      reports[1].terminal_by_item;
  out.deterministic = thread_batch.deterministic &&
                      out.stream_counts_equal &&
                      out.terminal_equal;
  out.formal_assets_present = 0;

  // Merged rendering: dual text verbatim, then each
  // run's stream in sequence order, then the footer.
  std::string merged = thread_batch.dual.text;
  if (merged.empty() || merged.back() != '\n')
    return refuse(prefix + "DUAL_TEXT_SHAPE");
  for (std::size_t i = 0; i < reports.size(); ++i) {
    const ImportBatchProgressStreamRunSummary& s = runs[i];
    merged += "[PROGRESS EVENT STREAM] workers=" +
              std::to_string(s.workers) + " events=" +
              std::to_string(s.event_count) + " queued=" +
              std::to_string(s.queued) + " started=" +
              std::to_string(s.started) + " progress=" +
              std::to_string(s.progress) + " terminal=" +
              std::to_string(s.terminal) + " done=" +
              std::to_string(s.done) + " failed=" +
              std::to_string(s.failed) + " cancelled=" +
              std::to_string(s.cancelled) + " timeout=" +
              std::to_string(s.timeout) + "\n";
    for (const ImportBatchProgressEvent& e :
         reports[i].events) {
      merged += "seq=" + std::to_string(e.sequence) +
                " item=" + e.item_id + " kind=" +
                import_batch_progress_kind_name(e.kind) +
                " schedule_index=" +
                std::to_string(e.schedule_index) +
                " completed=" + std::to_string(e.completed) +
                " total=" + std::to_string(e.total) +
                " fraction=" + fmt_fixed(e.fraction, 3) +
                " detail=" + e.detail + "\n";
    }
  }
  merged += "formal_assets_present=0 workers=1,4"
            " canonical_hash=" +
            advance21_detail::hex64(out.canonical_hash) +
            " canonical_equal=" +
            bool_name(out.canonical_equal) +
            " stream_counts_equal=" +
            bool_name(out.stream_counts_equal) +
            " terminal_equal=" + bool_name(out.terminal_equal) +
            " deterministic=" + bool_name(out.deterministic) +
            " real_gpu=NOT_VERIFIED\n";
  out.merged_text = merged;

  out.lines = thread_batch.lines;
  for (const ImportBatchProgressStreamRunSummary& s : runs)
    out.lines.push_back(
        "M11_DUAL_TEXT_PROGRESS_STREAM_RUN workers=" +
        std::to_string(s.workers) + " events=" +
        std::to_string(s.event_count) + " queued=" +
        std::to_string(s.queued) + " started=" +
        std::to_string(s.started) + " progress=" +
        std::to_string(s.progress) + " terminal=" +
        std::to_string(s.terminal) + " done=" +
        std::to_string(s.done) + " failed=" +
        std::to_string(s.failed) + " cancelled=" +
        std::to_string(s.cancelled) + " timeout=" +
        std::to_string(s.timeout) +
        " formal_assets_present=0");
  out.lines.push_back(
      "M11_DUAL_TEXT_PROGRESS_STREAM workers=1,4"
      " canonical_hash=" +
      advance21_detail::hex64(out.canonical_hash) +
      " canonical_equal=" + bool_name(out.canonical_equal) +
      " stream_counts_equal=" +
      bool_name(out.stream_counts_equal) +
      " terminal_equal=" + bool_name(out.terminal_equal) +
      " deterministic=" + bool_name(out.deterministic) +
      " dual_hash=" +
      advance21_detail::hex64(thread_batch.dual.hash) +
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  out.thread_batch = std::move(thread_batch);
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.canonical_hash);
  h = hash_mix(h, out.deterministic ? 1u : 2u);
  h = hash_mix(h, out.stream_counts_equal ? 3u : 4u);
  for (const ImportBatchProgressStreamRunSummary& s : runs) {
    h = hash_mix(h, static_cast<std::uint64_t>(s.workers));
    h = hash_mix(h, static_cast<std::uint64_t>(s.event_count));
    h = hash_mix(h, static_cast<std::uint64_t>(s.progress));
    h = hash_mix(h, static_cast<std::uint64_t>(s.done));
    h = hash_mix(h, static_cast<std::uint64_t>(s.failed));
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
