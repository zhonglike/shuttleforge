// Shuttleforge M8-M11 advance, sixty-eighth cut,
// C group (M9+M10 only; AICL/M11 live in their own
// advance68 header) (2026-12-26, based on
// advance67). Wiring pieces only; M8 v66/preset
// v64 is the tools/native guardrail part:
//
//  M9+: nine-round rotation closure summary --
//      summarize_vbv_rotate_nine_round_closure()
//      cross-checks 36 pinned rotation records
//      (indices 0..35, 9 rounds x 4 categories,
//      advance29 index 0 .. advance67 index 35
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
//      36 held, guarantees 18 true / 18 false,
//      max window 2915072 (index 9), min PSNR
//      34.26 (index 25). Legacy red 3031632 stays
//      retained held=false on every result,
//      refusals included. No new encode this cut
//      (summary only, no_new_encode_this_cut=true
//      written out); hardware encode / real GPU
//      NOT_VERIFIED.
//
//  M10+: advance67 seventy-four-stage chain joined
//      to a summary-audit digest chain read-back
//      layer (seventy-six stages) --
//      cross_check_..._summary_audit_digest..._
//      audit_export() takes the held advance67
//      result plus handed manifest bytes and
//      crosses them: base stages pinned to the
//      advance67 list, base manifest byte-equal
//      to the seventy-four-stage manifest rebuilt
//      from the held advance66 base,
//      mismatched=3 / unaffected=documents-3,
//      then the handed bytes byte-equal to the
//      seventy-six-stage manifest rebuilt from
//      the held result alone. The export overload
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

#include "weftforge/render/m8_m11_advance67_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Nine-round rotation closure summary: 36 pinned
// records, indices 0..35 (9 rounds x 4 categories).
// Record struct and PSNR floor are the advance58
// seven-round closure ones, reused as-is; the
// eight-round closure was advance63 (32 records).
inline constexpr std::int64_t
    kVbvRotateNineClosureRecords = 36;
inline constexpr std::int64_t
    kVbvRotateNineClosureRounds = 9;

// Pinned observation values replayed by each cut's
// unit test (advance29 index 0 .. advance67 index
// 35; ninth round advance64 index 32 synthetic
// window 2045128 PSNR 43.97 guarantees=true,
// advance65 index 33 camera 1670160/51.28 false,
// advance66 index 34 beach 1551624/44.27 true,
// advance67 index 35 fresh 2109112/48.83 false);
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
vbv_rotate_nine_closure_pinned_records() {
  static const struct { std::int64_t index; std::int64_t window; double psnr; }
      kPinned[36] = {{0, 420000, 45.24},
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
      {35, 2109112, 48.83}};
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

struct VbvRotateNineClosureSummary {
  std::string error;  // "" when closure held
  std::int64_t record_count = 0;   // 36 on success
  std::int64_t round_count = 0;    // 9 on success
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
inline VbvRotateNineClosureSummary
summarize_vbv_rotate_nine_round_closure(
    const std::vector<VbvRotateClosureRecord>& records) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRotateNineClosureSummary out;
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
  const std::string prefix = "M9_ROTATE9_CLOSURE_SUMMARY_";
  const auto pinned = vbv_rotate_nine_closure_pinned_records();
  if (records.size() != pinned.size())
    return refuse(prefix + "RECORD_COUNT:records=" +
                  std::to_string(records.size()) +
                  ":expected=36");
  std::int64_t per_round[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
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
  for (int i = 0; i < 9; ++i)
    if (per_round[i] != 4)
      return refuse(prefix + "ROUND_SHAPE:round=" +
                    std::to_string(i + 1) + ":records=" +
                    std::to_string(per_round[i]) + ":expected=4");
  for (int i = 0; i < 4; ++i)
    if (per_category[i] != 9)
      return refuse(prefix + "CATEGORY_SHAPE:slot=" +
                    std::to_string(i) + ":records=" +
                    std::to_string(per_category[i]) + ":expected=9");
  out.record_count = 36;
  out.round_count = 9;
  out.lines.push_back(
      "M9_ROTATE9_CLOSURE_SUMMARY records=36 rounds=9"
      " categories=4 per_round=4 per_category=9 held=" +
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
// Advance67 seventy-four stages + summary-audit-
// digest-audit-digest-audit-digest-audit-
// digest-audit-digest read-back / cross-check =
// seventy-six stages.
inline constexpr const char*
    kAvOffsetSvgBatchBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditSchema =
        "wf_av_offset_svg_batch_batch_index_audit_export_full_"
        "summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_v1";

struct AvOffsetSvgBatchMulti3SeventyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport {
  std::string error;  // "" when chain + audit held
  // Held advance67 result (seventy-four stages).
  AvOffsetSvgBatchMulti3SeventyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
      base;
  std::string summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json;  // 76-stage
  std::string prev_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json;  // adv67
  std::vector<std::string> stages;  // 76 on success
  std::int64_t document_count = 0;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::uint64_t chain_hash = 0;       // FNV-1a of audit
  std::uint64_t prev_chain_hash = 0;  // advance67 chain_hash
  std::vector<std::string> lines;     // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        av_offset_svg_batch_multi3_seventytwo_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_digest_"
        "audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_audit_digest_"
        "audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_cross_check");
    return stages;
  }();
  return kStages;
}

// Seventy-four-stage summary-audit-digest-
// audit-digest-audit-digest-audit-digest-audit-
// digest manifest rebuilt from the held advance67
// result alone.
inline std::string
build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_manifest(
    const AvOffsetSvgBatchMulti3SeventyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport&
        base) {
  std::string json = "{\n  \"schema\": \"";
  json +=
      kAvOffsetSvgBatchBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditSchema;
  json += "\",\n  \"stage_count\": 76,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export_stages();
  for (std::size_t i = 0; i < stages.size(); ++i) {
    if (i > 0) json += ", ";
    json += "\"" + stages[i] + "\"";
  }
  json += "],\n  \"document_count\": " +
          std::to_string(base.document_count) +
          ",\n  \"localized_ids\": [";
  for (std::size_t i = 0; i < base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.localized_ids.size();
       ++i) {
    if (i > 0) json += ", ";
    json += "\"" + base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.localized_ids[i] + "\"";
  }
  json += "],\n  \"mismatched\": " +
          std::to_string(base.mismatched) +
          ",\n  \"unaffected\": " +
          std::to_string(base.unaffected) +
          ",\n  \"total_bytes\": " +
          std::to_string(base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.total_bytes) +
          ",\n  \"prev_chain_hash\": \"" +
          advance21_detail::hex64(base.chain_hash) +
          "\"\n}\n";
  return json;
}

inline AvOffsetSvgBatchMulti3SeventyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
cross_check_av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
    AvOffsetSvgBatchMulti3SeventyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
        base,
    const std::string& summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json) {
  using namespace advance17_detail;
  AvOffsetSvgBatchMulti3SeventyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
      out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.clear();
    out.prev_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json.clear();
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
      "M10_SVG_BATCH_MULTI3_SEVENTY_TWO_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages !=
          av_offset_svg_batch_multi3_seventytwo_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_export_stages() ||
      out.base.mismatched != 3 ||
      out.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.base.localized_ids.size() != 3 ||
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
                  ":expected=74 stages,documents>=4,"
                  "mismatched=3,unaffected=documents-3");
  // Held advance67 manifest byte-matches the
  // manifest rebuilt from its held advance66
  // base: a tampered held result refuses here,
  // before the summary-audit cross.
  const std::string rebuilt_prev =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_manifest(
          out.base.base);
  if (out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json != rebuilt_prev) {
    std::size_t diff = 0;
    while (diff < out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json.size() &&
           diff < rebuilt_prev.size() &&
           out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json[diff] == rebuilt_prev[diff])
      ++diff;
    return refuse(prefix +
                  "PREV_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_BYTES_DISAGREE:held_bytes=" +
                  std::to_string(out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json.size()) +
                  ":rebuilt_bytes=" +
                  std::to_string(rebuilt_prev.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  if (summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.empty())
    return refuse(prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EMPTY");
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_manifest(
          out.base);
  if (summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json != manifest) {
    std::size_t diff = 0;
    while (diff < summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.size() &&
           diff < manifest.size() &&
           summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json[diff] == manifest[diff])
      ++diff;
    return refuse(prefix +
                  "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_BYTES_DISAGREE:handed_bytes=" +
                  std::to_string(summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json.size()) +
                  ":manifest_bytes=" +
                  std::to_string(manifest.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  out.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_json = manifest;
  out.prev_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json = out.base.summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_json;
  out.stages =
      av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_SEVENTY_TWO_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EXPORT stages=76 documents=" +
      std::to_string(out.document_count) + " mismatched=3"
      " unaffected=" +
      std::to_string(out.unaffected) + " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " prev_chain_hash=" +
      advance21_detail::hex64(out.prev_chain_hash) +
      " summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_readback=true"
      " summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_cross_check=true"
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

// Export overload: digest-audit-digest-
// audit-digest-audit-digest-audit-digest manifest into its
// own directory (never clobbering), read back,
// crossed. A refusing cross-check removes the file
// just written.
inline AvOffsetSvgBatchMulti3SeventyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
export_av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit(
    AvOffsetSvgBatchMulti3SeventyTwoStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestExport
        base,
    const std::filesystem::path& summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_dir) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_SEVENTY_TWO_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_EXPORT_";
  AvOffsetSvgBatchMulti3SeventyFourStageBatchIndexAuditExportFullSummaryAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditDigestAuditExport
      out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_dir /
      "batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_TARGET_EXISTS:path=" +
                path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file)
      file << build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_digest_audit_manifest(
          base);
    if (!file) {
      std::filesystem::remove(path, ec);
      out.error = prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_WRITE_FAILED:path=" +
                  path.string();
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
      out.error = prefix + "SUMMARY_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_DIGEST_AUDIT_READ_FAILED:path=" +
                  path.string();
      out.base = std::move(base);
      return out;
    }
  }
  out = cross_check_av_offset_svg_batch_multi3_seventyfour_stage_batch_index_audit_export_full_summary_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_digest_audit_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
