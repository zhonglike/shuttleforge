// Shuttleforge M8-M11 advance, one-hundred-twenty-third
// cut, C group (M9+M10 only; AICL/M11 live in
// their own advance123 header) (2026-12-27, based
// on advance122). Wiring pieces only; M8
// v121/preset v119 is the tools/native guardrail
// part:
//
//  M9+: twentieth-round closure summary. This cut
//      does NOT encode: no ffmpeg run, no new
//      observation, real_encode=false written out
//      (summary_only_no_encode); a real-encode or
//      hardware-encode-verified claim refuses by
//      name. It aggregates exactly the four
//      twentieth-round spot-checks already held
//      in advance119..122 -- rotation_index 76
//      synthetic_static/default_2m (bound
//      3000000 == cap, guarantees=true, window
//      1841912, avg 1597818, PSNR 33.88,
//      held=true), 77 camera_motion/tight_2p5m
//      (bound 3360000 > cap, guarantees=false,
//      window 1485880, avg 1270602, PSNR 53.42,
//      held=true), 78 beach_v17/default_2m
//      (bound 3000000 == cap, guarantees=true,
//      window 1381264, avg 1141748, PSNR 52.74,
//      held=true), 79
//      camera_fresh_rerender/tight_2p5m (bound
//      3360000 > cap, guarantees=false, window
//      2234792, avg 1938776, PSNR 38.13,
//      held=true) -- pinned entry for entry; any
//      drift, extra/missing entry, guarantees
//      upgrade/downgrade or held flip refuses by
//      name, never re-judged. Statistics:
//      entries=4, held=4, held_false=0,
//      guarantees_true=2, guarantees_false=2,
//      window_within_cap=4, worst window
//      2234792 <= cap 3000000, min PSNR 33.88.
//      Legacy red 3031632 stays retained
//      held=false on every result, refusals
//      included, and is not counted in the four.
//      Hardware encode / real GPU NOT_VERIFIED.
//
//  M10+: advance122 one-hundred-eighty-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (one-hundred-eighty-six
//      stages) --
//      cross_check_advance123_m10_digest_export()
//      takes the held advance122 result plus
//      handed manifest bytes and crosses them:
//      base stages pinned to the advance122 list,
//      base manifest byte-equal to the
//      one-hundred-eighty-four-stage manifest
//      rebuilt from the held advance121 base,
//      mismatched=3 / unaffected=documents-3
//      (unaffected=2 on the five-document
//      fixture), then the handed bytes byte-equal
//      to the one-hundred-eighty-six-stage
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

#include "weftforge/render/m8_m11_advance122_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Twentieth-round closure summary (indices 76..79).
// Summary only: this layer never encodes.
inline constexpr std::int64_t kVbvRotate20SummaryRound = 20;
inline constexpr std::int64_t kVbvRotate20SummaryEntries = 4;

struct VbvRotate20SummaryEntry {
  std::int64_t rotation_index = 0;
  std::string category;
  std::string profile_name;
  std::int64_t vbv_bound_bps = 0;
  std::int64_t measured_window_bps = 0;
  std::int64_t measured_avg_bps = 0;
  double measured_psnr_db = 0.0;
  bool held = false;
  bool guarantees_window_cap = false;
};

struct VbvRotate20ClosureSummaryInput {
  std::vector<VbvRotate20SummaryEntry> entries;
  // Must stay false: summary only, no encode this cut.
  bool real_encode = false;
  std::string encoder = "summary_only_no_encode";
  // Must stay false: hardware encode NOT_VERIFIED.
  bool hardware_encode_verified = false;
};

struct VbvRotate20ClosureSummary {
  std::string error;  // "" when summary held
  std::int64_t rotation_round = kVbvRotate20SummaryRound;
  bool real_encode = false;
  bool summary_only = true;
  std::int64_t entry_count = 0;          // 4 on success
  std::int64_t held_count = 0;           // 4 on success
  std::int64_t held_false_count = 0;     // 0 on success
  std::int64_t guarantees_true_count = 0;   // 2
  std::int64_t guarantees_false_count = 0;  // 2
  std::int64_t window_within_cap_count = 0;  // 4
  std::int64_t worst_window_bps = 0;     // 2234792
  std::int64_t window_cap_bps = kVbvRotateWindowCapBps;
  double min_psnr_db = 0.0;              // 33.88
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// The pinned twentieth-round table (advance119..122).
inline std::vector<VbvRotate20SummaryEntry>
vbv_rotate20_summary_entries() {
  std::vector<VbvRotate20SummaryEntry> entries;
  VbvRotate20SummaryEntry e76;
  e76.rotation_index = 76;
  e76.category = "synthetic_static";
  e76.profile_name = "default_2m";
  e76.vbv_bound_bps = 3'000'000;
  e76.measured_window_bps = 1'841'912;
  e76.measured_avg_bps = 1'597'818;
  e76.measured_psnr_db = 33.88;
  e76.held = true;
  e76.guarantees_window_cap = true;
  entries.push_back(std::move(e76));
  VbvRotate20SummaryEntry e77;
  e77.rotation_index = 77;
  e77.category = "camera_motion";
  e77.profile_name = "tight_2p5m";
  e77.vbv_bound_bps = 3'360'000;
  e77.measured_window_bps = 1'485'880;
  e77.measured_avg_bps = 1'270'602;
  e77.measured_psnr_db = 53.42;
  e77.held = true;
  e77.guarantees_window_cap = false;
  entries.push_back(std::move(e77));
  VbvRotate20SummaryEntry e78;
  e78.rotation_index = 78;
  e78.category = "beach_v17";
  e78.profile_name = "default_2m";
  e78.vbv_bound_bps = 3'000'000;
  e78.measured_window_bps = 1'381'264;
  e78.measured_avg_bps = 1'141'748;
  e78.measured_psnr_db = 52.74;
  e78.held = true;
  e78.guarantees_window_cap = true;
  entries.push_back(std::move(e78));
  VbvRotate20SummaryEntry e79;
  e79.rotation_index = 79;
  e79.category = "camera_fresh_rerender";
  e79.profile_name = "tight_2p5m";
  e79.vbv_bound_bps = 3'360'000;
  e79.measured_window_bps = 2'234'792;
  e79.measured_avg_bps = 1'938'776;
  e79.measured_psnr_db = 38.13;
  e79.held = true;
  e79.guarantees_window_cap = false;
  entries.push_back(std::move(e79));
  return entries;
}

inline VbvRotate20ClosureSummary
run_vbv_rotate20_closure_summary(
    const VbvRotate20ClosureSummaryInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotate20ClosureSummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.real_encode = false;
    out.summary_only = true;
    out.entry_count = 0;
    out.held_count = 0;
    out.held_false_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.window_within_cap_count = 0;
    out.worst_window_bps = 0;
    out.min_psnr_db = 0.0;
    out.lines.clear();
    out.hash = 0;
    // Legacy red stays retained even on refusal.
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE20_CLOSURE_SUMMARY_";
  if (in.real_encode)
    return refuse(prefix + "REAL_ENCODE_CLAIM_REFUSED:"
                           "real_encode=true claimed"
                           ":this cut is summary only"
                           ":no encode was run"
                           ":real_encode=false");
  if (in.encoder != "summary_only_no_encode")
    return refuse(prefix + "ENCODER_CLAIM_REFUSED:encoder=" +
                  in.encoder +
                  ":expected=summary_only_no_encode"
                  ":no ffmpeg/hardware encode this cut");
  if (in.hardware_encode_verified)
    return refuse(prefix + "HARDWARE_ENCODE_CLAIM_REFUSED:"
                           "hardware_encode_verified=true"
                           " claimed"
                           ":hardware_encode=NOT_VERIFIED");
  const std::vector<VbvRotate20SummaryEntry> pinned =
      vbv_rotate20_summary_entries();
  if (in.entries.size() != pinned.size())
    return refuse(prefix + "ENTRY_COUNT:entries=" +
                  std::to_string(in.entries.size()) +
                  ":expected=4:indices=76,77,78,79");
  for (std::size_t i = 0; i < pinned.size(); ++i) {
    const VbvRotate20SummaryEntry& e = in.entries[i];
    const VbvRotate20SummaryEntry& p = pinned[i];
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
        e.measured_window_bps != p.measured_window_bps ||
        e.measured_avg_bps != p.measured_avg_bps ||
        !std::isfinite(e.measured_psnr_db) ||
        std::abs(e.measured_psnr_db - p.measured_psnr_db) >
            0.005 ||
        e.held != p.held ||
        e.guarantees_window_cap != p.guarantees_window_cap)
      return refuse(prefix + "ENTRY_DRIFT:index=" +
                    std::to_string(p.rotation_index) +
                    ":category=" + e.category +
                    ":profile=" + e.profile_name +
                    ":vbv_bound_bps=" +
                    std::to_string(e.vbv_bound_bps) +
                    ":measured_window_bps=" +
                    std::to_string(e.measured_window_bps) +
                    ":held=" + bool_name(e.held) +
                    ":guarantees_window_cap=" +
                    bool_name(e.guarantees_window_cap) +
                    ":expected=" + p.category + "/" +
                    p.profile_name + "/" +
                    std::to_string(p.vbv_bound_bps) + "/" +
                    std::to_string(p.measured_window_bps) +
                    "/held=true/guarantees=" +
                    bool_name(p.guarantees_window_cap) +
                    ":never_rejudged=true");
    // guarantees is bound-vs-cap, dual-checked here.
    if (e.guarantees_window_cap !=
        (e.vbv_bound_bps <= kVbvRotateWindowCapBps))
      return refuse(prefix + "GUARANTEES_MISMATCH:index=" +
                    std::to_string(e.rotation_index) +
                    ":vbv_bound_bps=" +
                    std::to_string(e.vbv_bound_bps) +
                    ":window_cap_bps=3000000"
                    ":guarantees_window_cap=" +
                    bool_name(e.guarantees_window_cap));
  }
  out.entry_count = 4;
  for (const VbvRotate20SummaryEntry& e : in.entries) {
    if (e.held) ++out.held_count; else ++out.held_false_count;
    if (e.guarantees_window_cap)
      ++out.guarantees_true_count;
    else
      ++out.guarantees_false_count;
    if (e.measured_window_bps <= kVbvRotateWindowCapBps)
      ++out.window_within_cap_count;
    if (e.measured_window_bps > out.worst_window_bps)
      out.worst_window_bps = e.measured_window_bps;
    if (out.min_psnr_db == 0.0 ||
        e.measured_psnr_db < out.min_psnr_db)
      out.min_psnr_db = e.measured_psnr_db;
  }
  out.lines.push_back(
      "M9_ROTATE20_CLOSURE_SUMMARY rotation_round=20"
      " indices=76,77,78,79 entries=4"
      " summary_only=true real_encode=false"
      " encoder=summary_only_no_encode"
      " no_encode_this_cut=true"
      " held_count=" + std::to_string(out.held_count) +
      " held_false_count=" +
      std::to_string(out.held_false_count) +
      " guarantees_true_count=" +
      std::to_string(out.guarantees_true_count) +
      " guarantees_false_count=" +
      std::to_string(out.guarantees_false_count) +
      " window_within_cap_count=" +
      std::to_string(out.window_within_cap_count) +
      " worst_window_bps=" +
      std::to_string(out.worst_window_bps) +
      " window_cap_bps=3000000"
      " min_psnr_db=" + fmt_fixed(out.min_psnr_db, 2) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " legacy_counted_in_entries=false"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 20u);  // rotation_round
  h = hash_mix(h, static_cast<std::uint64_t>(out.held_count));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.guarantees_true_count));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.worst_window_bps));
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}







// ============================ M10+ ==========================
// Advance123: advance122 one-hundred-eighty-four
// stages + summary-audit digest chain read-back /
// cross-check = one-hundred-eighty-six stages. Clean short names (advance76 on).

inline constexpr const char* kAdvance123M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance123_v1";

struct Advance123M10Result {
  std::string error;  // "" when chain + digest held
  Advance122M10Result base;  // 184 stages
  std::string manifest_json;       // 186-stage
  std::string prev_manifest_json;  // advance122
  std::vector<std::string> stages;  // 186 on success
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
advance123_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance122_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance123_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance123_cross_check");
    return stages;
  }();
  return kStages;
}

// One-hundred-eighty-six-stage manifest rebuilt
// from the held advance122 result alone. localized_ids and
// total_bytes are carried verbatim from the held
// one-hundred-eighty-four-stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance123_m10_manifest(
    const Advance122M10Result& base) {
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
  json += kAdvance123M10Schema;
  json += "\",\n  \"stage_count\": 186,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance123_m10_stages();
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

inline Advance123M10Result
cross_check_advance123_m10_digest_export(
    Advance122M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance123M10Result out;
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
      "M10_ADVANCE122_SUMMARY_AUDIT_DIGEST_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages != advance122_m10_stages() ||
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
                  ":expected=184 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance122 manifest byte-matches the
  // manifest rebuilt from its held advance121
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance122_m10_manifest(out.base.base);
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
      build_advance123_m10_manifest(out.base);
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
  out.stages = advance123_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE122_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=186 documents=" +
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

// Export overload: one-hundred-eighty-six-stage
// manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance123M10Result export_advance123_m10_digest(
    Advance122M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE122_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance123M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance123.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance123_m10_manifest(base);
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
  out = cross_check_advance123_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
