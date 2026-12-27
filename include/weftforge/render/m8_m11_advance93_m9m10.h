// Shuttleforge M8-M11 advance, ninety-third cut,
// C group (M9+M10 only; AICL/M11 live in their own
// advance93 header) (2026-12-26, based on
// advance92). Wiring pieces only; M8 v91/preset
// v89 is the tools/native guardrail part:
//
//  M9+: fourteen-round rotation closure summary --
//      summarize_vbv_rotate_fourteen_round_closure()
//      cross-checks 56 pinned rotation records
//      (indices 0..55, 14 rounds x 4 categories,
//      advance29 index 0 .. advance92 index 55
//      observation values replayed by each cut's
//      unit test, real_encode=false written out)
//      against category rotation, round, profile
//      (default_2m bound 3000000 guarantees=true
//      for synthetic_static/beach_v17, tight_2p5m
//      bound 3360000 guarantees=false for
//      camera_motion/camera_fresh_rerender, never
//      upgraded), window<=cap 3000000, PSNR>=30
//      floor and held recomputed per record; any
//      drift refuses by name with no lines. All
//      56 held, guarantees 28 true / 28 false,
//      max window 2915072 (index 9), min PSNR
//      34.23 (index 52); fourteenth round
//      rotation 52 synthetic 1844176/34.23 true,
//      53 camera 1902368/50.07 false, 54 beach
//      1440416/50.22 true, 55 fresh
//      2445352/40.79 false. Frame-source
//      disclosure caliber unchanged (synthetic
//      derived / synthetic CPU per-frame
//      re-render as each cut disclosed, never
//      capture, never the advance26 tri frames).
//      Legacy red 3031632 stays retained
//      held=false on every result, refusals
//      included. No new encode this cut
//      (summary only, no_new_encode_this_cut=true
//      written out); hardware encode / real GPU
//      NOT_VERIFIED.
//
//  M10+: advance92 one-hundred-twenty-four-stage
//      chain joined to a summary-audit digest
//      chain read-back layer (one-hundred-twenty-
//      six stages) --
//      cross_check_advance93_m10_digest_export()
//      takes the held advance92 result plus handed
//      manifest bytes and crosses them: base
//      stages pinned to the advance92 list, base
//      manifest byte-equal to the one-hundred-
//      twenty-four-stage manifest rebuilt from the
//      held advance91 base, mismatched=3 /
//      unaffected=documents-3, then the handed
//      bytes byte-equal to the one-hundred-
//      twenty-six-stage manifest rebuilt from the
//      held result alone. The export overload
//      writes the manifest to its own directory
//      (never clobbering), reads it back and
//      crosses; a refusing cross-check removes
//      the file it just wrote. Any forged
//      base/manifest refuses by name with no
//      lines, no stages and no JSON (no half
//      product). Pure file/data; real vsync /
//      GPU / audio NOT_VERIFIED.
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

#include "weftforge/render/m8_m11_advance92_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Fourteen-round rotation closure summary: 56 pinned
// records, indices 0..55 (14 rounds x 4 categories).
// Record struct and PSNR floor are the advance58
// seven-round closure ones, reused as-is; the
// thirteen-round closure was advance88 (52 records).
inline constexpr std::int64_t
    kVbvRotateFourteenClosureRecords = 56;
inline constexpr std::int64_t
    kVbvRotateFourteenClosureRounds = 14;

// Pinned observation values replayed by each cut's
// unit test (advance29 index 0 .. advance92 index
// 55; fourteenth round advance89 index 52 synthetic
// window 1844176 PSNR 34.23 guarantees=true,
// advance90 index 53 camera 1902368/50.07 false,
// advance91 index 54 beach 1440416/50.22 true,
// advance92 index 55 fresh 2445352/40.79 false;
// frame-source disclosure caliber unchanged per
// record: synthetic derived / synthetic CPU
// per-frame re-render as each cut disclosed, never
// capture, never the advance26 tri frames);
// profile/bound/guarantees derive from the
// category: synthetic_static/beach_v17 default_2m
// bound 3000000 guarantees=true, camera_motion/
// camera_fresh_rerender tight_2p5m bound 3360000
// guarantees=false. Held recomputed, never trusted.
// No new encode this cut: summary only,
// real_encode=false, no_new_encode_this_cut=true
// written out in the summary line. Hardware
// encode / real GPU NOT_VERIFIED.
inline std::vector<VbvRotateClosureRecord>
vbv_rotate_fourteen_closure_pinned_records() {
  static const struct { std::int64_t index; std::int64_t window; double psnr; }
      kPinned[56] = {{0, 420000, 45.24},
      {1, 2791768, 41.92},
      {2, 2669072, 43.02},
      {3, 2677960, 37.87},
      {4, 1850000, 41.25},
      {5, 2850000, 34.60},
      {6, 2750000, 36.40},
      {7, 2820000, 35.60},
      {8, 2669072, 43.41},
      {9, 2915072, 38.41},
      {10, 2669072, 44.37},
      {11, 2791768, 41.92},
      {12, 2669072, 43.41},
      {13, 2915072, 38.41},
      {14, 2451264, 39.87},
      {15, 2813440, 40.63},
      {16, 2669072, 43.41},
      {17, 2915072, 38.41},
      {18, 2451264, 39.87},
      {19, 2813440, 40.63},
      {20, 2669072, 43.41},
      {21, 2915072, 38.41},
      {22, 2451264, 39.87},
      {23, 2813440, 40.63},
      {24, 2015096, 46.80},
      {25, 2021944, 34.26},
      {26, 1373984, 45.50},
      {27, 2252208, 46.31},
      {28, 2350584, 48.01},
      {29, 1826624, 48.19},
      {30, 1331088, 50.63},
      {31, 2561912, 43.49},
      {32, 2045128, 43.97},
      {33, 1670160, 51.28},
      {34, 1551624, 44.27},
      {35, 2109112, 48.83},
      {36, 1844752, 42.12},
      {37, 1475224, 46.14},
      {38, 1212200, 49.38},
      {39, 2294056, 42.13},
      {40, 1865088, 37.77},
      {41, 1263144, 52.23},
      {42, 1411608, 47.26},
      {43, 2242008, 41.34},
      {44, 1974296, 34.36},
      {45, 1709688, 47.80},
      {46, 1409408, 49.04},
      {47, 2237296, 40.74},
      {48, 1752480, 34.69},
      {49, 1459536, 54.25},
      {50, 1658712, 47.07},
      {51, 2643912, 44.21},
      {52, 1844176, 34.23},
      {53, 1902368, 50.07},
      {54, 1440416, 50.22},
      {55, 2445352, 40.79}};
  std::vector<VbvRotateClosureRecord> out;
  for (const auto& p : kPinned) {
    VbvRotateClosureRecord r;
    r.rotation_index = p.index;
    r.category = vbv_rotate_category(p.index);
    r.rotation_round = p.index / 4 + 1;
    const bool tight = r.category == "camera_motion" ||
                       r.category == kVbvFreshCameraCategory;
    r.profile_name = tight ? "tight_2p5m" : "default_2m";
    r.vbv_bound_bps = tight ? 3'360'000 : 3'000'000;
    r.guarantees_window_cap = !tight;
    r.measured_window_bps = p.window;
    r.measured_psnr_db = p.psnr;
    r.held = p.window <= kVbvRotateWindowCapBps &&
             p.psnr >= kVbvRotateClosurePsnrFloorDb;
    out.push_back(r);
  }
  return out;
}

struct VbvRotateFourteenClosureSummary {
  std::string error;  // "" when closure held
  std::int64_t record_count = 0;   // 56 on success
  std::int64_t round_count = 0;    // 14 on success
  std::int64_t held_count = 0;
  std::int64_t guarantees_true_count = 0;
  std::int64_t guarantees_false_count = 0;
  std::int64_t max_window_bps = 0;
  std::int64_t max_window_index = -1;
  double min_psnr_db = 0.0;
  std::int64_t min_psnr_index = -1;
  // Summary only this cut: no new encode was run.
  bool real_encode = false;
  bool no_new_encode_this_cut = true;
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Cross-check handed records against the pinned
// table and every closure invariant; any drift
// (count/index/category/round/profile/bound/
// guarantees/window/psnr/held) refuses by name
// with no lines (no half product). Legacy red
// 3031632 retained held=false on every result,
// refusals included. Summary only: this cut ran
// no encode (real_encode=false,
// no_new_encode_this_cut=true); hardware encode
// / real GPU NOT_VERIFIED.
inline VbvRotateFourteenClosureSummary
summarize_vbv_rotate_fourteen_round_closure(
    const std::vector<VbvRotateClosureRecord>& records) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotateFourteenClosureSummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.record_count = 0;
    out.round_count = 0;
    out.held_count = 0;
    out.guarantees_true_count = 0;
    out.guarantees_false_count = 0;
    out.max_window_bps = 0;
    out.max_window_index = -1;
    out.min_psnr_db = 0.0;
    out.min_psnr_index = -1;
    out.lines.clear();
    out.hash = 0;
    return out;
  };
  const std::string prefix = "M9_ROTATE14_CLOSURE_SUMMARY_";
  const auto pinned = vbv_rotate_fourteen_closure_pinned_records();
  if (records.size() != pinned.size())
    return refuse(prefix + "RECORD_COUNT:records=" +
                  std::to_string(records.size()) +
                  ":expected=56");
  std::int64_t per_round[14] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
  std::int64_t per_category[4] = {0, 0, 0, 0};
  for (std::size_t i = 0; i < records.size(); ++i) {
    const auto& r = records[i];
    const auto& p = pinned[i];
    auto drift = [&](const char* field) {
      return refuse(prefix + "RECORD_DRIFT:index=" +
                    std::to_string(i) + ":field=" + field);
    };
    if (r.rotation_index != p.rotation_index) return drift("rotation_index");
    if (r.category != p.category ||
        r.category != vbv_rotate_category(r.rotation_index))
      return drift("category");
    if (r.rotation_round != p.rotation_round) return drift("rotation_round");
    if (r.profile_name != p.profile_name) return drift("profile_name");
    if (r.vbv_bound_bps != p.vbv_bound_bps) return drift("vbv_bound_bps");
    if (r.guarantees_window_cap != p.guarantees_window_cap ||
        r.guarantees_window_cap !=
            (r.vbv_bound_bps <= kVbvRotateWindowCapBps))
      return drift("guarantees_window_cap");
    if (r.measured_window_bps != p.measured_window_bps)
      return drift("measured_window_bps");
    if (std::abs(r.measured_psnr_db - p.measured_psnr_db) > 1e-9)
      return drift("measured_psnr_db");
    const bool held =
        r.measured_window_bps <= kVbvRotateWindowCapBps &&
        r.measured_psnr_db >= kVbvRotateClosurePsnrFloorDb;
    if (r.held != held || r.held != p.held) return drift("held");
    per_round[r.rotation_round - 1]++;
    per_category[r.rotation_index % 4]++;
    if (r.held) out.held_count++;
    if (r.guarantees_window_cap) out.guarantees_true_count++;
    else out.guarantees_false_count++;
    if (r.measured_window_bps > out.max_window_bps) {
      out.max_window_bps = r.measured_window_bps;
      out.max_window_index = r.rotation_index;
    }
    if (i == 0 || r.measured_psnr_db < out.min_psnr_db) {
      out.min_psnr_db = r.measured_psnr_db;
      out.min_psnr_index = r.rotation_index;
    }
  }
  for (int i = 0; i < 14; ++i)
    if (per_round[i] != 4)
      return refuse(prefix + "ROUND_SHAPE:round=" +
                    std::to_string(i + 1) + ":records=" +
                    std::to_string(per_round[i]) + ":expected=4");
  for (int i = 0; i < 4; ++i)
    if (per_category[i] != 14)
      return refuse(prefix + "CATEGORY_SHAPE:slot=" +
                    std::to_string(i) + ":records=" +
                    std::to_string(per_category[i]) + ":expected=14");
  out.record_count = 56;
  out.round_count = 14;
  out.lines.push_back(
      "M9_ROTATE14_CLOSURE_SUMMARY records=56 rounds=14"
      " categories=4 per_round=4 per_category=14 held=" +
      std::to_string(out.held_count) +
      " guarantees_true=" +
      std::to_string(out.guarantees_true_count) +
      " guarantees_false=" +
      std::to_string(out.guarantees_false_count) +
      " window_cap_bps=3000000 max_window_bps=" +
      std::to_string(out.max_window_bps) +
      " max_window_index=" +
      std::to_string(out.max_window_index) +
      " min_psnr_db=" + fmt_fixed(out.min_psnr_db, 2) +
      " min_psnr_index=" +
      std::to_string(out.min_psnr_index) +
      " psnr_floor_db=30.00"
      " observation_replay=true real_encode=false"
      " no_new_encode_this_cut=true"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  for (const auto& r : records) {
    h = hash_mix(h, static_cast<std::uint64_t>(r.rotation_index));
    h = hash_str(h, r.category);
    h = hash_mix(h, static_cast<std::uint64_t>(r.measured_window_bps));
    h = hash_double_milli(h, r.measured_psnr_db);
    h = hash_mix(h, r.held ? 1u : 2u);
    h = hash_mix(h, r.guarantees_window_cap ? 3u : 4u);
  }
  for (const std::string& l : out.lines) h = hash_str(h, l);
  (void)&bool_name;  // address-of marks the imported
  // helper used; a bare function name is MSVC C4551
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance93: advance92 one-hundred-twenty-four stages + summary-audit-digest
// chain read-back / cross-check = one-hundred-twenty-six
// stages. Clean short names (advance76 on).

inline constexpr const char* kAdvance93M10Schema =
    "wf_av_offset_svg_batch_batch_index_audit_export_full_"
    "summary_audit_digest_chain_advance93_v1";

struct Advance93M10Result {
  std::string error;  // "" when chain + digest held
  Advance92M10Result base;  // one-hundred-twenty-four stages
  std::string manifest_json;       // 124-stage
  std::string prev_manifest_json;  // advance92
  std::vector<std::string> stages;  // 126 on success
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
advance93_m10_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        advance92_m10_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance93_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_"
        "digest_chain_advance93_cross_check");
    return stages;
  }();
  return kStages;
}

// One-hundred-twenty-four-stage manifest rebuilt from the
// held advance92 result alone. localized_ids and
// total_bytes are carried verbatim from the held
// one-hundred-twenty-four-stage manifest bytes (which the
// cross-check byte-verifies against a rebuild
// before trusting them); an unparseable held
// manifest yields "" and refuses downstream.
inline std::string build_advance93_m10_manifest(
    const Advance92M10Result& base) {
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
  json += kAdvance93M10Schema;
  json += "\",\n  \"stage_count\": 126,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      advance93_m10_stages();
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

inline Advance93M10Result
cross_check_advance93_m10_digest_export(
    Advance92M10Result base,
    const std::string& manifest_json) {
  using namespace advance17_detail;
  Advance93M10Result out;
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
      "M10_ADVANCE93_SUMMARY_AUDIT_DIGEST_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages != advance92_m10_stages() ||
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
                  ":expected=124 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance92 manifest byte-matches the
  // manifest rebuilt from its held advance88
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_advance92_m10_manifest(out.base.base);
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
      build_advance93_m10_manifest(out.base);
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
  out.stages = advance93_m10_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_ADVANCE93_SUMMARY_AUDIT_DIGEST_EXPORT"
      " stages=126 documents=" +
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

// Export overload: one-hundred-twenty-six-stage manifest into
// its own directory (never clobbering), read
// back, crossed. A refusing cross-check removes
// the file just written.
inline Advance93M10Result export_advance93_m10_digest(
    Advance92M10Result base,
    const std::filesystem::path& dir) {
  const std::string prefix =
      "M10_ADVANCE93_SUMMARY_AUDIT_DIGEST_EXPORT_";
  Advance93M10Result out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      dir / "batch_index_audit_export_full_summary_"
            "audit_digest_chain_advance93.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "TARGET_EXISTS:path=" + path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file) file << build_advance93_m10_manifest(base);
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
  out = cross_check_advance93_m10_digest_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}


}  // namespace wf::milestone
