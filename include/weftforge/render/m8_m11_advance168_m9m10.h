// Shuttleforge M8-M11 advance, one-hundred-sixty-eighth
// cut, C group (M9+M10 only; AICL/M11 live in
// their own advance168 header) (2026-12-27, based
// on advance167). Wiring pieces only; M8
// v166/preset v164 is the tools/native guardrail
// part:
//
//  M9+: twenty-ninth-round closure summary over
//      rotation indices 112..115 (advance164
//      synthetic_static, advance165 camera_motion,
//      advance166 beach_v17, advance167
//      camera_fresh_rerender). This cut performs
//      NO real encode -- written out explicitly:
//      real_encode=false is mandatory, a
//      real_encode=true claim refuses by name, and
//      the summary only aggregates the four held
//      observations already recorded in
//      advance164..167 (window/avg/PSNR/profile/
//      guarantees/held pinned per index, any
//      forged entry refuses by name). Closure:
//      all four held=true (held 4/4), guarantees
//      pattern true/false/true/false (true 2 /
//      false 2; default_2m bound 3000000 == cap
//      3000000 at 112/114, tight_2p5m bound
//      3360000 > cap at 113/115, never upgraded),
//      max measured window 2430968 bps (index
//      115) <= cap 3000000, min PSNR 36.82 dB
//      (index 112), max PSNR 53.43 dB (index
//      113). Legacy red 3031632 stays retained
//      held=false on every result, refusals
//      included. Hardware encode / real GPU
//      NOT_VERIFIED. Frame sources disclosed:
//      112 synthetic derived frames from the
//      v162 still (dither seed +283), 113
//      synthetic derived pan-crop from the
//      v163 still, 114 synthetic derived
//      pan-crop from the v164 still (not the
//      original beach_v17 frames), 115
//      synthetic CPU per-frame re-render
//      (phase offset +275); none is a capture.
//
//  M10+: advance167 two-hundred-seventy-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (two-hundred-seventy-
//      six stages) --
//      cross_check_advance168_m10_digest_export()
//      takes the held advance167 result plus
//      handed manifest bytes and crosses them:
//      base stages pinned to the advance167 list,
//      base manifest byte-equal to the
//      two-hundred-seventy-four-stage manifest
//      rebuilt from the held advance166 base,
//      mismatched=3 / unaffected=documents-3
//      (unaffected=2 on the five-document
//      fixture), then the handed bytes byte-equal
//      to the two-hundred-seventy-six-stage
//      manifest rebuilt from the held result
//      alone. The export overload writes the
//      manifest to its own directory (never
//      clobbering), reads it back and crosses; a
//      refusing cross-check removes the file it
//      just wrote. Any forged base/manifest
//      refuses by name with no lines, no stages
//      and no JSON (no half product). Pure
//      file/data; real vsync / GPU
//      / audio NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance167_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Twenty-ninth-round closure summary, rotation
// indices 112..115. No real encode this cut:
// real_encode=false mandatory, pinned held
// observations only (advance164..167 records).
inline constexpr std::int64_t kVbvRotate29ClosureRound = 29;
inline constexpr std::int64_t kVbvRotate29ClosureFirstIndex =
    112;
inline constexpr std::int64_t kVbvRotate29ClosureLastIndex =
    115;
inline constexpr std::int64_t kVbvRotate29ClosureMaxWindowBps =
    2'430'968;  // index 115 camera_fresh_rerender
inline constexpr double kVbvRotate29ClosureMinPsnrDb =
    36.82;  // index 112 synthetic_static

struct VbvRotate29ClosureEntry {
  std::int64_t rotation_index = 0;
  std::string category;
  std::string profile_name;
  std::int64_t vbv_bound_bps = 0;
  bool guarantees_window_cap = false;
  std::int64_t measured_window_bps = 0;
  std::int64_t measured_avg_bps = 0;
  double measured_psnr_db = 0.0;
  bool held = false;
};

struct VbvRotate29ClosureInput {
  std::vector<VbvRotate29ClosureEntry> entries;
  // Must stay false: this cut performs no real
  // encode, it only summarizes held observations.
  // True refuses by name, always.
  bool real_encode = false;
  std::string encoder = "closure_summary_no_encode";
};

struct VbvRotate29Closure {
  std::string error;  // "" when closure held
  std::int64_t rotation_round = kVbvRotate29ClosureRound;
  std::int64_t first_index = kVbvRotate29ClosureFirstIndex;
  std::int64_t last_index = kVbvRotate29ClosureLastIndex;
  std::int64_t entry_count = 0;   // 4 on success
  std::int64_t held_count = 0;    // 4 on success
  std::int64_t guarantees_true_count = 0;   // 2
  std::int64_t guarantees_false_count = 0;  // 2
  bool all_held = false;
  bool real_encode = false;  // no encode this cut
  std::int64_t max_window_bps = 0;  // 2430968
  std::int64_t max_window_index = 0;  // 115
  double min_psnr_db = 0.0;  // 36.82
  std::int64_t min_psnr_index = 0;  // 112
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

// The four pinned held observations of round 29,
// exactly as recorded in advance164..167.
inline std::vector<VbvRotate29ClosureEntry>
vbv_rotate29_closure_pinned_entries() {
  std::vector<VbvRotate29ClosureEntry> entries;
  VbvRotate29ClosureEntry e;
  e.rotation_index = 112;
  e.category = "synthetic_static";
  e.profile_name = "default_2m";
  e.vbv_bound_bps = 3'000'000;
  e.guarantees_window_cap = true;
  e.measured_window_bps = 1'902'808;
  e.measured_avg_bps = 1'572'294;
  e.measured_psnr_db = 36.82;
  e.held = true;
  entries.push_back(e);
  e.rotation_index = 113;
  e.category = "camera_motion";
  e.profile_name = "tight_2p5m";
  e.vbv_bound_bps = 3'360'000;
  e.guarantees_window_cap = false;
  e.measured_window_bps = 1'475'800;
  e.measured_avg_bps = 1'265'096;
  e.measured_psnr_db = 53.43;
  e.held = true;
  entries.push_back(e);
  e.rotation_index = 114;
  e.category = "beach_v17";
  e.profile_name = "default_2m";
  e.vbv_bound_bps = 3'000'000;
  e.guarantees_window_cap = true;
  e.measured_window_bps = 1'459'296;
  e.measured_avg_bps = 1'141'606;
  e.measured_psnr_db = 52.71;
  e.held = true;
  entries.push_back(e);
  e.rotation_index = 115;
  e.category = "camera_fresh_rerender";
  e.profile_name = "tight_2p5m";
  e.vbv_bound_bps = 3'360'000;
  e.guarantees_window_cap = false;
  e.measured_window_bps = 2'430'968;
  e.measured_avg_bps = 1'993'754;
  e.measured_psnr_db = 37.93;
  e.held = true;
  entries.push_back(e);
  return entries;
}

inline VbvRotate29ClosureInput
vbv_rotate29_closure_pinned_input() {
  VbvRotate29ClosureInput in;
  in.entries = vbv_rotate29_closure_pinned_entries();
  in.real_encode = false;
  in.encoder = "closure_summary_no_encode";
  return in;
}

// Closure summary only: aggregates the pinned
// held observations, performs no encode. A
// real_encode claim, a real-encoder name, or any
// entry deviating from the pinned advance164..167
// record refuses by name with no lines.
inline VbvRotate29Closure run_vbv_rotate29_closure(
    const VbvRotate29ClosureInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate29Closure out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.entry_count = 0;
    out.held_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.all_held = false;
    out.real_encode = false;
    out.max_window_bps = 0;
    out.max_window_index = 0;
    out.min_psnr_db = 0.0;
    out.min_psnr_index = 0;
    out.lines.clear();
    out.hash = 0;
    // Legacy red stays retained even on refusal.
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE29_CLOSURE_";
  if (in.real_encode)
    return refuse(prefix + "REAL_ENCODE_CLAIM_REFUSED:"
                           "real_encode=true claimed"
                           ":this cut performs no real "
                           "encode, closure summary of "
                           "held advance164..167 "
                           "observations only"
                           ":real_encode=false");
  if (in.encoder.find("ffmpeg") != std::string::npos ||
      in.encoder.find("libx264") != std::string::npos)
    return refuse(prefix + "REAL_ENCODER_WITHOUT_REAL_"
                           "ENCODE:real_encode=false"
                           ":encoder=" +
                  in.encoder +
                  ":expected=closure_summary_no_encode");
  const std::vector<VbvRotate29ClosureEntry> pinned =
      vbv_rotate29_closure_pinned_entries();
  if (in.entries.size() != pinned.size())
    return refuse(prefix + "ENTRY_COUNT:entries=" +
                  std::to_string(in.entries.size()) +
                  ":expected=4 rotation indices "
                  "112..115");
  for (std::size_t i = 0; i < pinned.size(); ++i) {
    const VbvRotate29ClosureEntry& e = in.entries[i];
    const VbvRotate29ClosureEntry& p = pinned[i];
    if (vbv_rotate_category(p.rotation_index) != p.category)
      return refuse(prefix + "ROTATION_DRIFT:index=" +
                    std::to_string(p.rotation_index) +
                    ":selected=" +
                    vbv_rotate_category(p.rotation_index) +
                    ":expected=" + p.category);
    if (e.rotation_index != p.rotation_index ||
        e.category != p.category ||
        e.profile_name != p.profile_name ||
        e.vbv_bound_bps != p.vbv_bound_bps ||
        e.guarantees_window_cap !=
            p.guarantees_window_cap ||
        e.measured_window_bps != p.measured_window_bps ||
        e.measured_avg_bps != p.measured_avg_bps ||
        !std::isfinite(e.measured_psnr_db) ||
        std::abs(e.measured_psnr_db -
                 p.measured_psnr_db) > 1e-9 ||
        e.held != p.held)
      return refuse(
          prefix + "ENTRY_MISMATCH:index=" +
          std::to_string(e.rotation_index) +
          ":category=" + e.category +
          ":profile=" + e.profile_name +
          ":vbv_bound_bps=" +
          std::to_string(e.vbv_bound_bps) +
          ":guarantees_window_cap=" +
          bool_name(e.guarantees_window_cap) +
          ":measured_window_bps=" +
          std::to_string(e.measured_window_bps) +
          ":measured_avg_bps=" +
          std::to_string(e.measured_avg_bps) +
          ":measured_psnr_db=" +
          fmt_fixed(e.measured_psnr_db, 2) +
          ":held=" + bool_name(e.held) +
          ":expected pinned advance164..167 record "
          "at index " +
          std::to_string(p.rotation_index) + " (" +
          p.category + "/" + p.profile_name +
          "/bound=" + std::to_string(p.vbv_bound_bps) +
          "/guarantees=" +
          bool_name(p.guarantees_window_cap) +
          "/window=" +
          std::to_string(p.measured_window_bps) +
          "/avg=" + std::to_string(p.measured_avg_bps) +
          "/psnr=" + fmt_fixed(p.measured_psnr_db, 2) +
          "/held=true), never upgraded");
  }
  out.entry_count = 4;
  for (const VbvRotate29ClosureEntry& e : in.entries) {
    if (e.held) ++out.held_count;
    if (e.guarantees_window_cap)
      ++out.guarantees_true_count;
    else
      ++out.guarantees_false_count;
    if (e.measured_window_bps > out.max_window_bps) {
      out.max_window_bps = e.measured_window_bps;
      out.max_window_index = e.rotation_index;
    }
    if (out.min_psnr_index == 0 ||
        e.measured_psnr_db < out.min_psnr_db) {
      out.min_psnr_db = e.measured_psnr_db;
      out.min_psnr_index = e.rotation_index;
    }
    out.lines.push_back(
        "M9_ROTATE29_CLOSURE_ENTRY rotation_index=" +
        std::to_string(e.rotation_index) +
        " rotation_round=29 category=" + e.category +
        " profile=" + e.profile_name +
        " vbv_bound_bps=" +
        std::to_string(e.vbv_bound_bps) +
        " window_cap_bps=3000000"
        " guarantees_window_cap=" +
        bool_name(e.guarantees_window_cap) +
        " measured_window_bps=" +
        std::to_string(e.measured_window_bps) +
        " measured_avg_bps=" +
        std::to_string(e.measured_avg_bps) +
        " measured_psnr_db=" +
        fmt_fixed(e.measured_psnr_db, 2) +
        " held=" + bool_name(e.held) +
        " real_encode=false"
        " closure_summary_only=true");
  }
  out.all_held = out.held_count == 4;
  out.real_encode = false;
  out.lines.push_back(
      "M9_ROTATE29_CLOSURE rotation_round=29"
      " indices=112..115 entries=4 held_count=" +
      std::to_string(out.held_count) +
      " all_held=" + bool_name(out.all_held) +
      " guarantees_true_count=" +
      std::to_string(out.guarantees_true_count) +
      " guarantees_false_count=" +
      std::to_string(out.guarantees_false_count) +
      " guarantees_pattern=true/false/true/false"
      " max_window_bps=" +
      std::to_string(out.max_window_bps) +
      " max_window_index=" +
      std::to_string(out.max_window_index) +
      " window_cap_bps=3000000"
      " max_window_within_cap=true"
      " min_psnr_db=" + fmt_fixed(out.min_psnr_db, 2) +
      " min_psnr_index=" +
      std::to_string(out.min_psnr_index) +
      " real_encode=false"
      " encoder=closure_summary_no_encode"
      " no_real_encode_this_cut=true"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " frame_sources=112_synthetic_derived_dither_seed_283"
      "+113_synthetic_derived_pan_crop"
      "+114_synthetic_derived_pan_crop_not_original_beach"
      "+115_synthetic_cpu_per_frame_rerender_phase_275"
      " capture=false"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 29u);  // rotation_round
  h = hash_mix(h, 112u);
  h = hash_mix(h, 115u);
  h = hash_mix(h, out.all_held ? 1u : 2u);
  h = hash_mix(h, 3u);  // real_encode=false, no encode
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}


// ============================ M10+ ==========================
// Advance168: advance167 two-hundred-seventy-four
// stages + summary-audit digest chain read-back /
// cross-check = two-hundred-seventy-six stages. Clean short names (advance76 on).

inline constexpr const char* kAdvance168M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance168_v1";

struct Advance168M10Result {
  std::string error;  // "" when chain + digest held
  Advance167M10Result base;  // 274 stages
  std::string manifest_json;       // 276-stage
  std::string prev_manifest_json;  // advance167
  std::vector<std::string> stages;  // 276 on success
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
advance168_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance167_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance168_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance168_cross_check");
    return stages;
  }();
  return kStages;
}

// Two-hundred-seventy-six-stage manifest rebuilt
// from the held advance167 result alone. localized_ids and
// total_bytes are carried verbatim from the held
// two-hundred-seventy-four-stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance168_m10_manifest(
    const Advance167M10Result& base) {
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
  json += kAdvance168M10Schema;
  json += "\",\n  \"stage_count\": 276,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance168_m10_stages();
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

inline Advance168M10Result
cross_check_advance168_m10_digest_export(
    Advance167M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance168M10Result out;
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
  if (out.base.stages != advance167_m10_stages() ||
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
                  ":expected=274 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance167 manifest byte-matches the
  // manifest rebuilt from its held advance165
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance167_m10_manifest(out.base.base);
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
      build_advance168_m10_manifest(out.base);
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
  out.stages = advance168_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=276 documents=" +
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

// Export overload: two-hundred-seventy-four-stage
// manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance168M10Result export_advance168_m10_digest(
    Advance167M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance168M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance168.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance168_m10_manifest(base);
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
  out = cross_check_advance168_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
