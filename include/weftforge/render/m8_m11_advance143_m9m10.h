// Shuttleforge M8-M11 advance, one-hundred-forty-third
// cut, C group (M9+M10 only; AICL/M11 live in
// their own advance143 header) (2026-12-27, based
// on advance142). Wiring pieces only; M8
// v141/preset v139 is the tools/native guardrail
// part:
//
//  M9+: twenty-fourth-round closure summary,
//      rotation indices 92..95 (advance139 92
//      synthetic_static default_2m window
//      2024512 avg 1597788 PSNR 33.88 held
//      guarantees=true; advance140 93
//      camera_motion tight_2p5m window 1460336
//      avg 1261872 PSNR 53.38 held
//      guarantees=false; advance141 94 beach_v17
//      default_2m window 1454120 avg 1144320
//      PSNR 52.72 held guarantees=true;
//      advance142 95 camera_fresh_rerender
//      tight_2p5m window 2290360 avg 1921454
//      PSNR 36.82 held guarantees=false).
//      This cut does NOT encode (real_encode=
//      false, a real-encode claim refuses by
//      name); it only aggregates the four held
//      observations: held 4/4, guarantees
//      true 2 / false 2, max window 2290360
//      (index 95) <= cap 3000000, min PSNR
//      33.88 (index 92), max PSNR 53.38. Entry
//      drift from the canonical table refuses
//      by name. Legacy red 3031632 retained
//      held=false. Hardware encode / real GPU
//      NOT_VERIFIED.
//
//  M10+: advance142 two-hundred-twenty-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (two-hundred-twenty-six
//      stages) --
//      cross_check_advance143_m10_digest_export()
//      takes the held advance142 result plus
//      handed manifest bytes and crosses them:
//      base stages pinned to the advance142 list,
//      base manifest byte-equal to the
//      two-hundred-twenty-four-stage manifest
//      rebuilt from the held advance141 base,
//      mismatched=3 / unaffected=documents-3
//      (unaffected=2 on the five-document
//      fixture), then the handed bytes byte-equal
//      to the two-hundred-twenty-six-stage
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

#include "weftforge/render/m8_m11_advance142_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Twenty-fourth-round closure summary, rotation
// indices 92..95. This cut does NOT encode: no
// ffmpeg run, real_encode=false written out, a
// real-encode claim refuses by name. The four
// entries are the held observations of
// advance139 (92 synthetic_static default_2m),
// advance140 (93 camera_motion tight_2p5m),
// advance141 (94 beach_v17 default_2m) and
// advance142 (95 camera_fresh_rerender
// tight_2p5m), each real ffmpeg strict-VBV in
// its own cut; here they are only aggregated:
// held count, guarantees true/false split, max
// window, min/max PSNR. Any entry drift from
// the canonical table refuses by name (no
// silent re-aggregation of tampered numbers).
// Legacy red 3031632 retained held=false.
// Hardware encode / real GPU NOT_VERIFIED.
inline constexpr std::int64_t kVbvRotate24SummaryRound = 24;
inline constexpr std::int64_t kVbvRotate24SummaryFirst = 92;
inline constexpr std::int64_t kVbvRotate24SummaryLast = 95;

struct VbvRotate24SummaryEntry {
  std::int64_t rotation_index = 0;
  std::string category;
  std::string profile;
  std::int64_t window_bps = 0;
  std::int64_t avg_bps = 0;
  double psnr_db = 0.0;
  bool held = false;
  bool guarantees_window_cap = false;
};

inline std::vector<VbvRotate24SummaryEntry>
vbv_rotate24_canonical_entries() {
  std::vector<VbvRotate24SummaryEntry> entries;
  VbvRotate24SummaryEntry e;
  e.rotation_index = 92;
  e.category = "synthetic_static";
  e.profile = "default_2m";
  e.window_bps = 2'024'512;
  e.avg_bps = 1'597'788;
  e.psnr_db = 33.88;
  e.held = true;
  e.guarantees_window_cap = true;  // bound == cap
  entries.push_back(e);
  e.rotation_index = 93;
  e.category = "camera_motion";
  e.profile = "tight_2p5m";
  e.window_bps = 1'460'336;
  e.avg_bps = 1'261'872;
  e.psnr_db = 53.38;
  e.held = true;
  e.guarantees_window_cap = false;  // bound > cap
  entries.push_back(e);
  e.rotation_index = 94;
  e.category = "beach_v17";
  e.profile = "default_2m";
  e.window_bps = 1'454'120;
  e.avg_bps = 1'144'320;
  e.psnr_db = 52.72;
  e.held = true;
  e.guarantees_window_cap = true;  // bound == cap
  entries.push_back(e);
  e.rotation_index = 95;
  e.category = "camera_fresh_rerender";
  e.profile = "tight_2p5m";
  e.window_bps = 2'290'360;
  e.avg_bps = 1'921'454;
  e.psnr_db = 36.82;
  e.held = true;
  e.guarantees_window_cap = false;  // bound > cap
  entries.push_back(e);
  return entries;
}

struct VbvRotate24SummaryInput {
  std::vector<VbvRotate24SummaryEntry> entries;
  // Must stay false: this cut runs no encode.
  bool real_encode = false;
};

struct VbvRotate24Summary {
  std::string error;  // "" when summary held
  std::int64_t rotation_round = kVbvRotate24SummaryRound;
  std::int64_t entry_count = 0;   // 4 on success
  std::int64_t held_count = 0;    // 4 on success
  std::int64_t guarantees_true_count = 0;   // 2
  std::int64_t guarantees_false_count = 0;  // 2
  std::int64_t max_window_bps = 0;          // 2290360
  std::int64_t max_window_index = 0;        // 95
  double min_psnr_db = 0.0;                 // 33.88
  std::int64_t min_psnr_index = 0;          // 92
  double max_psnr_db = 0.0;                 // 53.38
  bool real_encode = false;  // no encode this cut
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline VbvRotate24Summary run_vbv_rotate24_round_summary(
    const VbvRotate24SummaryInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate24Summary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.entry_count = 0;
    out.held_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.max_window_bps = 0;
    out.max_window_index = 0;
    out.min_psnr_db = 0.0;
    out.min_psnr_index = 0;
    out.max_psnr_db = 0.0;
    out.real_encode = false;
    out.lines.clear();
    out.hash = 0;
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE23_ROUND_SUMMARY_";
  if (in.real_encode)
    return refuse(prefix + "REAL_ENCODE_CLAIM:"
                           "real_encode=true"
                           ":this cut runs no encode"
                           ":closure summary only");
  const std::vector<VbvRotate24SummaryEntry> want =
      vbv_rotate24_canonical_entries();
  if (in.entries.size() != want.size())
    return refuse(prefix + "ENTRY_COUNT:entries=" +
                  std::to_string(in.entries.size()) +
                  ":expected=4 rotation 92..95");
  for (std::size_t i = 0; i < want.size(); ++i) {
    const VbvRotate24SummaryEntry& got = in.entries[i];
    const VbvRotate24SummaryEntry& exp = want[i];
    if (got.rotation_index != exp.rotation_index ||
        got.category != exp.category ||
        got.profile != exp.profile ||
        got.window_bps != exp.window_bps ||
        got.avg_bps != exp.avg_bps ||
        got.psnr_db != exp.psnr_db ||
        got.held != exp.held ||
        got.guarantees_window_cap !=
            exp.guarantees_window_cap ||
        vbv_rotate_category(got.rotation_index) !=
            exp.category)
      return refuse(prefix + "ENTRY_DRIFT:index=" +
                    std::to_string(got.rotation_index) +
                    ":expected canonical rotation "
                    "92..95 table");
  }
  out.entry_count = 4;
  for (const VbvRotate24SummaryEntry& e : in.entries) {
    if (e.held) ++out.held_count;
    if (e.guarantees_window_cap)
      ++out.guarantees_true_count;
    else
      ++out.guarantees_false_count;
    if (e.window_bps > out.max_window_bps) {
      out.max_window_bps = e.window_bps;
      out.max_window_index = e.rotation_index;
    }
    if (out.min_psnr_index == 0 ||
        e.psnr_db < out.min_psnr_db) {
      out.min_psnr_db = e.psnr_db;
      out.min_psnr_index = e.rotation_index;
    }
    if (e.psnr_db > out.max_psnr_db)
      out.max_psnr_db = e.psnr_db;
    out.lines.push_back(
        "M9_ROTATE23_ENTRY rotation_index=" +
        std::to_string(e.rotation_index) +
        " category=" + e.category +
        " profile=" + e.profile +
        " window_bps=" + std::to_string(e.window_bps) +
        " avg_bps=" + std::to_string(e.avg_bps) +
        " psnr_db=" + fmt_fixed(e.psnr_db, 2) +
        " held=" + bool_name(e.held) +
        " guarantees_window_cap=" +
        bool_name(e.guarantees_window_cap));
  }
  out.lines.push_back(
      "M9_ROTATE23_ROUND_SUMMARY rotation_round=23"
      " rotation_first=92 rotation_last=95 entries=4"
      " held_count=" + std::to_string(out.held_count) +
      " guarantees_true_count=" +
      std::to_string(out.guarantees_true_count) +
      " guarantees_false_count=" +
      std::to_string(out.guarantees_false_count) +
      " max_window_bps=" +
      std::to_string(out.max_window_bps) +
      " max_window_index=" +
      std::to_string(out.max_window_index) +
      " window_cap_bps=3000000"
      " min_psnr_db=" + fmt_fixed(out.min_psnr_db, 2) +
      " min_psnr_index=" +
      std::to_string(out.min_psnr_index) +
      " max_psnr_db=" + fmt_fixed(out.max_psnr_db, 2) +
      " real_encode=false encode_this_cut=false"
      " closure_summary_only=true"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 23u);  // rotation_round
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.max_window_bps));
  h = hash_double_milli(h, out.min_psnr_db);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance143: advance142 two-hundred-twenty-four
// stages + summary-audit digest chain read-back /
// cross-check = two-hundred-twenty-six stages. Clean short names (advance76 on).

inline constexpr const char* kAdvance143M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance143_v1";

struct Advance143M10Result {
  std::string error;  // "" when chain + digest held
  Advance142M10Result base;  // 224 stages
  std::string manifest_json;       // 226-stage
  std::string prev_manifest_json;  // advance142
  std::vector<std::string> stages;  // 226 on success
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
advance143_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance142_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance143_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance143_cross_check");
    return stages;
  }();
  return kStages;
}

// One-hundred-eighty-eight-stage manifest rebuilt
// from the held advance142 result alone. localized_ids and
// total_bytes are carried verbatim from the held
// two-hundred-twenty-four-stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance143_m10_manifest(
    const Advance142M10Result& base) {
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
  json += kAdvance143M10Schema;
  json += "\",\n  \"stage_count\": 226,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance143_m10_stages();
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

inline Advance143M10Result
cross_check_advance143_m10_digest_export(
    Advance142M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance143M10Result out;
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
  if (out.base.stages != advance142_m10_stages() ||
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
                  ":expected=224 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance142 manifest byte-matches the
  // manifest rebuilt from its held advance121
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance142_m10_manifest(out.base.base);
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
      build_advance143_m10_manifest(out.base);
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
  out.stages = advance143_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=226 documents=" +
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

// Export overload: two-hundred-twenty-six-stage
// manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance143M10Result export_advance143_m10_digest(
    Advance142M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE136_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance143M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance143.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance143_m10_manifest(base);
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
  out = cross_check_advance143_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
