// Shuttleforge M8-M11 advance, thirty-fourth cut
// (2026-12-26, based on advance33). Wiring pieces
// only; M8 is not touched by this cut:
//
//  M9+: rotating spot-check encode, second round,
//      camera class -- run_vbv_rotate2_camera_
//      encode() is the advance29 rotation at index 5
//      (camera_motion again, second round of the
//      four classes, after advance33's index 4
//      synthetic_static) with the profile pinned to
//      tight_2p5m (bitrate 2500000, maxrate 2800000,
//      bufsize 560000): the VBV bound 3360000
//      exceeds the 3000000 window cap, so
//      guarantees_window_cap is false, written out
//      explicitly and dual-checked against both the
//      bound and the dry category summary
//      (advance29); upgrading it to true or any
//      other profile refuses by name. The frame
//      source must disclose itself synthetic AND
//      derived AND carry the not_original_capture
//      and not_fresh_per_frame_rerender tokens: this
//      cut's frames are a synthetic derived pan-crop,
//      never a fresh per-frame re-render, never an
//      original capture and never a camera capture
//      (advance30 camera disclosure caliber,
//      tightened to the advance33 token shape); a
//      capture claim, a fresh claim or a missing
//      disclosure token refuses by name.
//      real_encode is explicit as in advance29-33
//      (true requires ffmpeg+libx264, false requires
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
//  M10+: full chain with THREE localized tampers --
//      run_av_offset_svg_batch_full_chain_multi_
//      localized() extends the advance33 twelve-
//      stage two-tamper full chain to three
//      localized documents in eleven named stages:
//      export -> index -> verify_clean -> tamper_x3
//      -> verify_refused -> localized_x3 ->
//      restore_x3 -> verify_restored -> audit_multi
//      -> cross_check -> reverify. The advance30
//      chain, advance31 audit renderer and
//      advance32 cross-check are all two-localized
//      shaped, so the three-localized chain /
//      audit_multi(3) JSON / cross-check are built
//      in this layer (old headers untouched) with
//      the same discipline: pre-write shape refusals
//      (tamper count/duplicate/unknown, too few
//      documents) leave the directory untouched,
//      tampered bytes are restored before any
//      verdict, forged audit/index artifacts refuse
//      through the cross-check by name, and cross
//      fields (localized ids/positions/offsets,
//      mismatched/unaffected, total bytes, verify
//      hash) must agree across chain, audit and
//      cross-check or the whole chain refuses by
//      name with no lines/stages (no half chain).
//      Pure file/data; real vsync / GPU / audio
//      NOT_VERIFIED.
//
//  AICL+: event-merge stream joined to a per-step
//      text render sequence -- build_aicl_event_
//      merge_text_sequence() runs the advance33
//      detail+diff event merge and renders it as a
//      fixed-width per-step text sequence: one
//      [STEP i/N] header per step (zero-event steps
//      included, seq=none), then two fixed-width
//      lines per event of that step (provenance
//      carrying seq / step_index / step / kind /
//      marker / sources, then the verbatim event),
//      a sequence_hash line (FNV-1a over every line
//      before it, scope written out) and an
//      a3_online_authorized=false footer. Markers
//      are pinned per kind (ENTER_EXPAND=[v],
//      ENTER_COLLAPSE=[>], ENTER_TOGGLE_PRUNED=[x]).
//      The render overload re-validates a handed-in
//      merge before any byte is emitted: sequence
//      numbers 1..N, step order, kind/source/count
//      agreement, and a one-to-one correspondence
//      between events and the advance33 merge text
//      lines (provenance + verbatim); any tamper
//      refuses by name with no text and no steps
//      (no half sequence). The demo drives it from
//      real .aicl files (three packages, healthy ->
//      broken/rollback -> healed). AiPolicy is never
//      widened, A3 online channel still
//      unauthorized (a3_online_authorized=false,
//      asserted offline in the demo), not done, no
//      GUI.
//
//  M11+: advance33 merged text + advance32 chain
//      console verify rows consolidated into one
//      report text -- render_import_batch_merged_
//      chain_console_report() takes the advance33
//      chain+deterministic merged text ([1/3]
//      section, verbatim) and the advance32 hash-
//      chain console verify rows ([2/3] section:
//      header, columns, five fixed-width segment
//      rows, footer) and synthesizes a single
//      fixed-width consolidated report with a [3/3]
//      verdict (chain_hash / deterministic_hash /
//      merged_hash), a report_hash line (FNV-1a
//      over every line before it, scope written
//      out) and a formal_assets_present=0 footer as
//      the last line. Section order, line width,
//      both artifact hashes, the merged_hash
//      preimage and the row-for-row agreement
//      between the console rows and the rows inside
//      the merged text are re-checked here; a
//      tampered row/text, a forged hash, a nonzero
//      formal count, an unasserted toy fixture or a
//      width mismatch refuses by name with no text.
//      The reports overload builds both artifacts
//      from the same workers={1,4} reports (the
//      demo produces them with the real std::thread
//      pool, twice, and asserts the consolidated
//      text and its hash are identical across
//      rounds; toy fixture, never formal, written
//      out). Pure text over caller reports; real
//      GPU NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance33.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Rotating spot-check encode, second round,
// camera_motion class, tight_2p5m pinned,
// guarantees=false (bound 3360000 > cap 3000000).
inline constexpr std::int64_t
    kVbvRotate2CameraBitrateBps = 2'500'000;
inline constexpr std::int64_t
    kVbvRotate2CameraMaxrateBps = 2'800'000;
inline constexpr std::int64_t
    kVbvRotate2CameraBufsizeBits = 560'000;
// maxrate + bufsize = 3360000 > 3000000 cap.
inline constexpr std::int64_t kVbvRotate2CameraBoundBps =
    kVbvRotate2CameraMaxrateBps +
    kVbvRotate2CameraBufsizeBits;
inline constexpr const char* kVbvRotate2CameraProfile =
    "tight_2p5m";
inline constexpr const char*
    kVbvRotate2CameraNotCaptureToken =
        "not_original_capture";
inline constexpr const char*
    kVbvRotate2CameraNotFreshToken =
        "not_fresh_per_frame_rerender";

struct VbvRotate2CameraEncode {
  std::string error;  // "" when judged (held or not)
  VbvDryBatchRotateEncode rotate;  // advance29, index 5
  std::string profile_name = kVbvRotate2CameraProfile;
  bool real_encode = false;
  bool held = false;
  bool window_within_cap = false;
  bool psnr_above_floor = false;
  // Always false: bound 3360000 > cap 3000000. A
  // measured pass never upgrades it.
  bool guarantees_window_cap = false;
  std::int64_t vbv_bound_bps = kVbvRotate2CameraBoundBps;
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
// at rotation index 5 (second round) and tight_2p5m.
// Profile/guarantees/disclosure shape refuses by
// name here; everything else (dry batch, category,
// encoder honesty, guarantees dual check against
// bound AND dry summary, held verdict) is the
// advance29 layer at rotation index 5, wrapped by
// name.
inline VbvRotate2CameraEncode
run_vbv_rotate2_camera_encode(
    const std::vector<VbvFourCategoryDryBatchInput>&
        dry_inputs,
    const VbvRotateEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate2CameraEncode out;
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
  const std::string prefix = "M9_ROTATE2_CAMERA_ENCODE_";
  if (vbv_rotate_category(5) != "camera_motion")
    return refuse(prefix + "ROTATION_DRIFT:index=5:selected=" +
                  vbv_rotate_category(5) +
                  ":expected=camera_motion");
  if (obs.category != "camera_motion")
    return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                           "index=5:selected=camera_motion"
                           ":observation=" +
                  obs.category);
  if (obs.bitrate_bps != kVbvRotate2CameraBitrateBps ||
      obs.maxrate_bps != kVbvRotate2CameraMaxrateBps ||
      obs.bufsize_bits != kVbvRotate2CameraBufsizeBits ||
      obs.window_cap_bps != kVbvRotateWindowCapBps)
    return refuse(prefix + "PROFILE_MISMATCH:profile=" +
                  std::string(kVbvRotate2CameraProfile) +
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
                           ":never_upgraded=true");
  // Frame disclosure: synthetic + derived +
  // not_original_capture + not_fresh token, never a
  // capture claim, never a fresh-rerender claim.
  // Impersonation (capture/fresh claim) is named
  // before a merely missing token. The negated
  // tokens themselves are not claims.
  const std::string& src = obs.frame_source;
  const bool has_not_capture =
      src.find(kVbvRotate2CameraNotCaptureToken) !=
      std::string::npos;
  const bool has_not_fresh =
      src.find(kVbvRotate2CameraNotFreshToken) !=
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
                  kVbvRotate2CameraNotCaptureToken + "+" +
                  kVbvRotate2CameraNotFreshToken);

  VbvDryBatchRotateEncode rotate =
      run_vbv_dry_batch_rotate_encode(dry_inputs, 5, obs);
  if (!rotate.ok())
    return refuse(prefix + "ROTATE_REFUSED:" + rotate.error);
  if (rotate.selected_category != "camera_motion" ||
      rotate.rotation_index != 5 ||
      rotate.vbv_bound_bps != kVbvRotate2CameraBoundBps ||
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
      "M9_ROTATE2_CAMERA_ENCODE rotation_index=5"
      " rotation_round=2"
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
  h = hash_mix(h, 5u);  // rotation_index, second round
  h = hash_mix(h, out.held ? 1u : 2u);
  h = hash_mix(h, 3u);  // guarantees_window_cap=false
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Full chain with three localized tampers. The
// advance30/31/32 layers are two-localized shaped;
// the three-localized chain, audit_multi(3) JSON
// and cross-check live in this layer.
struct AvOffsetSvgBatchThreeTamperConfig {
  // Exactly three distinct document ids; one byte
  // is flipped (same size) in each between the
  // clean and restored verifications. Index never
  // touched.
  std::vector<std::string> tamper_ids;
  AvOffsetSvgBatchConfig export_cfg;
  AvOffsetSvgBatchVerifyConfig verify_cfg;
};

struct AvOffsetSvgBatchThreeTamperChain {
  std::string error;  // "" when the chain held
  AvOffsetSvgBatchExport exported;
  AvOffsetSvgBatchVerification clean;
  // Named refusal the tampered batch produced
  // (HASH_MISMATCH:<first tampered in index order>).
  std::string tamper_error;
  // Per-document audit while tampered, index order:
  // exactly the three localized documents mismatch.
  std::vector<AvOffsetSvgBatchDocumentAudit> audit;
  std::vector<std::string> mismatched_ids;  // index order
  std::vector<std::string> localized_ids;   // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;  // per localized
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::int64_t document_count = 0;
  AvOffsetSvgBatchVerification restored;
  // Execution order, fixed on success (the first
  // eight stages of the full chain).
  std::vector<std::string> stages;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
av_offset_svg_batch_three_tamper_stages() {
  static const std::vector<std::string> kStages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored"};
  return kStages;
}

// Export -> index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 (per-document
// audit scan) -> restore_x3 -> verify_restored.
// Pre-write shape refusals leave the directory
// untouched; later refusals restore all three
// documents whenever they were touched and return
// no lines/stages/localization (no half result).
inline AvOffsetSvgBatchThreeTamperChain
run_av_offset_svg_batch_three_tamper_localization_chain(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchThreeTamperChain out;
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
      "M10_SVG_BATCH_THREE_TAMPER_CHAIN_";
  if (cfg.tamper_ids.size() != 3)
    return refuse(prefix + "TAMPER_COUNT_INVALID:tamper_"
                           "ids=" +
                  std::to_string(cfg.tamper_ids.size()) +
                  ":expected=3");
  {
    std::set<std::string> seen;
    for (const std::string& id : cfg.tamper_ids) {
      if (id.empty())
        return refuse(prefix + "TAMPER_ID_EMPTY");
      if (!seen.insert(id).second)
        return refuse(prefix + "TAMPER_ID_DUPLICATE:tamper_"
                               "id=" +
                      id +
                      ":three distinct documents "
                      "required");
    }
  }
  if (items.size() < 4)
    return refuse(prefix + "TOO_FEW_DOCUMENTS:documents=" +
                  std::to_string(items.size()) +
                  ":minimum=4 (three tampered, one "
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
  if (victim_positions.size() != 3)
    return refuse(prefix + "TAMPER_NOT_IN_INDEX:found=" +
                  std::to_string(victim_positions.size()) +
                  ":expected=3");
  const std::string first_tampered_id =
      out.exported.entries[victim_positions[0]].id;

  // Read originals, flip one byte in each document
  // (same size; offsets size/2, size/3, size/4 so
  // the three tamper points are distinguishable).
  struct Tampered {
    fs::path path;
    std::string file_name;
    std::string id;
    std::string original;
    std::int64_t offset = -1;
    bool written = false;
  };
  std::vector<Tampered> tampered;
  const std::size_t kDivisors[3] = {2, 3, 4};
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
    const std::size_t at = flipped.size() / kDivisors[k];
    flipped[at] = flipped[at] == '0' ? '1' : '0';
    if (flipped == t.original ||
        flipped.size() != t.original.size())
      return refuse(prefix + "TAMPER_NO_CHANGE:" +
                    e.file_name);
    t.offset = static_cast<std::int64_t>(at);
    tampered.push_back(std::move(t));
    if (!advance22_detail::write_file_bytes(
            tampered.back().path, flipped)) {
      for (const Tampered& done : tampered)
        if (done.written)
          advance22_detail::write_file_bytes(done.path,
                                             done.original);
      return refuse(prefix + "TAMPER_WRITE_FAILED:" +
                    e.file_name);
    }
    tampered.back().written = true;
  }
  auto restore_all = [&tampered]() {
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
  // while all three tampers are in place.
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
  // found; a failed restore is its own refusal.
  if (!restore_all())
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
    auto join = [](const std::vector<std::string>& ids) {
      std::string s;
      for (const std::string& id : ids) {
        if (!s.empty()) s += ",";
        s += id;
      }
      return s.empty() ? std::string("none") : s;
    };
    return refuse(prefix + "LOCALIZATION_MISMATCH:expected=" +
                  join(want_mismatched) +
                  ":mismatched=" + join(mismatched_ids));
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
      out.restored.total_bytes != out.clean.total_bytes ||
      out.restored.documents.size() !=
          out.exported.entries.size())
    return refuse(prefix + "RESTORED_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(out.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(out.restored.hash));
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i) {
    const AvOffsetSvgBatchEntry& e = out.exported.entries[i];
    const AvOffsetSvgBatchVerifiedDocument& d =
        out.restored.documents[i];
    if (d.id != e.id || d.hash != e.hash ||
        d.bytes != e.bytes ||
        d.peak_bucket_index != e.peak_bucket_index)
      return refuse(prefix + "RESTORED_ROW_MISMATCH:index=" +
                    std::to_string(i) + ":id=" + e.id +
                    ":restored_id=" + d.id);
  }

  out.audit = std::move(audit);
  out.mismatched_ids = mismatched_ids;
  out.localized_ids = want_mismatched;
  for (const std::size_t pos : victim_positions)
    out.localized_index_positions.push_back(
        static_cast<std::int64_t>(pos));
  for (const Tampered& t : tampered)
    out.tamper_offsets.push_back(t.offset);
  out.mismatched = 3;
  out.document_count =
      static_cast<std::int64_t>(out.exported.entries.size());
  out.unaffected = out.document_count - 3;
  out.stages = av_offset_svg_batch_three_tamper_stages();
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_THREE_TAMPER_CHAIN_STAGE stage=" +
        stage + " ok=true");
  out.lines.push_back(
      "M10_SVG_BATCH_THREE_TAMPER_EXPORT documents=" +
      std::to_string(out.document_count) + " total_bytes=" +
      std::to_string(out.exported.total_bytes) + " index=" +
      cfg.export_cfg.index_file_name + " index_bytes=" +
      std::to_string(out.exported.index_json.size()) +
      " index_bytes_match=true verify_clean_hash=" +
      advance21_detail::hex64(out.clean.hash));
  for (std::size_t k = 0; k < tampered.size(); ++k)
    out.lines.push_back(
        "M10_SVG_BATCH_THREE_TAMPER_TAMPERED id=" +
        tampered[k].id + " file=" + tampered[k].file_name +
        " index_position=" +
        std::to_string(out.localized_index_positions[k]) +
        " tamper_offset=" +
        std::to_string(tampered[k].offset) +
        " tamper_bytes=1 index_touched=false");
  out.lines.push_back(
      "M10_SVG_BATCH_THREE_TAMPER_VERIFY_REFUSED first_id=" +
      first_tampered_id + " error=\"" + out.tamper_error +
      "\"");
  for (const AvOffsetSvgBatchDocumentAudit& a : out.audit)
    out.lines.push_back(
        "M10_SVG_BATCH_THREE_TAMPER_AUDIT id=" + a.id +
        " file=" + a.file_name + " index_position=" +
        std::to_string(a.index_position) + " match=" +
        bool_name(a.matches) + " expected_hash=" +
        advance21_detail::hex64(a.expected_hash) +
        " actual_hash=" +
        advance21_detail::hex64(a.actual_hash) +
        " expected_bytes=" + std::to_string(a.expected_bytes) +
        " actual_bytes=" + std::to_string(a.actual_bytes));
  out.lines.push_back(
      "M10_SVG_BATCH_THREE_TAMPER_RESTORED restored=3"
      " verify_hash=" +
      advance21_detail::hex64(out.restored.hash) +
      " hash_matches_clean=true bytes_match_export=true");
  out.lines.push_back(
      "M10_SVG_BATCH_THREE_TAMPER_CHAIN documents=" +
      std::to_string(out.document_count) + " stages=" +
      std::to_string(out.stages.size()) +
      " localized_count=3 localized_ids=" +
      out.localized_ids[0] + "," + out.localized_ids[1] +
      "," + out.localized_ids[2] +
      " localized_index_positions=" +
      std::to_string(out.localized_index_positions[0]) + "," +
      std::to_string(out.localized_index_positions[1]) + "," +
      std::to_string(out.localized_index_positions[2]) +
      " mismatched=3 unaffected=" +
      std::to_string(out.unaffected) +
      " audit_json_two_id_layer_reused=false"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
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
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Three-tamper audit JSON with multi-localized
// entries (audit_multi(3); the advance31 renderer
// only accepts exactly two localized documents).
inline constexpr const char*
    kAvOffsetSvgBatchThreeTamperAuditSchema =
        "wf.m10.svg_batch_tamper_audit_multi3.v1";

struct AvOffsetSvgBatchThreeTamperAuditJson {
  std::string error;  // "" when the audit rendered
  std::string json;   // empty on refusal, never partial
  std::int64_t document_count = 0;
  // Index order, exactly the three localized docs.
  std::vector<AvOffsetSvgBatchLocalizedEntry> localized;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over json bytes
  bool ok() const { return error.empty(); }
};

// Render one three-tamper chain as the
// multi-localized audit JSON. Fixed key order,
// built by hand. The chain is re-validated strictly
// before any byte is emitted; a forged/inconsistent
// chain refuses by name with empty JSON, no lines.
inline AvOffsetSvgBatchThreeTamperAuditJson
render_av_offset_svg_batch_three_tamper_audit_json(
    const AvOffsetSvgBatchThreeTamperChain& chain) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  AvOffsetSvgBatchThreeTamperAuditJson out;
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
      "M10_SVG_BATCH_THREE_TAMPER_AUDIT_JSON_";
  if (!chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" + chain.error);
  if (chain.stages !=
      av_offset_svg_batch_three_tamper_stages())
    return refuse(prefix + "STAGES_UNEXPECTED:stages=" +
                  std::to_string(chain.stages.size()) +
                  ":expected=8");
  if (chain.audit.size() < 4)
    return refuse(prefix + "AUDIT_TOO_SMALL:documents=" +
                  std::to_string(chain.audit.size()) +
                  ":minimum=4");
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
  if (chain.localized_ids.size() != 3 ||
      chain.localized_index_positions.size() != 3 ||
      chain.tamper_offsets.size() != 3)
    return refuse(prefix + "LOCALIZED_COUNT_INVALID:ids=" +
                  std::to_string(chain.localized_ids.size()) +
                  ":positions=" +
                  std::to_string(
                      chain.localized_index_positions.size()) +
                  ":offsets=" +
                  std::to_string(chain.tamper_offsets.size()) +
                  ":expected=3/3/3");
  {
    std::set<std::string> seen;
    for (const std::string& id : chain.localized_ids)
      if (id.empty() || !seen.insert(id).second)
        return refuse(prefix + "LOCALIZED_ID_INVALID:id=" + id +
                      ":three distinct ids required");
  }
  if (chain.mismatched_ids != chain.localized_ids)
    return refuse(prefix + "MISMATCHED_SET_UNEXPECTED:"
                           "mismatched_count=" +
                  std::to_string(chain.mismatched_ids.size()) +
                  ":localized_count=3");
  if (chain.mismatched != 3 ||
      chain.unaffected != chain.document_count - 3)
    return refuse(prefix + "COUNTS_UNEXPECTED:mismatched=" +
                  std::to_string(chain.mismatched) +
                  ":unaffected=" +
                  std::to_string(chain.unaffected) +
                  ":documents=" +
                  std::to_string(chain.document_count) +
                  ":expected=3/" +
                  std::to_string(chain.document_count - 3));
  for (std::size_t k = 0; k < 3; ++k) {
    const std::int64_t pos =
        chain.localized_index_positions[k];
    if (pos < 0 || pos >= chain.document_count ||
        (k > 0 &&
         pos <= chain.localized_index_positions[k - 1]))
      return refuse(prefix + "LOCALIZED_POSITIONS_INVALID:"
                             "slot=" +
                    std::to_string(k) + ":position=" +
                    std::to_string(pos) +
                    ":expected=strictly_increasing_in_"
                    "range");
  }
  const std::string want_tamper_error =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" +
      chain.localized_ids[0];
  if (chain.tamper_error.rfind(want_tamper_error, 0) != 0)
    return refuse(prefix + "TAMPER_ERROR_UNEXPECTED:expected=" +
                  want_tamper_error +
                  ":actual=" + chain.tamper_error);
  if (!chain.clean.ok() || !chain.restored.ok() ||
      chain.clean.hash != chain.restored.hash ||
      chain.clean.documents.size() != chain.audit.size() ||
      chain.restored.documents.size() != chain.audit.size())
    return refuse(prefix + "VERIFY_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(chain.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(chain.restored.hash));

  const std::set<std::string> localized_set(
      chain.localized_ids.begin(), chain.localized_ids.end());
  std::set<std::string> ids;
  std::int64_t mismatched = 0;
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
                    ":localized_count=3");
    if (is_localized && hash_match)
      return refuse(prefix + "LOCALIZED_HASH_UNCHANGED" + at);
    if (!a.matches) ++mismatched;
  }
  if (mismatched != 3)
    return refuse(prefix + "MISMATCHED_COUNT:count=" +
                  std::to_string(mismatched) +
                  ":expected=3");
  std::vector<AvOffsetSvgBatchLocalizedEntry> localized;
  for (std::size_t k = 0; k < 3; ++k) {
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
  json += kAvOffsetSvgBatchThreeTamperAuditSchema;
  json += "\",\"document_count\":" +
          std::to_string(out.document_count) +
          ",\"localized_count\":3,\"localized\":[";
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
      "M10_SVG_BATCH_THREE_TAMPER_AUDIT_JSON schema=" +
      std::string(kAvOffsetSvgBatchThreeTamperAuditSchema) +
      " documents=" + std::to_string(out.document_count) +
      " localized_count=3 localized_ids=" + localized[0].id +
      "," + localized[1].id + "," + localized[2].id +
      " localized_index_positions=" +
      std::to_string(localized[0].index_position) + "," +
      std::to_string(localized[1].index_position) + "," +
      std::to_string(localized[2].index_position) +
      " tamper_offsets=" +
      std::to_string(localized[0].tamper_offset) + "," +
      std::to_string(localized[1].tamper_offset) + "," +
      std::to_string(localized[2].tamper_offset) +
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

// Three-localized audit JSON x batch index
// cross-check (the advance32 cross-check only
// accepts exactly two localized documents).
struct AvOffsetSvgBatchThreeLocalizedCrossCheck {
  std::string error;  // "" when both artifacts agree
  std::vector<AvOffsetSvgBatchMultiLocalizedCrossCheckRow>
      rows;  // empty on refusal, never partial
  std::int64_t document_count = 0;
  std::int64_t hash_checked = 0;
  std::int64_t peak_checked = 0;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::vector<std::string> localized_ids;  // index order
  std::vector<std::int64_t> localized_index_positions;
  std::vector<std::int64_t> tamper_offsets;
  std::int64_t total_bytes = 0;
  std::uint64_t verify_hash = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Cross-check one audit_multi(3) JSON against the
// batch export index and the export entries,
// document by document. Any inconsistency refuses
// by name naming document + field + both values,
// rows/lines empty (no half-finished cross-check).
inline AvOffsetSvgBatchThreeLocalizedCrossCheck
cross_check_av_offset_svg_batch_three_localized_audit_index(
    const AvOffsetSvgBatchThreeTamperAuditJson& audit,
    const AvOffsetSvgBatchExport& exported) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  using advance23_detail::JsonValue;
  AvOffsetSvgBatchThreeLocalizedCrossCheck out;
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
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "M10_SVG_BATCH_THREE_LOCALIZED_CROSS_CHECK_";
  if (!audit.ok())
    return refuse(prefix + "AUDIT_REFUSED:" + audit.error);
  if (!exported.ok())
    return refuse(prefix + "EXPORT_REFUSED:" +
                  exported.error);
  if (audit.json.empty() || exported.index_json.empty())
    return refuse(prefix + "ARTIFACT_EMPTY:audit_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":index_bytes=" +
                  std::to_string(exported.index_json.size()));
  if (audit.json.size() > kAvOffsetSvgBatchIndexMaxBytes ||
      exported.index_json.size() >
          kAvOffsetSvgBatchIndexMaxBytes)
    return refuse(prefix + "ARTIFACT_TOO_LARGE:audit_bytes=" +
                  std::to_string(audit.json.size()) +
                  ":index_bytes=" +
                  std::to_string(exported.index_json.size()) +
                  ":max=" +
                  std::to_string(
                      kAvOffsetSvgBatchIndexMaxBytes));

  JsonValue audit_root;
  {
    advance23_detail::JsonParser parser(audit.json);
    if (!parser.parse(audit_root))
      return refuse(prefix + "AUDIT_JSON_INVALID:" +
                    parser.error);
  }
  JsonValue index_root;
  {
    advance23_detail::JsonParser parser(
        exported.index_json);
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
      static_cast<std::int64_t>(exported.entries.size()) !=
          documents ||
      audit.document_count != documents)
    return refuse(prefix + "DOCUMENT_COUNT_MISMATCH:audit_json=" +
                  std::to_string(audit_count) +
                  ":audit_rows=" + std::to_string(documents) +
                  ":index_json=" +
                  std::to_string(index_count) +
                  ":index_documents=" +
                  std::to_string(index_docs.items.size()) +
                  ":export_entries=" +
                  std::to_string(exported.entries.size()) +
                  ":audit_struct=" +
                  std::to_string(audit.document_count));
  if (localized_count != 3 ||
      localized_arr.items.size() != 3 ||
      audit.localized.size() != 3 ||
      audit_mismatched != 3 ||
      audit_unaffected != documents - 3 ||
      audit.mismatched != audit_mismatched ||
      audit.unaffected != audit_unaffected)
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
                  ":expected=localized3/mismatched3");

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
    const AvOffsetSvgBatchLocalizedEntry& s =
        audit.localized[k];
    if (claim.id != s.id || claim.file != s.file ||
        claim.path != s.path ||
        claim.pos != s.index_position ||
        claim.offset != s.tamper_offset || claim.pos < 0 ||
        claim.pos >= documents)
      return refuse(prefix + "LOCALIZED_MISMATCH:slot=" +
                    std::to_string(k) + ":json_id=" + claim.id +
                    ":struct_id=" + s.id +
                    ":json_index_position=" +
                    std::to_string(claim.pos) +
                    ":struct_index_position=" +
                    std::to_string(s.index_position) +
                    ":json_tamper_offset=" +
                    std::to_string(claim.offset) +
                    ":struct_tamper_offset=" +
                    std::to_string(s.tamper_offset));
    claims.push_back(claim);
  }
  {
    std::set<std::string> claim_ids;
    bool order_ok = true;
    for (std::size_t k = 0; k < claims.size(); ++k) {
      if (claims[k].id.empty() ||
          !claim_ids.insert(claims[k].id).second)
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
    return refuse(prefix + "STAGES_UNEXPECTED");
  std::string verify_hash_text;
  std::uint64_t verify_hash = 0;
  if (!get_string(audit_root, "verify_hash",
                  verify_hash_text) ||
      !parse_hex64(verify_hash_text, verify_hash))
    return refuse(prefix + "VERIFY_HASH_FORMAT:verify_hash=" +
                  verify_hash_text);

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
        exported.entries[static_cast<std::size_t>(i)];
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
         a_actual_hash == a_expected_hash))
      return refuse(prefix + "LOCALIZED_ROW_MISMATCH" + at +
                    ":localized_id=" + claim->id +
                    ":match=" + bool_name(a_match->boolean));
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
  if (sum_bytes != index_total_bytes ||
      index_total_bytes != exported.total_bytes)
    return refuse(prefix + "TOTAL_BYTES_MISMATCH:sum=" +
                  std::to_string(sum_bytes) +
                  ":index_total_bytes=" +
                  std::to_string(index_total_bytes) +
                  ":export_total_bytes=" +
                  std::to_string(exported.total_bytes));

  if (audit.hash != advance20_detail::fnv1a(audit.json))
    return refuse(prefix + "AUDIT_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(audit.hash) +
                  ":fnv1a_json=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(audit.json)));
  {
    std::uint64_t h = kHashSeed;
    for (const AvOffsetSvgBatchEntry& e : exported.entries) {
      h = hash_str(h, e.id);
      h = hash_mix(h, e.hash);
      h = hash_mix(h, static_cast<std::uint64_t>(e.bytes));
    }
    h = hash_str(h, exported.index_json);
    if (exported.hash != h)
      return refuse(prefix + "EXPORT_HASH_DRIFT:struct_hash=" +
                    advance21_detail::hex64(exported.hash) +
                    ":rederived=" +
                    advance21_detail::hex64(h));
  }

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
  for (const AvOffsetSvgBatchMultiLocalizedCrossCheckRow&
           row : rows)
    out.lines.push_back(
        "M10_SVG_BATCH_THREE_LOCALIZED_CROSS_DOCUMENT id=" +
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
        " tamper_offset=" +
        std::to_string(row.tamper_offset));
  out.lines.push_back(
      "M10_SVG_BATCH_THREE_LOCALIZED_CROSS_CHECK documents=" +
      std::to_string(documents) +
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
      " total_bytes=" + std::to_string(sum_bytes) +
      " verify_hash=" + verify_hash_text +
      " peak_bucket_index_rederived=false"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_str(h, audit.json);
  h = hash_str(h, exported.index_json);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// Full chain: three localized tampers joined to
// audit_multi(3) + cross-check + final reverify.
struct AvOffsetSvgBatchFullChainMultiLocalized {
  std::string error;  // "" when the whole chain held
  AvOffsetSvgBatchThreeTamperChain chain;
  AvOffsetSvgBatchThreeTamperAuditJson audit;
  AvOffsetSvgBatchThreeLocalizedCrossCheck cross;
  // Final on-disk verification of the restored
  // directory, run after the cross-check.
  AvOffsetSvgBatchVerification reverified;
  // Execution order, fixed on success: the eight
  // three-tamper stages, then audit_multi,
  // cross_check and reverify.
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

// Export -> index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 -> restore_x3 ->
// verify_restored -> audit_multi -> cross_check ->
// reverify, all in one call over one directory.
// Any stage outside its expected named outcome, or
// any cross-field disagreement between chain /
// audit / cross-check, refuses by name with no
// lines and no stages (no half chain); the
// directory is left restored whenever the chain
// touched it.
inline AvOffsetSvgBatchFullChainMultiLocalized
run_av_offset_svg_batch_full_chain_multi_localized(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchThreeTamperConfig& cfg) {
  using namespace advance17_detail;
  AvOffsetSvgBatchFullChainMultiLocalized out;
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
      "M10_SVG_BATCH_FULL_CHAIN_MULTI_LOCALIZED_";
  out.chain =
      run_av_offset_svg_batch_three_tamper_localization_chain(
          items, output_dir, cfg);
  if (!out.chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" +
                  out.chain.error);
  if (out.chain.stages !=
          av_offset_svg_batch_three_tamper_stages() ||
      out.chain.document_count < 4 ||
      out.chain.localized_ids.size() != 3 ||
      out.chain.mismatched != 3 ||
      out.chain.unaffected != out.chain.document_count - 3 ||
      !out.chain.clean.ok() || !out.chain.restored.ok() ||
      out.chain.clean.hash != out.chain.restored.hash)
    return refuse(prefix + "CHAIN_SHAPE:documents=" +
                  std::to_string(out.chain.document_count) +
                  ":stages=" +
                  std::to_string(out.chain.stages.size()) +
                  ":mismatched=" +
                  std::to_string(out.chain.mismatched));

  out.audit =
      render_av_offset_svg_batch_three_tamper_audit_json(
          out.chain);
  if (!out.audit.ok())
    return refuse(prefix + "AUDIT_MULTI_REFUSED:" +
                  out.audit.error);
  out.cross =
      cross_check_av_offset_svg_batch_three_localized_audit_index(
          out.audit, out.chain.exported);
  if (!out.cross.ok())
    return refuse(prefix + "CROSS_CHECK_REFUSED:" +
                  out.cross.error);

  auto join_ids = [](const std::vector<std::string>& ids) {
    std::string s;
    for (const std::string& id : ids) {
      if (!s.empty()) s += ",";
      s += id;
    }
    return s.empty() ? std::string("none") : s;
  };
  std::vector<std::string> audit_ids;
  std::vector<std::int64_t> audit_positions;
  std::vector<std::int64_t> audit_offsets;
  for (const AvOffsetSvgBatchLocalizedEntry& e :
       out.audit.localized) {
    audit_ids.push_back(e.id);
    audit_positions.push_back(e.index_position);
    audit_offsets.push_back(e.tamper_offset);
  }
  if (audit_ids != out.chain.localized_ids ||
      audit_positions !=
          out.chain.localized_index_positions ||
      audit_offsets != out.chain.tamper_offsets ||
      out.cross.localized_ids != out.chain.localized_ids ||
      out.cross.localized_index_positions !=
          out.chain.localized_index_positions ||
      out.cross.tamper_offsets != out.chain.tamper_offsets)
    return refuse(prefix + "LOCALIZED_DISAGREE:chain=" +
                  join_ids(out.chain.localized_ids) +
                  ":audit=" + join_ids(audit_ids) +
                  ":cross=" +
                  join_ids(out.cross.localized_ids));
  if (out.audit.document_count != out.chain.document_count ||
      out.cross.document_count != out.chain.document_count ||
      out.audit.mismatched != 3 || out.cross.mismatched != 3 ||
      out.audit.unaffected != out.chain.unaffected ||
      out.cross.unaffected != out.chain.unaffected ||
      out.cross.hash_checked != out.chain.document_count ||
      out.cross.peak_checked != out.chain.document_count ||
      out.cross.total_bytes !=
          out.chain.exported.total_bytes ||
      out.cross.verify_hash != out.chain.clean.hash)
    return refuse(prefix + "COUNT_DISAGREE:documents=" +
                  std::to_string(out.chain.document_count) +
                  ":audit_documents=" +
                  std::to_string(out.audit.document_count) +
                  ":cross_documents=" +
                  std::to_string(out.cross.document_count) +
                  ":cross_total_bytes=" +
                  std::to_string(out.cross.total_bytes) +
                  ":export_total_bytes=" +
                  std::to_string(
                      out.chain.exported.total_bytes) +
                  ":cross_verify_hash=" +
                  advance21_detail::hex64(
                      out.cross.verify_hash) +
                  ":clean_hash=" +
                  advance21_detail::hex64(
                      out.chain.clean.hash));

  // Final reverify: the restored directory on disk,
  // after the cross-check, still verifies clean
  // with the clean hash.
  out.reverified =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.reverified.ok())
    return refuse(prefix + "REVERIFY_REFUSED:" +
                  out.reverified.error);
  if (out.reverified.hash != out.chain.clean.hash ||
      out.reverified.total_bytes !=
          out.chain.exported.total_bytes ||
      static_cast<std::int64_t>(
          out.reverified.documents.size()) !=
          out.chain.document_count)
    return refuse(prefix + "REVERIFY_DRIFT:reverified_hash=" +
                  advance21_detail::hex64(
                      out.reverified.hash) +
                  ":clean_hash=" +
                  advance21_detail::hex64(
                      out.chain.clean.hash));

  out.stages = av_offset_svg_batch_three_tamper_stages();
  out.stages.push_back("audit_multi");
  out.stages.push_back("cross_check");
  out.stages.push_back("reverify");
  out.document_count = out.chain.document_count;
  out.localized_ids = out.chain.localized_ids;
  out.localized_index_positions =
      out.chain.localized_index_positions;
  out.tamper_offsets = out.chain.tamper_offsets;
  out.mismatched = out.chain.mismatched;
  out.unaffected = out.chain.unaffected;
  out.total_bytes = out.chain.exported.total_bytes;
  out.verify_hash = out.chain.clean.hash;
  for (const std::string& line : out.chain.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.audit.lines)
    out.lines.push_back(line);
  for (const std::string& line : out.cross.lines)
    out.lines.push_back(line);
  for (const std::string& stage : out.stages)
    out.lines.push_back(
        "M10_SVG_BATCH_FULL_CHAIN_MULTI_LOCALIZED_STAGE "
        "stage=" +
        stage + " ok=true");
  out.lines.push_back(
      "M10_SVG_BATCH_FULL_CHAIN_MULTI_LOCALIZED documents=" +
      std::to_string(out.document_count) +
      " stages=" + std::to_string(out.stages.size()) +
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
      " hash_checked=" +
      std::to_string(out.cross.hash_checked) +
      " peak_checked=" +
      std::to_string(out.cross.peak_checked) +
      " total_bytes=" + std::to_string(out.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.verify_hash) +
      " audit_hash=" + advance21_detail::hex64(out.audit.hash) +
      " cross_hash=" + advance21_detail::hex64(out.cross.hash) +
      " reverified=true"
      " peak_bucket_index_rederived=false"
      " real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.chain.hash);
  h = hash_mix(h, out.audit.hash);
  h = hash_mix(h, out.cross.hash);
  h = hash_mix(h, out.reverified.hash);
  for (const std::string& s : out.stages) h = hash_str(h, s);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Advance33 event-merge stream rendered as a
// per-step fixed-width text sequence.
struct AiclEventMergeTextSequenceConfig {
  int width = 100;
  // A widened claim refuses; this layer never widens.
  bool ai_policy_widened = false;
};

// Pinned marker per event kind; "" for unknown.
inline std::string aicl_event_merge_marker(
    const std::string& kind) {
  if (kind == "ENTER_EXPAND") return "[v]";
  if (kind == "ENTER_COLLAPSE") return "[>]";
  if (kind == "ENTER_TOGGLE_PRUNED") return "[x]";
  return "";
}

struct AiclEventMergeTextStep {
  std::int64_t step_index = -1;
  std::string label;
  std::string key;
  std::int64_t event_count = 0;
  std::int64_t first_sequence = -1;  // -1: no events
  std::int64_t last_sequence = -1;
  // [STEP i/N] header plus two fixed-width lines
  // per event of this step. Empty on refusal.
  std::string text;
  std::uint64_t hash = 0;  // FNV-1a over text
};

struct AiclEventMergeTextSequence {
  std::string error;  // "" when the sequence rendered
  AiclDetailDiffEventMerge merge;  // advance33
  std::vector<AiclEventMergeTextStep> steps;
  std::int64_t step_count = 0;
  std::int64_t event_count = 0;
  std::int64_t steps_with_events = 0;
  std::int64_t deduped_events = 0;
  std::int64_t detail_only_events = 0;
  std::int64_t expand_events = 0;
  std::int64_t collapse_events = 0;
  std::int64_t prune_events = 0;
  // Header + per-step blocks + sequence_hash line +
  // footer, every line exactly cfg.width. Empty on
  // refusal.
  std::string text;
  std::int64_t line_count = 0;
  // FNV-1a over every text line before the
  // sequence_hash line (scope written in the text).
  std::uint64_t sequence_hash = 0;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Render one advance33 event merge as the per-step
// text sequence. The merge is re-validated first
// (sequence numbers, step order, kind/source/count
// agreement, one-to-one event <-> merge-text-line
// correspondence); any tamper refuses by name with
// no text and no steps (no half sequence).
inline AiclEventMergeTextSequence
render_aicl_event_merge_text_sequence(
    const AiclDetailDiffEventMerge& merge,
    const AiclEventMergeTextSequenceConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  AiclEventMergeTextSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merge = AiclDetailDiffEventMerge{};
    out.steps.clear();
    out.step_count = 0;
    out.event_count = 0;
    out.steps_with_events = 0;
    out.deduped_events = 0;
    out.detail_only_events = 0;
    out.expand_events = 0;
    out.collapse_events = 0;
    out.prune_events = 0;
    out.text.clear();
    out.line_count = 0;
    out.sequence_hash = 0;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "AICL_EVENT_MERGE_TEXT_SEQUENCE_";
  if (cfg.ai_policy_widened)
    return refuse(prefix +
                  "AI_POLICY_WIDENED:text sequence never "
                  "widens AiPolicy (A3 unauthorized)");
  if (cfg.width < kAiclPanelExpandedMarkerMinWidth ||
      cfg.width > kAiclPanelExpandedMarkerMaxWidth)
    return refuse(prefix + "WIDTH_INVALID:" +
                  std::to_string(cfg.width) + ":valid=" +
                  std::to_string(
                      kAiclPanelExpandedMarkerMinWidth) +
                  ".." +
                  std::to_string(
                      kAiclPanelExpandedMarkerMaxWidth));
  if (!merge.ok())
    return refuse(prefix + "MERGE_REFUSED:" + merge.error);
  if (merge.ai_policy_widened ||
      merge.a3_online_authorized ||
      merge.prune.ai_policy_widened ||
      merge.prune.a3_online_authorized)
    return refuse(prefix + "MERGE_POLICY_WIDENED:"
                           "ai_policy_widened/a3_online_"
                           "authorized must stay false");
  if (merge.step_count <= 0 ||
      static_cast<std::int64_t>(merge.prune.steps.size()) !=
          merge.step_count ||
      merge.events.empty() ||
      merge.detail_events !=
          static_cast<std::int64_t>(merge.events.size()) ||
      merge.diff_events != merge.deduped_events ||
      merge.deduped_events + merge.detail_only_events !=
          merge.detail_events ||
      merge.deduped_events <= 0 ||
      merge.expand_events + merge.collapse_events +
              merge.prune_events !=
          merge.detail_events)
    return refuse(prefix + "MERGE_SHAPE:steps=" +
                  std::to_string(merge.step_count) +
                  ":events=" +
                  std::to_string(merge.events.size()) +
                  ":detail=" +
                  std::to_string(merge.detail_events) +
                  ":deduped=" +
                  std::to_string(merge.deduped_events) +
                  ":detail_only=" +
                  std::to_string(merge.detail_only_events));

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  // One-to-one correspondence with the advance33
  // merge text: header + provenance/verbatim line
  // pair per event, every line exactly cfg.width.
  const std::vector<std::string> merge_lines =
      advance26_detail::split_fixed_lines(merge.text);
  if (merge_lines.size() != 1 + 2 * merge.events.size())
    return refuse(prefix + "MERGE_TEXT_LINE_COUNT:lines=" +
                  std::to_string(merge_lines.size()) +
                  ":events=" +
                  std::to_string(merge.events.size()) +
                  ":expected=1+2*events");
  for (const std::string& line : merge_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "MERGE_TEXT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":merge text width must equal cfg.width");
  if (merge_lines.front().rfind(
          "[DETAIL+DIFF EVENT STREAM]", 0) != 0 ||
      merge_lines.front().find(
          "steps=" + std::to_string(merge.step_count)) ==
          std::string::npos ||
      merge_lines.front().find(
          "events=" + std::to_string(merge.events.size())) ==
          std::string::npos ||
      merge_lines.front().find(
          "a3_online_authorized=false") ==
          std::string::npos)
    return refuse(prefix + "MERGE_TEXT_HEADER_DRIFT:header=\"" +
                  merge_lines.front() + "\"");
  auto trim_right = [](std::string s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
  };

  std::int64_t expand = 0;
  std::int64_t collapse = 0;
  std::int64_t prune = 0;
  std::int64_t deduped = 0;
  std::int64_t detail_only = 0;
  std::int64_t prev_step = -1;
  for (std::size_t i = 0; i < merge.events.size(); ++i) {
    const AiclDetailDiffMergedEvent& e = merge.events[i];
    const std::string at = ":seq=" +
                           std::to_string(e.sequence) +
                           ":step=" + e.step_label +
                           ":id=" + e.id;
    if (e.sequence != static_cast<std::int64_t>(i) + 1)
      return refuse(prefix + "EVENT_SEQUENCE_GAP" + at +
                    ":expected=" +
                    std::to_string(i + 1));
    if (e.step_index < 0 || e.step_index >= merge.step_count ||
        e.step_index < prev_step)
      return refuse(prefix + "EVENT_STEP_ORDER" + at +
                    ":step_index=" +
                    std::to_string(e.step_index) +
                    ":previous_step_index=" +
                    std::to_string(prev_step));
    prev_step = e.step_index;
    const AiclNavDetailMergedPruneStep& step =
        merge.prune.steps[static_cast<std::size_t>(
            e.step_index)];
    if (step.label != e.step_label || step.key != e.key)
      return refuse(prefix + "EVENT_STEP_DRIFT" + at +
                    ":prune_step=" + step.label + "/" +
                    step.key);
    if (aicl_event_merge_marker(e.kind).empty() ||
        e.event.rfind(e.kind + ":" + e.id, 0) != 0 ||
        advance22_detail::has_control_char(e.event))
      return refuse(prefix + "EVENT_KIND_SHAPE" + at +
                    ":kind=" + e.kind + ":event=" + e.event);
    if (e.sources == "both") {
      if (e.diff_position < 0)
        return refuse(prefix + "EVENT_SOURCE_SHAPE" + at +
                      ":sources=both:diff_position=" +
                      std::to_string(e.diff_position));
      ++deduped;
    } else if (e.sources == "detail_transition") {
      if (e.diff_position != -1)
        return refuse(prefix + "EVENT_SOURCE_SHAPE" + at +
                      ":sources=detail_transition:diff_"
                      "position=" +
                      std::to_string(e.diff_position));
      ++detail_only;
    } else {
      return refuse(prefix + "EVENT_SOURCE_UNKNOWN" + at +
                    ":sources=" + e.sources);
    }
    if (e.kind == "ENTER_EXPAND") ++expand;
    if (e.kind == "ENTER_COLLAPSE") ++collapse;
    if (e.kind == "ENTER_TOGGLE_PRUNED") ++prune;
    // Merge-text line pair for this event must name
    // the same seq/step/sources and carry the
    // verbatim event, untruncated.
    const std::string& provenance = merge_lines[1 + 2 * i];
    const std::string& verbatim = merge_lines[2 + 2 * i];
    if (provenance.find("seq=" +
                        std::to_string(e.sequence) + " ") ==
            std::string::npos ||
        provenance.find("step=" + e.step_label + " ") ==
            std::string::npos ||
        provenance.find("sources=" + e.sources) ==
            std::string::npos ||
        trim_right(verbatim) != "    event=" + e.event)
      return refuse(prefix + "EVENT_TEXT_CORRESPONDENCE" + at +
                    ":provenance=\"" + trim_right(provenance) +
                    "\":verbatim=\"" + trim_right(verbatim) +
                    "\":event=" + e.event);
  }
  if (expand != merge.expand_events ||
      collapse != merge.collapse_events ||
      prune != merge.prune_events ||
      deduped != merge.deduped_events ||
      detail_only != merge.detail_only_events)
    return refuse(prefix + "EVENT_COUNT_DRIFT:expand=" +
                  std::to_string(expand) + "/" +
                  std::to_string(merge.expand_events) +
                  ":collapse=" + std::to_string(collapse) +
                  "/" + std::to_string(merge.collapse_events) +
                  ":prune=" + std::to_string(prune) + "/" +
                  std::to_string(merge.prune_events) +
                  ":deduped=" + std::to_string(deduped) +
                  "/" + std::to_string(merge.deduped_events));

  // Per-step render: every step, zero-event steps
  // included. A line that would truncate refuses.
  std::vector<std::string> rendered;
  const std::string header =
      "[EVENT MERGE TEXT SEQUENCE] steps=" +
      std::to_string(merge.step_count) +
      " events=" + std::to_string(merge.events.size()) +
      " deduped=" + std::to_string(merge.deduped_events) +
      " detail_only=" +
      std::to_string(merge.detail_only_events) +
      " a3_online_authorized=false";
  if (header.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:line=\"" +
                  header + "\":width=" +
                  std::to_string(cfg.width));
  rendered.push_back(fit_width(header, width));
  std::size_t cursor = 0;
  for (std::int64_t s = 0; s < merge.step_count; ++s) {
    const AiclNavDetailMergedPruneStep& step =
        merge.prune.steps[static_cast<std::size_t>(s)];
    std::vector<const AiclDetailDiffMergedEvent*> step_events;
    while (cursor < merge.events.size() &&
           merge.events[cursor].step_index == s) {
      step_events.push_back(&merge.events[cursor]);
      ++cursor;
    }
    // The prune layer's own event list for this step
    // must be exactly these events, in order.
    if (step.events.size() != step_events.size())
      return refuse(prefix + "STEP_EVENT_COUNT_DRIFT:step=" +
                    step.label + ":index=" +
                    std::to_string(s) + ":prune_events=" +
                    std::to_string(step.events.size()) +
                    ":merged_events=" +
                    std::to_string(step_events.size()));
    for (std::size_t k = 0; k < step_events.size(); ++k)
      if (step.events[k] != step_events[k]->event ||
          step_events[k]->detail_position !=
              static_cast<std::int64_t>(k))
        return refuse(prefix + "STEP_EVENT_DRIFT:step=" +
                      step.label + ":index=" +
                      std::to_string(s) + ":slot=" +
                      std::to_string(k) + ":prune_event=" +
                      step.events[k] + ":merged_event=" +
                      step_events[k]->event);
    AiclEventMergeTextStep rendered_step;
    rendered_step.step_index = s;
    rendered_step.label = step.label;
    rendered_step.key = step.key;
    rendered_step.event_count =
        static_cast<std::int64_t>(step_events.size());
    if (!step_events.empty()) {
      rendered_step.first_sequence =
          step_events.front()->sequence;
      rendered_step.last_sequence =
          step_events.back()->sequence;
      ++out.steps_with_events;
    }
    std::vector<std::string> step_lines;
    const std::string step_header =
        "[STEP " + std::to_string(s) + "/" +
        std::to_string(merge.step_count) + "] label=" +
        step.label + " key=" + step.key + " events=" +
        std::to_string(step_events.size()) + " seq=" +
        (step_events.empty()
             ? std::string("none")
             : std::to_string(
                   rendered_step.first_sequence) +
                   ".." +
                   std::to_string(
                       rendered_step.last_sequence)) +
        " marker=" +
        (step_events.empty() ? std::string("[-]")
                             : std::string("[*]"));
    if (step_header.size() > width)
      return refuse(prefix + "TEXT_LINE_TOO_WIDE:step=" +
                    step.label + ":line=\"" + step_header +
                    "\":width=" + std::to_string(cfg.width));
    step_lines.push_back(fit_width(step_header, width));
    for (const AiclDetailDiffMergedEvent* e : step_events) {
      // Step label rides the [STEP] header above;
      // provenance carries seq/step_index/kind/
      // marker/sources within the fixed width.
      const std::string provenance =
          "  seq=" + std::to_string(e->sequence) +
          " step_index=" + std::to_string(e->step_index) +
          " kind=" + e->kind +
          " marker=" + aicl_event_merge_marker(e->kind) +
          " sources=" + e->sources;
      const std::string verbatim = "    event=" + e->event;
      if (provenance.size() > width ||
          verbatim.size() > width)
        return refuse(prefix + "TEXT_LINE_TOO_WIDE:seq=" +
                      std::to_string(e->sequence) +
                      ":event=" + e->event + ":width=" +
                      std::to_string(cfg.width));
      step_lines.push_back(fit_width(provenance, width));
      step_lines.push_back(fit_width(verbatim, width));
    }
    std::string step_text;
    for (const std::string& line : step_lines) {
      step_text += line;
      step_text += '\n';
      rendered.push_back(line);
    }
    rendered_step.text = step_text;
    rendered_step.hash = advance20_detail::fnv1a(step_text);
    out.steps.push_back(std::move(rendered_step));
  }
  if (cursor != merge.events.size())
    return refuse(prefix + "EVENT_STEP_UNRENDERED:rendered=" +
                  std::to_string(cursor) + ":events=" +
                  std::to_string(merge.events.size()));

  std::string preimage;
  for (const std::string& line : rendered) {
    preimage += line;
    preimage += '\n';
  }
  const std::uint64_t sequence_hash =
      advance20_detail::fnv1a(preimage);
  const std::string hash_line =
      "sequence_hash=" +
      advance21_detail::hex64(sequence_hash) +
      " sequence_hash_scope=lines_before_this_line"
      " correspondence=one_to_one";
  const std::string footer =
      "a3_online_authorized=false ai_policy_widened=false"
      " real_gpu=NOT_VERIFIED";
  if (hash_line.size() > width || footer.size() > width)
    return refuse(prefix + "TEXT_LINE_TOO_WIDE:width=" +
                  std::to_string(cfg.width));
  rendered.push_back(fit_width(hash_line, width));
  rendered.push_back(fit_width(footer, width));
  for (const std::string& line : rendered)
    if (line.size() != width)
      return refuse(prefix + "RENDERED_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));

  std::string text;
  for (const std::string& line : rendered) {
    text += line;
    text += '\n';
  }
  out.merge = merge;
  out.step_count = merge.step_count;
  out.event_count =
      static_cast<std::int64_t>(merge.events.size());
  out.deduped_events = merge.deduped_events;
  out.detail_only_events = merge.detail_only_events;
  out.expand_events = merge.expand_events;
  out.collapse_events = merge.collapse_events;
  out.prune_events = merge.prune_events;
  out.text = text;
  out.line_count = static_cast<std::int64_t>(rendered.size());
  out.sequence_hash = sequence_hash;
  out.hash = advance20_detail::fnv1a(out.text);
  for (const AiclDetailDiffMergedEvent& e : merge.events)
    out.lines.push_back(
        "AICL_EVENT_MERGE_TEXT_EVENT seq=" +
        std::to_string(e.sequence) +
        " step_index=" + std::to_string(e.step_index) +
        " step=" + e.step_label + " key=" + e.key +
        " kind=" + e.kind +
        " marker=" + aicl_event_merge_marker(e.kind) +
        " id=" + e.id + " sources=" + e.sources +
        " event=" + e.event);
  out.lines.push_back(
      "AICL_EVENT_MERGE_TEXT_SEQUENCE steps=" +
      std::to_string(out.step_count) +
      " steps_with_events=" +
      std::to_string(out.steps_with_events) +
      " events=" + std::to_string(out.event_count) +
      " deduped_events=" + std::to_string(out.deduped_events) +
      " detail_only_events=" +
      std::to_string(out.detail_only_events) +
      " expand_events=" + std::to_string(out.expand_events) +
      " collapse_events=" +
      std::to_string(out.collapse_events) +
      " prune_events=" + std::to_string(out.prune_events) +
      " width=" + std::to_string(cfg.width) +
      " lines=" + std::to_string(out.line_count) +
      " sequence_hash=" +
      advance21_detail::hex64(sequence_hash) +
      " sequence_hash_scope=lines_before_sequence_hash_line"
      " correspondence=event_text_one_to_one"
      " ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  return out;
}

// Inputs overload: advance33 event merge first
// (same width), then the per-step text sequence.
inline AiclEventMergeTextSequence
build_aicl_event_merge_text_sequence(
    const std::vector<AiclNavDetailMergedPruneStepInput>&
        inputs,
    const AiclEventMergeTextSequenceConfig& cfg = {}) {
  const std::string prefix = "AICL_EVENT_MERGE_TEXT_SEQUENCE_";
  if (cfg.ai_policy_widened) {
    AiclEventMergeTextSequence out;
    out.error = prefix +
                "AI_POLICY_WIDENED:text sequence never "
                "widens AiPolicy (A3 unauthorized)";
    return out;
  }
  AiclNavDetailMergedSequenceConfig merge_cfg;
  merge_cfg.width = cfg.width;
  merge_cfg.ai_policy_widened = cfg.ai_policy_widened;
  const AiclDetailDiffEventMerge merge =
      build_aicl_detail_diff_event_merge(inputs, merge_cfg);
  if (!merge.ok()) {
    AiclEventMergeTextSequence out;
    out.error = prefix + "MERGE_REFUSED:" + merge.error;
    return out;
  }
  if (static_cast<std::int64_t>(inputs.size()) !=
      merge.step_count) {
    AiclEventMergeTextSequence out;
    out.error = prefix + "MERGE_SHAPE:inputs=" +
                std::to_string(inputs.size()) +
                ":steps=" + std::to_string(merge.step_count);
    return out;
  }
  return render_aicl_event_merge_text_sequence(merge, cfg);
}

// ============================ M11+ ==========================
// Advance33 merged text + advance32 chain console
// verify rows consolidated into one report text.
struct ImportBatchMergedChainConsoleReportConfig {
  int width = 100;
  // Asserted 0; a nonzero claim refuses by name.
  int formal_assets_present = 0;
  // Caller must assert the batch is a toy fixture,
  // never a formal asset; written into the text.
  bool toy_fixture_not_formal = true;
};

struct ImportBatchMergedChainConsoleReport {
  std::string error;  // "" when the report rendered
  ImportBatchChainDeterministicMerged merged;  // advance33
  ImportBatchHashChainConsole console;         // advance32
  // Header + [1/3] advance33 merged text verbatim +
  // [2/3] advance32 console verify rows + [3/3]
  // verdict + report_hash line + formal footer
  // (last line), every line exactly cfg.width.
  // Empty on refusal.
  std::string text;
  std::int64_t line_count = 0;
  std::int64_t merged_line_count = 0;
  std::int64_t console_line_count = 0;  // 8
  std::uint64_t chain_hash = 0;
  std::uint64_t deterministic_hash = 0;
  std::uint64_t merged_hash = 0;
  // FNV-1a over every text line before the
  // report_hash line (scope written in the text).
  std::uint64_t report_hash = 0;
  bool deterministic_verdict = false;
  bool per_run_hashes_equal = false;
  bool toy_fixture_not_formal = true;
  int formal_assets_present = 0;  // asserted 0
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over the full text
  bool ok() const { return error.empty(); }
};

// Consolidate one advance33 merged text and one
// advance32 console render into a single report.
// Both artifacts are re-checked here (width,
// section shape/order, artifact hashes, merged_hash
// preimage, row-for-row agreement between the
// console rows and the rows inside the merged
// text, formal count, toy-fixture assertion); any
// forgery refuses by name with no text.
inline ImportBatchMergedChainConsoleReport
render_import_batch_merged_chain_console_report(
    const ImportBatchChainDeterministicMerged& merged,
    const ImportBatchHashChainConsole& console,
    const ImportBatchMergedChainConsoleReportConfig& cfg =
        {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchMergedChainConsoleReport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.merged = ImportBatchChainDeterministicMerged{};
    out.console = ImportBatchHashChainConsole{};
    out.text.clear();
    out.line_count = 0;
    out.merged_line_count = 0;
    out.console_line_count = 0;
    out.chain_hash = 0;
    out.deterministic_hash = 0;
    out.merged_hash = 0;
    out.report_hash = 0;
    out.deterministic_verdict = false;
    out.per_run_hashes_equal = false;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_MERGED_CHAIN_CONSOLE_REPORT_";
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
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" +
                  console.error);
  if (merged.formal_assets_present != 0 ||
      console.formal_assets_present != 0 ||
      merged.console.formal_assets_present != 0 ||
      merged.deterministic.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:merged=" +
                  std::to_string(
                      merged.formal_assets_present) +
                  ":console=" +
                  std::to_string(
                      console.formal_assets_present) +
                  ":expected=0");
  if (merged.chain_hash == 0 ||
      merged.deterministic_hash == 0 ||
      merged.merged_hash == 0 || merged.text.empty() ||
      merged.line_count <= 0)
    return refuse(prefix + "MERGED_SHAPE:lines=" +
                  std::to_string(merged.line_count) +
                  ":chain_hash=" +
                  advance21_detail::hex64(merged.chain_hash));
  if (console.segment_count != 5 ||
      console.rows.size() != 5 || console.chain_hash == 0 ||
      !console.verification.verified)
    return refuse(prefix + "CONSOLE_SHAPE:segments=" +
                  std::to_string(console.segment_count) +
                  ":rows=" +
                  std::to_string(console.rows.size()));
  if (console.chain_hash != merged.chain_hash ||
      console.chain_hash != merged.console.chain_hash)
    return refuse(prefix + "CHAIN_HASH_DISAGREE:console=" +
                  advance21_detail::hex64(console.chain_hash) +
                  ":merged=" +
                  advance21_detail::hex64(merged.chain_hash) +
                  ":merged_console=" +
                  advance21_detail::hex64(
                      merged.console.chain_hash));

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  const std::vector<std::string> merged_lines =
      advance26_detail::split_fixed_lines(merged.text);
  const std::vector<std::string> console_lines =
      advance26_detail::split_fixed_lines(console.text);
  if (static_cast<std::int64_t>(merged_lines.size()) !=
          merged.line_count ||
      console_lines.size() != 8)
    return refuse(prefix + "SECTION_LINE_COUNT:merged=" +
                  std::to_string(merged_lines.size()) +
                  ":declared_merged=" +
                  std::to_string(merged.line_count) +
                  ":console=" +
                  std::to_string(console_lines.size()) +
                  ":expected_console=8");
  for (const std::string& line : merged_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "MERGED_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":merged text width must equal "
                    "cfg.width");
  for (const std::string& line : console_lines)
    if (line.size() != width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "CONSOLE_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":console text width must equal "
                    "cfg.width");
  // Advance33 merged section order: header, [1/3]
  // console, [2/3] deterministic, [3/3] verdict,
  // merged_hash line, formal footer last.
  std::int64_t merged_console_at = -1;
  std::int64_t merged_det_at = -1;
  std::int64_t merged_verdict_at = -1;
  std::int64_t merged_hash_at = -1;
  for (std::size_t i = 0; i < merged_lines.size(); ++i) {
    if (merged_lines[i].rfind(
            "[1/3 HASH CHAIN CONSOLE VERIFY]", 0) == 0)
      merged_console_at = static_cast<std::int64_t>(i);
    if (merged_lines[i].rfind("[2/3 DETERMINISTIC REPORT]",
                              0) == 0)
      merged_det_at = static_cast<std::int64_t>(i);
    if (merged_lines[i].rfind("[3/3 MERGED VERDICT]", 0) == 0)
      merged_verdict_at = static_cast<std::int64_t>(i);
    if (merged_lines[i].rfind("merged_hash=", 0) == 0)
      merged_hash_at = static_cast<std::int64_t>(i);
  }
  if (merged_lines.front().rfind(
          "[CHAIN+DETERMINISTIC MERGED]", 0) != 0 ||
      merged_lines.front().find(
          "formal_assets_present=0") == std::string::npos ||
      merged_console_at != 1 ||
      merged_det_at <= merged_console_at ||
      merged_verdict_at <= merged_det_at ||
      merged_hash_at != merged_verdict_at + 1 ||
      merged_hash_at + 2 !=
          static_cast<std::int64_t>(merged_lines.size()) ||
      merged_lines.back().rfind("formal_assets_present=0 ",
                                0) != 0 ||
      merged_lines.back().find("real_gpu=NOT_VERIFIED") ==
          std::string::npos)
    return refuse(prefix + "MERGED_SECTION_SHAPE:console_at=" +
                  std::to_string(merged_console_at) +
                  ":deterministic_at=" +
                  std::to_string(merged_det_at) +
                  ":verdict_at=" +
                  std::to_string(merged_verdict_at) +
                  ":merged_hash_at=" +
                  std::to_string(merged_hash_at) +
                  ":lines=" +
                  std::to_string(merged_lines.size()));
  if (merged_lines[static_cast<std::size_t>(merged_hash_at)]
              .find("merged_hash=" +
                    advance21_detail::hex64(
                        merged.merged_hash)) != 0 ||
      merged_lines[static_cast<std::size_t>(merged_verdict_at)]
              .find(advance21_detail::hex64(
                  merged.chain_hash)) ==
          std::string::npos ||
      merged_lines[static_cast<std::size_t>(merged_verdict_at)]
              .find(advance21_detail::hex64(
                  merged.deterministic_hash)) ==
          std::string::npos)
    return refuse(prefix + "MERGED_VERDICT_DRIFT:verdict=\"" +
                  merged_lines[static_cast<std::size_t>(
                      merged_verdict_at)] +
                  "\":merged_hash_line=\"" +
                  merged_lines[static_cast<std::size_t>(
                      merged_hash_at)] +
                  "\"");
  {
    std::string preimage;
    for (std::int64_t i = 0; i < merged_hash_at; ++i) {
      preimage += merged_lines[static_cast<std::size_t>(i)];
      preimage += '\n';
    }
    if (advance20_detail::fnv1a(preimage) !=
        merged.merged_hash)
      return refuse(prefix + "MERGED_HASH_DRIFT:struct_hash=" +
                    advance21_detail::hex64(
                        merged.merged_hash) +
                    ":fnv1a_preimage=" +
                    advance21_detail::hex64(
                        advance20_detail::fnv1a(preimage)));
  }
  if (merged.hash != advance20_detail::fnv1a(merged.text))
    return refuse(prefix + "MERGED_TEXT_HASH_DRIFT:struct_"
                           "hash=" +
                  advance21_detail::hex64(merged.hash) +
                  ":fnv1a_text=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(merged.text)));
  if (merged.deterministic.deterministic_hash !=
          merged.deterministic_hash ||
      merged.deterministic.deterministic !=
          merged.deterministic_verdict ||
      merged.deterministic.per_run_hashes_equal !=
          merged.per_run_hashes_equal)
    return refuse(prefix + "DETERMINISTIC_DISAGREE:"
                           "deterministic_hash=" +
                  advance21_detail::hex64(
                      merged.deterministic
                          .deterministic_hash) +
                  ":merged_deterministic_hash=" +
                  advance21_detail::hex64(
                      merged.deterministic_hash));
  // Advance32 console section shape + row-for-row
  // agreement with the rows inside the merged text
  // (merged lines 4..8) and the console text
  // (console lines 2..6).
  static const char* kSegmentNames[5] = {
      "genesis_canonical", "deterministic_report",
      "stream_counts", "terminal_table", "verdict_footer"};
  if (console_lines.front().rfind(
          "[HASH CHAIN CONSOLE VERIFY]", 0) != 0 ||
      console_lines.back().find("chain_verified=true") ==
          std::string::npos ||
      console_lines.back().find(
          advance21_detail::hex64(console.chain_hash)) ==
          std::string::npos ||
      console_lines.back().find(
          "formal_assets_present=0") == std::string::npos ||
      merged_lines[2].rfind("[HASH CHAIN CONSOLE VERIFY]",
                            0) != 0 ||
      merged_lines[9].find("chain_verified=true") ==
          std::string::npos)
    return refuse(prefix + "CONSOLE_SECTION_SHAPE:header=\"" +
                  console_lines.front() + "\":footer=\"" +
                  console_lines.back() + "\"");
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string& row = console.rows[i];
    if (row != console_lines[i + 2] ||
        row != merged_lines[i + 4] ||
        row != merged.console.rows[i] ||
        row.find(kSegmentNames[i]) == std::string::npos ||
        row.find(" OK ") == std::string::npos)
      return refuse(prefix + "CONSOLE_ROW_DISAGREE:segment=" +
                    std::to_string(i) +
                    ":name=" + kSegmentNames[i] +
                    ":row=\"" + row + "\"" +
                    ":merged_row=\"" + merged_lines[i + 4] +
                    "\"");
  }
  if (console.text != merged.console.text ||
      console.hash != advance20_detail::fnv1a(console.text) ||
      merged.console.hash != console.hash)
    return refuse(prefix + "CONSOLE_HASH_DRIFT:struct_hash=" +
                  advance21_detail::hex64(console.hash) +
                  ":fnv1a_text=" +
                  advance21_detail::hex64(
                      advance20_detail::fnv1a(console.text)) +
                  ":merged_console_hash=" +
                  advance21_detail::hex64(
                      merged.console.hash));

  std::vector<std::string> report;
  report.push_back(fit_width(
      "[MERGED+CONSOLE REPORT] workers=1,4 sections=3 "
      "toy_fixture_not_formal=true "
      "formal_assets_present=0",
      width));
  report.push_back(fit_width(
      "[1/3 ADVANCE33 MERGED TEXT] lines=" +
          std::to_string(merged.line_count) +
          " merged_hash=" +
          advance21_detail::hex64(merged.merged_hash),
      width));
  for (const std::string& line : merged_lines)
    report.push_back(line);
  report.push_back(fit_width(
      "[2/3 ADVANCE32 CHAIN CONSOLE VERIFY ROWS] "
      "segments=5 link_ok=5 chain_hash=" +
          advance21_detail::hex64(console.chain_hash),
      width));
  for (const std::string& line : console_lines)
    report.push_back(line);
  report.push_back(fit_width(
      "[3/3 CONSOLIDATED VERDICT] chain_hash=" +
          advance21_detail::hex64(merged.chain_hash) +
          " deterministic_hash=" +
          advance21_detail::hex64(merged.deterministic_hash),
      width));
  std::string preimage;
  for (const std::string& line : report) {
    preimage += line;
    preimage += '\n';
  }
  const std::uint64_t report_hash =
      advance20_detail::fnv1a(preimage);
  // Own report lines are all <= 98 chars, inside
  // the 100..200 width range (merged_hash rides
  // the [1/3] section header above).
  report.push_back(fit_width(
      "report_hash=" + advance21_detail::hex64(report_hash) +
          " report_hash_scope=lines_before_this_line"
          " deterministic=" +
          bool_name(merged.deterministic_verdict),
      width));
  report.push_back(fit_width(
      "formal_assets_present=0 toy_fixture_not_formal=true"
      " real_gpu=NOT_VERIFIED",
      width));
  for (const std::string& line : report)
    if (line.size() != width)
      return refuse(prefix + "REPORT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width) +
                    ":line=\"" + line + "\"");

  std::string text;
  for (const std::string& line : report) {
    text += line;
    text += '\n';
  }
  out.merged = merged;
  out.console = console;
  out.text = text;
  out.line_count = static_cast<std::int64_t>(report.size());
  out.merged_line_count = merged.line_count;
  out.console_line_count =
      static_cast<std::int64_t>(console_lines.size());
  out.chain_hash = merged.chain_hash;
  out.deterministic_hash = merged.deterministic_hash;
  out.merged_hash = merged.merged_hash;
  out.report_hash = report_hash;
  out.deterministic_verdict = merged.deterministic_verdict;
  out.per_run_hashes_equal = merged.per_run_hashes_equal;
  out.toy_fixture_not_formal = true;
  out.formal_assets_present = 0;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_MERGED_CHAIN_CONSOLE_REPORT workers=1,4"
      " sections=3 width=" +
      std::to_string(cfg.width) +
      " lines=" + std::to_string(out.line_count) +
      " merged_lines=" + std::to_string(out.merged_line_count) +
      " console_lines=" +
      std::to_string(out.console_line_count) +
      " segment_rows=5 link_ok=5 chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " deterministic_hash=" +
      advance21_detail::hex64(out.deterministic_hash) +
      " merged_hash=" + advance21_detail::hex64(out.merged_hash) +
      " report_hash=" + advance21_detail::hex64(report_hash) +
      " report_hash_scope=lines_before_report_hash_line"
      " text_hash=" + advance21_detail::hex64(out.hash) +
      " deterministic=" +
      bool_name(out.deterministic_verdict) +
      " per_run_hashes_equal=" +
      bool_name(out.per_run_hashes_equal) +
      " rows_agree_merged_console=true"
      " toy_fixture_not_formal=true"
      " formal_assets_present=0 real_gpu=NOT_VERIFIED");
  return out;
}

// Reports overload: build the advance33 merged text
// and the advance32 console rows from the same
// workers={1,4} reports, cross-check chain /
// canonical / deterministic agreement, then
// consolidate. Any other worker set refuses by
// name with no text.
inline ImportBatchMergedChainConsoleReport
render_import_batch_merged_chain_console_report(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchMergedChainConsoleReportConfig& cfg =
        {}) {
  auto refuse = [](const std::string& error) {
    ImportBatchMergedChainConsoleReport out;
    out.error = error;
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_MERGED_CHAIN_CONSOLE_REPORT_";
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
  ImportBatchChainDeterministicMergedConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.formal_assets_present = cfg.formal_assets_present;
  const ImportBatchChainDeterministicMerged merged =
      render_import_batch_chain_deterministic_merged(
          reports, worker_counts, merged_cfg);
  if (!merged.ok())
    return refuse(prefix + "MERGED_REFUSED:" + merged.error);
  ImportBatchVerdictProgressDeterminismReportConfig
      report_cfg;
  report_cfg.width = cfg.width;
  const ImportBatchProgressStreamHashChain chain =
      render_import_batch_progress_stream_hash_chain(
          reports, worker_counts, report_cfg);
  if (!chain.ok())
    return refuse(prefix + "CHAIN_REFUSED:" + chain.error);
  if (chain.formal_assets_present != 0)
    return refuse(prefix + "FORMAL_ASSETS_PRESENT:chain=" +
                  std::to_string(
                      chain.formal_assets_present) +
                  ":expected=0");
  ImportBatchHashChainConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  const ImportBatchHashChainConsole console =
      render_import_batch_hash_chain_console(chain,
                                            console_cfg);
  if (!console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" +
                  console.error);
  if (chain.chain_hash != merged.chain_hash ||
      console.chain_hash != merged.chain_hash ||
      chain.canonical_hash !=
          merged.deterministic.report.canonical_hash ||
      chain.deterministic != merged.deterministic_verdict ||
      console.text != merged.console.text ||
      console.rows != merged.console.rows)
    return refuse(prefix + "CHAIN_MERGED_DISAGREE:"
                           "chain_hash=" +
                  advance21_detail::hex64(chain.chain_hash) +
                  ":merged_chain_hash=" +
                  advance21_detail::hex64(merged.chain_hash) +
                  ":chain_canonical_hash=" +
                  advance21_detail::hex64(
                      chain.canonical_hash) +
                  ":report_canonical_hash=" +
                  advance21_detail::hex64(
                      merged.deterministic.report
                          .canonical_hash));
  return render_import_batch_merged_chain_console_report(
      merged, console, cfg);
}

}  // namespace wf::milestone
