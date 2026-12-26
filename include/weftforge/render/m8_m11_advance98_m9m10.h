// Shuttleforge M8-M11 advance, ninety-eighth cut,
// C group (M9+M10 only; AICL/M11 live in their own
// advance98 header) (2026-12-26, based on
// advance97). Wiring pieces only; M8 v96/preset
// v94 is the tools/native guardrail part:
//
//  M9+: fifteenth-round rotation closed-loop
//      summary over the four held rotation
//      records (advance94 index 56
//      synthetic_static default_2m
//      guarantees=true window 1798208 avg
//      1626130 PSNR 33.73 held=true; advance95
//      index 57 camera_motion tight_2p5m
//      guarantees=false window 1423184 avg
//      1264546 PSNR 53.45 held=true; advance96
//      index 58 beach_v17 default_2m
//      guarantees=true window 1375752 avg
//      1139652 PSNR 52.82 held=true; advance97
//      index 59 camera_fresh_rerender tight_2p5m
//      guarantees=false window 2347552 avg
//      1923726 PSNR 41.74 held=true):
//      held 4/4, guarantees true=2 false=2 (the
//      tight_2p5m bound 3360000 > cap 3000000 is
//      never upgraded, the default_2m bound
//      3000000 == cap is never downgraded), max
//      measured window 2347552 <= 3000000 cap,
//      min PSNR 33.73. This cut is a summary
//      only: it runs NO encode at all
//      (real_encode_this_cut=false is mandatory
//      and written out; a real-encode or
//      hardware-encode claim refuses by name).
//      Handed records must match the pinned
//      table field for field; any drift
//      (index/category/profile/guarantees/held/
//      window/avg/PSNR) refuses by name with no
//      lines and no summary. Legacy red 3031632
//      stays retained held=false on every
//      result, refusals included. Hardware
//      encode / real GPU NOT_VERIFIED.
//
//  M10+: advance97 one-hundred-thirty-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (one-hundred-thirty-
//      six stages) --
//      cross_check_advance98_m10_digest_export()
//      takes the held advance97 result plus handed
//      manifest bytes and crosses them: base
//      stages pinned to the advance97 list, base
//      manifest byte-equal to the one-hundred-
//      thirty-four-stage manifest rebuilt from the
//      held advance96 base, mismatched=3 /
//      unaffected=documents-3, then the handed
//      bytes byte-equal to the one-hundred-thirty-
//      six-stage manifest rebuilt from the held
//      result alone. The export overload writes
//      the manifest to its own directory (never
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

#include "weftforge/render/m8_m11_advance97_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Fifteenth-round rotation closed-loop summary,
// indices 56-59. Summary only this cut: no encode
// is run, real_encode_this_cut stays false.
inline constexpr std::int64_t kVbvRotate15SummaryRound = 15;
inline constexpr std::int64_t kVbvRotate15SummaryFirstIndex = 56;
inline constexpr std::int64_t kVbvRotate15SummaryLastIndex = 59;
inline constexpr std::int64_t kVbvRotate15SummaryMaxWindowBps =
    2'347'552;
inline constexpr double kVbvRotate15SummaryMinPsnrDb = 33.73;

struct VbvRotate15RoundRecord {
  std::int64_t rotation_index = 0;
  std::string category;
  std::string profile_name;
  bool guarantees_window_cap = false;
  bool held = false;
  std::int64_t measured_window_bps = 0;
  std::int64_t measured_avg_bps = 0;
  double measured_psnr_db = 0.0;
};

// The pinned fifteenth-round table, transcribed
// from the advance94/95/96/97 held records.
inline std::vector<VbvRotate15RoundRecord>
vbv_rotate15_round_records() {
  return {
      {56, "synthetic_static", "default_2m", true, true,
       1'798'208, 1'626'130, 33.73},
      {57, "camera_motion", "tight_2p5m", false, true,
       1'423'184, 1'264'546, 53.45},
      {58, "beach_v17", "default_2m", true, true,
       1'375'752, 1'139'652, 52.82},
      {59, "camera_fresh_rerender", "tight_2p5m", false,
       true, 2'347'552, 1'923'726, 41.74},
  };
}

struct VbvRotate15RoundSummaryInput {
  std::vector<VbvRotate15RoundRecord> records;
  // Mandatory false: this cut summarises the four
  // held records and runs no encode at all.
  bool real_encode_this_cut = false;
  // Mandatory false: hardware encode NOT_VERIFIED.
  bool hardware_encode_claim = false;
};

struct VbvRotate15RoundSummary {
  std::string error;  // "" when summary held
  std::int64_t rotation_round = kVbvRotate15SummaryRound;
  std::int64_t record_count = 0;      // 4 on success
  std::int64_t held_count = 0;        // 4 on success
  std::int64_t guarantees_true_count = 0;   // 2
  std::int64_t guarantees_false_count = 0;  // 2
  bool all_held = false;
  std::int64_t max_measured_window_bps = 0;
  double min_measured_psnr_db = 0.0;
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  bool max_window_within_cap = false;
  bool summary_only = true;
  bool real_encode_this_cut = false;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline VbvRotate15RoundSummary
summarize_vbv_rotate15_round(
    const VbvRotate15RoundSummaryInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate15RoundSummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.record_count = 0;
    out.held_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.all_held = false;
    out.max_measured_window_bps = 0;
    out.min_measured_psnr_db = 0.0;
    out.max_window_within_cap = false;
    out.summary_only = true;
    out.real_encode_this_cut = false;
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "M9_ROTATE15_ROUND_SUMMARY_";
  if (in.real_encode_this_cut)
    return refuse(prefix + "REAL_ENCODE_CLAIM_REFUSED:"
                           "this cut is a fifteenth-round"
                           " summary only and runs no"
                           " encode; real_encode_this_cut"
                           " must stay false");
  if (in.hardware_encode_claim)
    return refuse(prefix + "HARDWARE_ENCODE_CLAIM_REFUSED:"
                           "hardware_encode=NOT_VERIFIED");
  const std::vector<VbvRotate15RoundRecord> pinned =
      vbv_rotate15_round_records();
  if (in.records.size() != pinned.size())
    return refuse(prefix + "RECORD_COUNT:handed=" +
                  std::to_string(in.records.size()) +
                  ":expected=4 indices 56-59");
  for (std::size_t i = 0; i < pinned.size(); ++i) {
    const VbvRotate15RoundRecord& got = in.records[i];
    const VbvRotate15RoundRecord& want = pinned[i];
    if (got.rotation_index != want.rotation_index ||
        got.category != want.category ||
        got.profile_name != want.profile_name ||
        got.guarantees_window_cap !=
            want.guarantees_window_cap ||
        got.held != want.held ||
        got.measured_window_bps !=
            want.measured_window_bps ||
        got.measured_avg_bps != want.measured_avg_bps ||
        std::abs(got.measured_psnr_db -
                 want.measured_psnr_db) > 1e-9)
      return refuse(
          prefix + "RECORD_MISMATCH:slot=" +
          std::to_string(i) + ":expected_index=" +
          std::to_string(want.rotation_index) +
          ":expected_category=" + want.category +
          ":expected_profile=" + want.profile_name +
          ":expected_guarantees_window_cap=" +
          bool_name(want.guarantees_window_cap) +
          ":expected_held=" + bool_name(want.held) +
          ":expected_window_bps=" +
          std::to_string(want.measured_window_bps) +
          ":expected_avg_bps=" +
          std::to_string(want.measured_avg_bps) +
          ":expected_psnr_db=" +
          fmt_fixed(want.measured_psnr_db, 2) +
          ":handed_index=" +
          std::to_string(got.rotation_index) +
          ":handed_category=" + got.category +
          ":handed_profile=" + got.profile_name +
          ":handed_guarantees_window_cap=" +
          bool_name(got.guarantees_window_cap) +
          ":handed_held=" + bool_name(got.held) +
          ":handed_window_bps=" +
          std::to_string(got.measured_window_bps) +
          ":handed_avg_bps=" +
          std::to_string(got.measured_avg_bps) +
          ":handed_psnr_db=" +
          fmt_fixed(got.measured_psnr_db, 2));
    if (vbv_rotate_category(got.rotation_index) !=
        got.category)
      return refuse(prefix + "ROTATION_DRIFT:index=" +
                    std::to_string(got.rotation_index) +
                    ":selected=" +
                    vbv_rotate_category(got.rotation_index) +
                    ":record_category=" + got.category);
  }
  out.record_count = static_cast<std::int64_t>(pinned.size());
  for (const VbvRotate15RoundRecord& r : pinned) {
    if (r.held) ++out.held_count;
    if (r.guarantees_window_cap)
      ++out.guarantees_true_count;
    else
      ++out.guarantees_false_count;
    if (r.measured_window_bps >
        out.max_measured_window_bps)
      out.max_measured_window_bps = r.measured_window_bps;
    if (out.min_measured_psnr_db == 0.0 ||
        r.measured_psnr_db < out.min_measured_psnr_db)
      out.min_measured_psnr_db = r.measured_psnr_db;
  }
  out.all_held = out.held_count == out.record_count;
  out.max_window_within_cap =
      out.max_measured_window_bps <= out.window_cap_bps;
  out.summary_only = true;
  out.real_encode_this_cut = false;
  out.lines.push_back(
      "M9_ROTATE15_ROUND_SUMMARY rotation_round=15"
      " indices=56-59 records=4"
      " categories=synthetic_static,camera_motion,"
      "beach_v17,camera_fresh_rerender"
      " profiles=default_2m,tight_2p5m,default_2m,"
      "tight_2p5m held_count=4 all_held=true"
      " guarantees_true_count=2"
      " guarantees_false_count=2"
      " guarantees_never_upgraded=true"
      " guarantees_never_downgraded=true"
      " max_measured_window_bps=2347552"
      " window_cap_bps=3000000"
      " max_window_within_cap=true"
      " min_measured_psnr_db=33.73"
      " summary_only=true real_encode_this_cut=false"
      " encode_run_this_cut=false"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 15u);  // rotation_round
  h = hash_mix(h, static_cast<std::uint64_t>(out.held_count));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.guarantees_true_count));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.max_measured_window_bps));
  h = hash_double_milli(h, out.min_measured_psnr_db);
  for (const VbvRotate15RoundRecord& r : pinned) {
    h = hash_mix(h, static_cast<std::uint64_t>(
                        r.rotation_index));
    h = hash_str(h, r.category);
    h = hash_str(h, r.profile_name);
    h = hash_mix(h, r.guarantees_window_cap ? 1u : 2u);
    h = hash_mix(h, r.held ? 3u : 4u);
    h = hash_mix(h, static_cast<std::uint64_t>(
                        r.measured_window_bps));
    h = hash_double_milli(h, r.measured_psnr_db);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}


// ============================ M10+ ==========================
// Advance98: advance97 one-hundred-thirty-four stages + summary-audit-digest
// chain read-back / cross-check = one-hundred-thirty-six
// stages. Clean short names (advance76 on).

inline constexpr const char* kAdvance98M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance98_v1";

struct Advance98M10Result {
  std::string error;  // "" when chain + digest held
  Advance97M10Result base;  // one-hundred-thirty-four stages
  std::string manifest_json;       // 136-stage
  std::string prev_manifest_json;  // advance97
  std::vector<std::string> stages;  // 136 on success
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
advance98_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance97_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance98_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance98_cross_check");
    return stages;
  }();
  return kStages;
}

// One-hundred-thirty-six-stage manifest rebuilt from the
// held advance97 result alone. localized_ids and
// total_bytes are carried verbatim from the held
// one-hundred-thirty-four-stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance98_m10_manifest(
    const Advance97M10Result& base) {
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
  json += kAdvance98M10Schema;
  json += "\",\n  \"stage_count\": 136,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance98_m10_stages();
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

inline Advance98M10Result
cross_check_advance98_m10_digest_export(
    Advance97M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance98M10Result out;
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
      "M10_ADVANCE98_SUMMARY_AUDIT_DIGEST_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages != advance97_m10_stages() ||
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
                  ":expected=134 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance97 manifest byte-matches the
  // manifest rebuilt from its held advance96
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance97_m10_manifest(out.base.base);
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
      build_advance98_m10_manifest(out.base);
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
  out.stages = advance98_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE98_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=136 documents=" +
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

// Export overload: one-hundred-thirty-six-stage manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance98M10Result export_advance98_m10_digest(
    Advance97M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE98_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance98M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance98.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance98_m10_manifest(base);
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
  out = cross_check_advance98_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}



}  // namespace wf::milestone
