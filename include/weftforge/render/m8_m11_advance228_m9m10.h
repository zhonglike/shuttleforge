// Shuttleforge M8-M11 advance, two-hundred-twenty-eighth
// cut, C group (M9+M10 only; AICL/M11 live in
// their own advance228 header) (2026-12-31, based
// on advance227). Wiring pieces only; M8
// v226/preset v224 is the tools/native guardrail
// part:
//
//  M9+: forty-first-round closure summary over
//      rotation_index 160..163. This cut runs NO
//      real encode: real_encode=false is forced
//      (a real_encode=true claim or a real-encoder
//      name refuses by name); the four held
//      observations from advance224..227 are
//      pinned and re-judged only:
//        160 synthetic_static window 1878856
//            PSNR 36.83 guarantees=true
//            dual-checked (bound+dry_summary);
//        161 camera_motion window 1420824
//            PSNR 52.83 guarantees=true
//            bound-checked (dry camera_motion
//            guarantees=false disclosed, never
//            upgraded, never claimed dual);
//        162 beach_v17 window 1372184
//            PSNR 52.86 guarantees=true
//            dual-checked (bound+dry_summary);
//        163 camera_fresh_rerender window
//            1863240 PSNR 32.36 guarantees=true
//            bound-checked (dry fresh
//            guarantees=false disclosed, never
//            upgraded, never claimed dual).
//      held is recomputed per entry (window <=
//      cap 3000000 && PSNR >= floor 30.0): held
//      4/4, guarantees true 4 (dual 2, bound 2,
//      dry true 2, dry false 2; dry false
//      disclosed, never upgraded), max window
//      1878856 <= cap 3000000, min PSNR 32.36.
//      Frame sources stay synthetic, disclosed
//      per entry (synthetic + not_capture
//      required; a capture claim refuses by
//      name, synthetic never poses as capture).
//      Legacy red 3031632 stays retained
//      held=false on every result, refusals
//      included. Hardware encode / real GPU
//      NOT_VERIFIED.
//
//  M10+: advance227 three-hundred-ninety-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (three-hundred-
//      ninety-six stages) --
//      cross_check_advance228_m10_digest_export()
//      takes the held advance227 result plus
//      handed manifest bytes and crosses them:
//      base stages pinned to the advance227 list,
//      base manifest byte-equal to the
//      three-hundred-ninety-four-stage manifest
//      rebuilt from the held advance226 base,
//      mismatched=3 / unaffected=documents-3
//      (unaffected=2 on the five-document
//      fixture), then the handed bytes byte-equal
//      to the three-hundred-ninety-six-stage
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

#include "weftforge/render/m8_m11_advance227_m9m10.h"

namespace wf::milestone {



// ============================ M9+ ===========================
// Forty-first-round closure summary, rotation
// 160..163 pinned, no real encode this cut
// (real_encode=false forced).
inline constexpr std::int64_t kVbvRotate41SummaryRound = 41;
inline constexpr std::int64_t kVbvRotate41SummaryFirstIndex =
    160;
inline constexpr std::int64_t kVbvRotate41SummaryLastIndex =
    163;
inline constexpr double kVbvRotate41SummaryPsnrFloorDb = 30.0;

struct VbvRotate41RoundSummaryEntryInput {
  std::int64_t rotation_index = 0;
  std::string category;
  std::int64_t measured_window_bps = 0;
  double measured_psnr_db = 0.0;
  bool guarantees_window_cap = false;
  // "dual_checked" (bound+dry_summary) or
  // "bound_checked" (bound only, dry false
  // disclosed). Pinned per entry, never upgraded.
  std::string guarantees_checked;
  bool dry_category_guarantees = false;
  // Must disclose synthetic + not_capture.
  std::string frame_source;
};

struct VbvRotate41RoundSummaryInput {
  // Forced false this cut: closure summary only,
  // no real encode. True refuses by name.
  bool real_encode = false;
  std::string encoder = "observation_replay";
  std::vector<VbvRotate41RoundSummaryEntryInput> entries;
};

struct VbvRotate41RoundSummary {
  std::string error;  // "" when judged
  std::int64_t rotation_round = kVbvRotate41SummaryRound;
  bool real_encode = false;  // forced false, written out
  std::int64_t entry_count = 0;        // 4 on success
  std::int64_t held_count = 0;         // 4 on success
  std::int64_t guarantees_true_count = 0;  // 4 on success
  std::int64_t guarantees_false_count = 0;  // 0 on success
  std::int64_t dual_checked_count = 0;   // 2 on success
  std::int64_t bound_checked_count = 0;  // 2 on success
  std::int64_t dry_guarantees_true_count = 0;   // 2
  std::int64_t dry_guarantees_false_count = 0;  // 2
  std::int64_t max_window_bps = 0;     // 1878856
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  double min_psnr_db = 0.0;            // 32.36
  bool all_held = false;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// The four pinned held observations of the
// forty-first round (advance224..227 real
// ffmpeg strict-VBV encodes, replayed here as
// data only; this cut encodes nothing).
inline std::vector<VbvRotate41RoundSummaryEntryInput>
vbv_rotate41_round_summary_pinned_entries() {
  std::vector<VbvRotate41RoundSummaryEntryInput> entries;
  VbvRotate41RoundSummaryEntryInput e;
  e.rotation_index = 160;
  e.category = "synthetic_static";
  e.measured_window_bps = 1'878'856;
  e.measured_psnr_db = 36.83;
  e.guarantees_window_cap = true;
  e.guarantees_checked = "dual_checked";
  e.dry_category_guarantees = true;
  e.frame_source =
      "synthetic_static_synthetic_derived_from_single_"
      "still_cpu_dither_640x360_not_capture_not_fresh";
  entries.push_back(e);
  e.rotation_index = 161;
  e.category = "camera_motion";
  e.measured_window_bps = 1'420'824;
  e.measured_psnr_db = 52.83;
  e.guarantees_window_cap = true;
  e.guarantees_checked = "bound_checked";
  e.dry_category_guarantees = false;
  e.frame_source =
      "camera_motion_synthetic_derived_pan_crop_from_"
      "single_still_v223_canvas_640x360_not_capture_"
      "not_fresh";
  entries.push_back(e);
  e.rotation_index = 162;
  e.category = "beach_v17";
  e.measured_window_bps = 1'372'184;
  e.measured_psnr_db = 52.86;
  e.guarantees_window_cap = true;
  e.guarantees_checked = "dual_checked";
  e.dry_category_guarantees = true;
  e.frame_source =
      "beach_v17_synthetic_derived_pan_crop_from_"
      "single_still_v224_canvas_640x360_not_capture_"
      "not_fresh";
  entries.push_back(e);
  e.rotation_index = 163;
  e.category = "camera_fresh_rerender";
  e.measured_window_bps = 1'863'240;
  e.measured_psnr_db = 32.36;
  e.guarantees_window_cap = true;
  e.guarantees_checked = "bound_checked";
  e.dry_category_guarantees = false;
  e.frame_source =
      "camera_fresh_rerender_fresh_per_frame_rerender_"
      "synthetic_cpu_scene_640x360_not_derived_not_"
      "capture_not_advance26_tri_frames";
  entries.push_back(e);
  return entries;
}

inline VbvRotate41RoundSummary
run_vbv_rotate41_round_summary(
    const VbvRotate41RoundSummaryInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate41RoundSummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.real_encode = false;
    out.entry_count = 0;
    out.held_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.dual_checked_count = 0;
    out.bound_checked_count = 0;
    out.dry_guarantees_true_count = 0;
    out.dry_guarantees_false_count = 0;
    out.max_window_bps = 0;
    out.min_psnr_db = 0.0;
    out.all_held = false;
    out.lines.clear();
    out.hash = 0;
    // Legacy red stays retained even on refusal.
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE41_ROUND_SUMMARY_";
  if (in.real_encode)
    return refuse(prefix + "REAL_ENCODE_NOT_THIS_CUT:"
                           "real_encode=true claimed"
                           ":forty-first-round closure "
                           "summary encodes nothing"
                           ":real_encode=false_forced=true");
  if (in.encoder.find("ffmpeg") != std::string::npos ||
      in.encoder.find("libx264") != std::string::npos)
    return refuse(prefix + "REAL_ENCODER_WITHOUT_REAL_"
                           "ENCODE:real_encode=false"
                           ":encoder=" +
                  in.encoder +
                  ":expected=observation_replay");
  const std::vector<VbvRotate41RoundSummaryEntryInput>
      pinned = vbv_rotate41_round_summary_pinned_entries();
  if (in.entries.size() != pinned.size())
    return refuse(prefix + "ENTRY_COUNT:entries=" +
                  std::to_string(in.entries.size()) +
                  ":expected=4:rotation_160_to_163");
  for (std::size_t i = 0; i < pinned.size(); ++i) {
    const VbvRotate41RoundSummaryEntryInput& e =
        in.entries[i];
    const VbvRotate41RoundSummaryEntryInput& p = pinned[i];
    if (vbv_rotate_category(p.rotation_index) != p.category)
      return refuse(prefix + "ROTATION_DRIFT:index=" +
                    std::to_string(p.rotation_index) +
                    ":selected=" +
                    vbv_rotate_category(p.rotation_index) +
                    ":expected=" + p.category);
    const std::string& src = e.frame_source;
    const bool capture_claim =
        (src.find("capture") != std::string::npos &&
         src.find("not_capture") == std::string::npos) ||
        src.find("real_capture") != std::string::npos ||
        src.find("original_frames") != std::string::npos;
    if (capture_claim)
      return refuse(prefix + "FRAME_SOURCE_CAPTURE_CLAIM:"
                             "rotation_index=" +
                    std::to_string(e.rotation_index) +
                    ":frame_source=" + src +
                    ":synthetic frames never pose as "
                    "a capture");
    if (src.find("synthetic") == std::string::npos ||
        src.find("not_capture") == std::string::npos)
      return refuse(prefix + "FRAME_SOURCE_UNDISCLOSED:"
                             "rotation_index=" +
                    std::to_string(e.rotation_index) +
                    ":frame_source=" + src +
                    ":must carry synthetic+not_capture");
    if (!std::isfinite(e.measured_psnr_db) ||
        e.rotation_index != p.rotation_index ||
        e.category != p.category ||
        e.measured_window_bps != p.measured_window_bps ||
        std::fabs(e.measured_psnr_db -
                  p.measured_psnr_db) > 0.005 ||
        e.guarantees_window_cap !=
            p.guarantees_window_cap ||
        e.guarantees_checked != p.guarantees_checked ||
        e.dry_category_guarantees !=
            p.dry_category_guarantees)
      return refuse(
          prefix + "ENTRY_MISMATCH:slot=" +
          std::to_string(i) + ":rotation_index=" +
          std::to_string(e.rotation_index) +
          ":category=" + e.category +
          ":window_bps=" +
          std::to_string(e.measured_window_bps) +
          ":psnr_db=" + fmt_fixed(e.measured_psnr_db, 2) +
          ":guarantees_window_cap=" +
          bool_name(e.guarantees_window_cap) +
          ":guarantees_checked=" + e.guarantees_checked +
          ":dry_category_guarantees=" +
          bool_name(e.dry_category_guarantees) +
          ":expected=" + std::to_string(p.rotation_index) +
          "/" + p.category + "/" +
          std::to_string(p.measured_window_bps) + "/" +
          fmt_fixed(p.measured_psnr_db, 2) + "/true/" +
          p.guarantees_checked + "/" +
          bool_name(p.dry_category_guarantees) +
          ":pinned_held_observation_never_rewritten=true");
  }
  out.entry_count = 4;
  out.max_window_bps = 0;
  out.min_psnr_db = pinned[0].measured_psnr_db;
  for (const VbvRotate41RoundSummaryEntryInput& e :
       in.entries) {
    const bool held =
        e.measured_window_bps <= out.window_cap_bps &&
        e.measured_psnr_db >=
            kVbvRotate41SummaryPsnrFloorDb;
    if (held) ++out.held_count;
    if (e.guarantees_window_cap)
      ++out.guarantees_true_count;
    else
      ++out.guarantees_false_count;
    if (e.guarantees_checked == "dual_checked")
      ++out.dual_checked_count;
    else if (e.guarantees_checked == "bound_checked")
      ++out.bound_checked_count;
    if (e.dry_category_guarantees)
      ++out.dry_guarantees_true_count;
    else
      ++out.dry_guarantees_false_count;
    if (e.measured_window_bps > out.max_window_bps)
      out.max_window_bps = e.measured_window_bps;
    if (e.measured_psnr_db < out.min_psnr_db)
      out.min_psnr_db = e.measured_psnr_db;
    out.lines.push_back(
        "M9_ROTATE41_ROUND_SUMMARY_ENTRY rotation_round=41"
        " rotation_index=" +
        std::to_string(e.rotation_index) +
        " category=" + e.category +
        " frame_source=" + e.frame_source +
        " synthetic=true capture=false"
        " real_encode=false"
        " measured_window_bps=" +
        std::to_string(e.measured_window_bps) +
        " window_cap_bps=3000000 window_within_cap=" +
        bool_name(e.measured_window_bps <=
                  out.window_cap_bps) +
        " measured_psnr_db=" +
        fmt_fixed(e.measured_psnr_db, 2) +
        " psnr_floor_db=30.00 psnr_above_floor=" +
        bool_name(e.measured_psnr_db >=
                  kVbvRotate41SummaryPsnrFloorDb) +
        " guarantees_window_cap=true"
        " guarantees_checked=" + e.guarantees_checked +
        " dry_category_guarantees=" +
        bool_name(e.dry_category_guarantees) +
        (e.dry_category_guarantees
             ? "_disclosed"
             : "_disclosed_never_upgraded") +
        " held=" + bool_name(held));
  }
  out.all_held = out.held_count == out.entry_count;
  out.lines.push_back(
      "M9_ROTATE41_ROUND_SUMMARY rotation_round=41"
      " rotation_first=160 rotation_last=163"
      " entries=4 held=4/4 all_held=true"
      " guarantees_true=4 guarantees_false=0"
      " guarantees_dual_checked=2"
      " guarantees_bound_checked=2"
      " dry_guarantees_true=2"
      " dry_guarantees_false=2"
      " max_window_bps=" +
      std::to_string(out.max_window_bps) +
      " window_cap_bps=3000000 max_within_cap=true"
      " min_psnr_db=" + fmt_fixed(out.min_psnr_db, 2) +
      " psnr_floor_db=30.00"
      " real_encode=false"
      " encoder=observation_replay"
      " closure_summary_only=true"
      " synthetic=true capture=false"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 41u);   // rotation_round
  h = hash_mix(h, 160u);  // first index
  h = hash_mix(h, 163u);  // last index
  h = hash_mix(h, out.all_held ? 1u : 2u);
  h = hash_mix(
      h, static_cast<std::uint64_t>(out.max_window_bps));
  h = hash_double_milli(h, out.min_psnr_db);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}






// ============================ M10+ ==========================
// Advance228: advance227 three-hundred-ninety-four
// stages + summary-audit digest chain read-back /
// cross-check = three-hundred-ninety-six stages.
// Clean short names (advance76 on).

inline constexpr const char* kAdvance228M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance228_v1";

struct Advance228M10Result {
  std::string error;  // "" when chain + digest held
  Advance227M10Result base;  // 394 stages
  std::string manifest_json;       // 396-stage
  std::string prev_manifest_json;  // advance227
  std::vector<std::string> stages;  // 396 on success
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
advance228_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance227_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance228_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance228_cross_check");
    return stages;
  }();
  return kStages;
}

// Three-hundred-ninety-two-stage manifest rebuilt
// from the held advance227 result alone.
// localized_ids and total_bytes are carried
// verbatim from the held three-hundred-ninety-four-
// stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance228_m10_manifest(
    const Advance227M10Result& base) {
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
  json += kAdvance228M10Schema;
  json += "\",\n  \"stage_count\": 396,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance228_m10_stages();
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

inline Advance228M10Result
cross_check_advance228_m10_digest_export(
    Advance227M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance228M10Result out;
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
  if (out.base.stages != advance227_m10_stages() ||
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
                  ":expected=394 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance227 manifest byte-matches the
  // manifest rebuilt from its held advance224
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance227_m10_manifest(out.base.base);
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
      build_advance228_m10_manifest(out.base);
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
  out.stages = advance228_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=396 documents=" +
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

// Export overload: three-hundred-ninety-six-stage
// manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance228M10Result export_advance228_m10_digest(
    Advance227M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance228M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance228.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance228_m10_manifest(base);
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
  out = cross_check_advance228_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}
}  // namespace wf::milestone
