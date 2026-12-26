// Shuttleforge M8-M11 advance, one-hundred-twenty-eighth
// cut, C group (M9+M10 only; AICL/M11 live in
// their own advance128 header) (2026-12-27, based
// on advance127). Wiring pieces only; M8
// v126/preset v124 is the tools/native guardrail
// part:
//
//  M9+: twenty-first-round closure summary over
//      rotation_index 80..83 (advance124 index 80
//      synthetic_static default_2m, advance125
//      index 81 camera_motion tight_2p5m,
//      advance126 index 82 beach_v17 default_2m,
//      advance127 index 83 camera_fresh_rerender
//      tight_2p5m). This cut does NOT encode:
//      real_encode_this_cut must stay false, a
//      true claim refuses by name
//      (M9_ROTATE21_SUMMARY_REAL_ENCODE_CLAIMED_
//      THIS_CUT); the summary only crosses the
//      four already-measured real ffmpeg
//      strict-VBV observations recorded in
//      advance124..127 (window/avg/PSNR pinned
//      per index, drift refuses by name).
//      held is recomputed per record (window <=
//      3000000 cap && PSNR >= 30.00 floor) and
//      must match the claimed held: held 4/4.
//      guarantees_window_cap pattern pinned
//      true/false/true/false (default_2m bound
//      == cap, tight_2p5m bound 3360000 > cap,
//      never upgraded): true 2 / false 2.
//      Aggregates: max window 2205672 bps
//      (index 83), min PSNR 33.85 dB (index 80),
//      max PSNR 53.43 dB (index 81), min window
//      1410832 bps (index 82). Legacy red
//      3031632 stays retained held=false on
//      every result, refusals included.
//      Hardware encode / real GPU NOT_VERIFIED.
//
//  M10+: advance127 one-hundred-ninety-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (one-hundred-ninety-six
//      stages) --
//      cross_check_advance128_m10_digest_export()
//      takes the held advance127 result plus
//      handed manifest bytes and crosses them:
//      base stages pinned to the advance127 list,
//      base manifest byte-equal to the
//      one-hundred-ninety-four-stage manifest
//      rebuilt from the held advance126 base,
//      mismatched=3 / unaffected=documents-3
//      (unaffected=2 on the five-document
//      fixture), then the handed bytes byte-equal
//      to the one-hundred-ninety-six-stage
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

#include "weftforge/render/m8_m11_advance127_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Twenty-first-round closure summary, rotation
// 80..83. No encode this cut (explicit refusal on
// a real-encode claim); crosses the four measured
// advance124..127 observations only.
inline constexpr std::int64_t kVbvRotate21SummaryRound = 21;
inline constexpr std::int64_t kVbvRotate21SummaryFirstIndex = 80;
inline constexpr std::int64_t kVbvRotate21SummaryLastIndex = 83;
inline constexpr std::int64_t kVbvRotate21SummaryRecordCount = 4;
inline constexpr double kVbvRotate21SummaryPsnrFloorDb = 30.0;

struct VbvRotate21SummaryRecord {
  std::int64_t rotation_index = 0;
  std::string category;
  std::string profile;
  bool guarantees_window_cap = false;
  bool held = false;
  std::int64_t measured_window_bps = 0;
  std::int64_t measured_avg_bps = 0;
  double measured_psnr_db = 0.0;
};

struct VbvRotate21SummaryInput {
  std::vector<VbvRotate21SummaryRecord> records;
  // Must stay false: this cut does not encode.
  bool real_encode_this_cut = false;
};

struct VbvRotate21Summary {
  std::string error;  // "" when summary held
  std::int64_t rotation_round = kVbvRotate21SummaryRound;
  std::int64_t record_count = 0;      // 4 on success
  std::int64_t held_count = 0;        // 4 on success
  std::int64_t guarantees_true_count = 0;   // 2
  std::int64_t guarantees_false_count = 0;  // 2
  std::int64_t max_window_bps = 0;          // 2205672
  std::int64_t max_window_index = 0;        // 83
  std::int64_t min_window_bps = 0;          // 1410832
  std::int64_t min_window_index = 0;        // 82
  double min_psnr_db = 0.0;                 // 33.85
  std::int64_t min_psnr_index = 0;          // 80
  double max_psnr_db = 0.0;                 // 53.43
  std::int64_t max_psnr_index = 0;          // 81
  bool real_encode_this_cut = false;  // asserted false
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

// The four measured twenty-first-round records as
// recorded in advance124..127 (real ffmpeg
// strict-VBV encodes in those cuts; replayed here
// as pinned observations, never re-encoded).
inline std::vector<VbvRotate21SummaryRecord>
vbv_rotate21_summary_records() {
  return {
      {80, "synthetic_static", "default_2m", true, true,
       1'961'768, 1'590'364, 33.85},
      {81, "camera_motion", "tight_2p5m", false, true,
       1'486'616, 1'267'202, 53.43},
      {82, "beach_v17", "default_2m", true, true,
       1'410'832, 1'135'922, 52.66},
      {83, "camera_fresh_rerender", "tight_2p5m", false,
       true, 2'205'672, 1'861'786, 39.19},
  };
}

inline VbvRotate21Summary run_vbv_rotate21_summary(
    const VbvRotate21SummaryInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate21Summary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.record_count = 0;
    out.held_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.max_window_bps = 0;
    out.max_window_index = 0;
    out.min_window_bps = 0;
    out.min_window_index = 0;
    out.min_psnr_db = 0.0;
    out.min_psnr_index = 0;
    out.max_psnr_db = 0.0;
    out.max_psnr_index = 0;
    out.real_encode_this_cut = false;
    out.lines.clear();
    out.hash = 0;
    // Legacy red stays retained even on refusal.
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE21_SUMMARY_";
  if (in.real_encode_this_cut)
    return refuse(prefix + "REAL_ENCODE_CLAIMED_THIS_CUT:"
                           "real_encode_this_cut=true"
                           ":advance128 does not encode"
                           ":summary crosses advance124..127"
                           " measured observations only"
                           ":hardware_encode=NOT_VERIFIED");
  const std::vector<VbvRotate21SummaryRecord> pinned =
      vbv_rotate21_summary_records();
  if (static_cast<std::int64_t>(in.records.size()) !=
      kVbvRotate21SummaryRecordCount)
    return refuse(prefix + "RECORD_COUNT:records=" +
                  std::to_string(in.records.size()) +
                  ":expected=4:rotation_index=80..83");
  for (std::size_t i = 0; i < pinned.size(); ++i) {
    const VbvRotate21SummaryRecord& r = in.records[i];
    const VbvRotate21SummaryRecord& p = pinned[i];
    if (r.rotation_index != p.rotation_index)
      return refuse(prefix + "INDEX_SEQUENCE:slot=" +
                    std::to_string(i) +
                    ":rotation_index=" +
                    std::to_string(r.rotation_index) +
                    ":expected=" +
                    std::to_string(p.rotation_index));
    if (vbv_rotate_category(r.rotation_index) != p.category ||
        r.category != p.category)
      return refuse(prefix + "CATEGORY_MISMATCH:rotation_"
                             "index=" +
                    std::to_string(r.rotation_index) +
                    ":selected=" +
                    vbv_rotate_category(r.rotation_index) +
                    ":record=" + r.category +
                    ":expected=" + p.category);
    if (r.profile != p.profile)
      return refuse(prefix + "PROFILE_MISMATCH:rotation_"
                             "index=" +
                    std::to_string(r.rotation_index) +
                    ":profile=" + r.profile +
                    ":expected=" + p.profile);
    if (r.guarantees_window_cap != p.guarantees_window_cap)
      return refuse(prefix + "GUARANTEES_MISMATCH:rotation_"
                             "index=" +
                    std::to_string(r.rotation_index) +
                    ":profile=" + r.profile +
                    ":guarantees_window_cap=" +
                    bool_name(r.guarantees_window_cap) +
                    ":expected=" +
                    bool_name(p.guarantees_window_cap) +
                    ":tight_2p5m bound 3360000 exceeds "
                    "cap 3000000, never upgraded");
    if (!std::isfinite(r.measured_psnr_db) ||
        r.measured_window_bps != p.measured_window_bps ||
        r.measured_avg_bps != p.measured_avg_bps ||
        fmt_fixed(r.measured_psnr_db, 2) !=
            fmt_fixed(p.measured_psnr_db, 2))
      return refuse(prefix + "MEASURED_DRIFT:rotation_"
                             "index=" +
                    std::to_string(r.rotation_index) +
                    ":window_bps=" +
                    std::to_string(r.measured_window_bps) +
                    ":avg_bps=" +
                    std::to_string(r.measured_avg_bps) +
                    ":psnr_db=" +
                    fmt_fixed(r.measured_psnr_db, 2) +
                    ":expected=" +
                    std::to_string(p.measured_window_bps) +
                    "/" + std::to_string(p.measured_avg_bps) +
                    "/" + fmt_fixed(p.measured_psnr_db, 2) +
                    ":as recorded in advance124..127");
    const bool recomputed_held =
        r.measured_window_bps <= kVbvRotateWindowCapBps &&
        r.measured_psnr_db >= kVbvRotate21SummaryPsnrFloorDb;
    if (r.held != recomputed_held)
      return refuse(prefix + "HELD_MISMATCH:rotation_"
                             "index=" +
                    std::to_string(r.rotation_index) +
                    ":held=" + bool_name(r.held) +
                    ":recomputed=" +
                    bool_name(recomputed_held) +
                    ":window_cap_bps=3000000"
                    ":psnr_floor_db=30.00");
  }
  out.record_count = kVbvRotate21SummaryRecordCount;
  for (const VbvRotate21SummaryRecord& r : in.records) {
    if (r.held) ++out.held_count;
    if (r.guarantees_window_cap)
      ++out.guarantees_true_count;
    else
      ++out.guarantees_false_count;
    if (out.max_window_index == 0 ||
        r.measured_window_bps > out.max_window_bps) {
      out.max_window_bps = r.measured_window_bps;
      out.max_window_index = r.rotation_index;
    }
    if (out.min_window_index == 0 ||
        r.measured_window_bps < out.min_window_bps) {
      out.min_window_bps = r.measured_window_bps;
      out.min_window_index = r.rotation_index;
    }
    if (out.min_psnr_index == 0 ||
        r.measured_psnr_db < out.min_psnr_db) {
      out.min_psnr_db = r.measured_psnr_db;
      out.min_psnr_index = r.rotation_index;
    }
    if (out.max_psnr_index == 0 ||
        r.measured_psnr_db > out.max_psnr_db) {
      out.max_psnr_db = r.measured_psnr_db;
      out.max_psnr_index = r.rotation_index;
    }
    out.lines.push_back(
        "M9_ROTATE21_SUMMARY_RECORD rotation_index=" +
        std::to_string(r.rotation_index) +
        " category=" + r.category + " profile=" + r.profile +
        " guarantees_window_cap=" +
        bool_name(r.guarantees_window_cap) +
        " measured_window_bps=" +
        std::to_string(r.measured_window_bps) +
        " measured_avg_bps=" +
        std::to_string(r.measured_avg_bps) +
        " measured_psnr_db=" +
        fmt_fixed(r.measured_psnr_db, 2) +
        " held=" + bool_name(r.held) +
        " real_encode_this_cut=false");
  }
  out.lines.push_back(
      "M9_ROTATE21_SUMMARY rotation_round=21"
      " rotation_index=80..83 records=4"
      " held_count=" + std::to_string(out.held_count) +
      "/4 guarantees_true=" +
      std::to_string(out.guarantees_true_count) +
      " guarantees_false=" +
      std::to_string(out.guarantees_false_count) +
      " max_window_bps=" +
      std::to_string(out.max_window_bps) +
      " max_window_index=" +
      std::to_string(out.max_window_index) +
      " min_window_bps=" +
      std::to_string(out.min_window_bps) +
      " min_window_index=" +
      std::to_string(out.min_window_index) +
      " min_psnr_db=" + fmt_fixed(out.min_psnr_db, 2) +
      " min_psnr_index=" +
      std::to_string(out.min_psnr_index) +
      " max_psnr_db=" + fmt_fixed(out.max_psnr_db, 2) +
      " max_psnr_index=" +
      std::to_string(out.max_psnr_index) +
      " window_cap_bps=3000000 psnr_floor_db=30.00"
      " real_encode_this_cut=false"
      " encode_this_cut=none"
      " source=advance124..127_measured_observations"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 21u);   // rotation_round
  h = hash_mix(h, 80u);   // first index
  h = hash_mix(h, 83u);   // last index
  h = hash_mix(h, static_cast<std::uint64_t>(out.held_count));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.guarantees_true_count));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.max_window_bps));
  h = hash_double_milli(h, out.min_psnr_db);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance128: advance127 one-hundred-ninety-four
// stages + summary-audit digest chain read-back /
// cross-check = one-hundred-ninety-six stages. Clean short names (advance76 on).

inline constexpr const char* kAdvance128M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance128_v1";

struct Advance128M10Result {
  std::string error;  // "" when chain + digest held
  Advance127M10Result base;  // 194 stages
  std::string manifest_json;       // 196-stage
  std::string prev_manifest_json;  // advance127
  std::vector<std::string> stages;  // 196 on success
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
advance128_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance127_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance128_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance128_cross_check");
    return stages;
  }();
  return kStages;
}

// One-hundred-eighty-eight-stage manifest rebuilt
// from the held advance127 result alone. localized_ids and
// total_bytes are carried verbatim from the held
// one-hundred-ninety-four-stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance128_m10_manifest(
    const Advance127M10Result& base) {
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
  json += kAdvance128M10Schema;
  json += "\",\n  \"stage_count\": 196,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance128_m10_stages();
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

inline Advance128M10Result
cross_check_advance128_m10_digest_export(
    Advance127M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance128M10Result out;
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
      "M10_ADVANCE127_SUMMARY_AUDIT_DIGEST_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages != advance127_m10_stages() ||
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
                  ":expected=194 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance127 manifest byte-matches the
  // manifest rebuilt from its held advance126
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance127_m10_manifest(out.base.base);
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
      build_advance128_m10_manifest(out.base);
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
  out.stages = advance128_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE127_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=196 documents=" +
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

// Export overload: one-hundred-ninety-six-stage
// manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance128M10Result export_advance128_m10_digest(
    Advance127M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE127_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance128M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance128.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance128_m10_manifest(base);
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
  out = cross_check_advance128_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
