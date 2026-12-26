// Shuttleforge M8-M11 advance, fifty-third cut,
// B group (M9+M10 only; AICL/M11 live in their own
// advance53 header) (2026-12-26, based on
// advance52). Wiring pieces only; M8 untouched here:
//
//  M9+: six-round rotation closed-loop summary --
//      summarize_vbv_rotate6_rounds() validates the
//      full 24-entry rotation record (indices 0..23,
//      six rounds of the fixed four-category order,
//      category re-derived per index from
//      vbv_rotate_category), counts held/guarantees
//      per category, and cross-checks the closing
//      entry (index 23, camera_fresh_rerender)
//      against the held advance52
//      VbvRotate6FreshEncode when handed in.
//      camera_motion and camera_fresh_rerender
//      guarantees=true refuses by name (never
//      upgraded); a measured miss is held=false in
//      the summary, not a refusal. Legacy red
//      3031632 retained held=false on every result,
//      refusals included. Hardware encode / real
//      GPU NOT_VERIFIED.
//
//  M10+: advance52 forty-four-stage chain joined
//      to a summary read-back layer (forty-six
//      stages) -- cross_check_..._summary_export()
//      takes the held advance52 result plus handed
//      summary-manifest bytes and crosses them:
//      base stages pinned to the advance52 list,
//      base chain_json byte-equal to the manifest
//      rebuilt from the held advance51 base,
//      mismatched=3 / unaffected=documents-3, then
//      the handed bytes byte-equal to the forty-six
//      stage summary manifest rebuilt from the held
//      result alone. The export overload writes the
//      summary manifest to its own directory (never
//      clobbering), reads it back and crosses; a
//      refusing cross-check removes the file it just
//      wrote. Any forged base/manifest refuses by
//      name with no lines, no stages and no JSON
//      (no half product). Pure file/data; real
//      vsync / GPU / audio NOT_VERIFIED.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance52_m9m10.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Six-round rotation (indices 0..23) closed-loop
// summary validation.
inline constexpr std::int64_t kVbvRotate6Rounds = 6;
inline constexpr std::int64_t kVbvRotate6Entries = 24;

struct VbvRotate6RoundEntry {
  std::int64_t rotation_index = -1;
  std::string category;
  bool held = false;
  bool guarantees_window_cap = false;
  std::int64_t legacy_failure_window_bps = 3'031'632;
  bool legacy_held = false;
  bool legacy_retained = true;
};

struct VbvRotate6CategorySummary {
  std::string category;
  std::int64_t runs = 0;    // 6 on success
  std::int64_t held = 0;
  std::int64_t guarantees_true = 0;
  std::int64_t guarantees_false = 0;
};

struct VbvRotate6RoundSummary {
  std::string error;  // "" when the record validated
  std::int64_t rounds = 0;    // 6 on success
  std::int64_t entries = 0;   // 24 on success
  std::int64_t held_count = 0;
  bool all_held = false;      // judged, not refused
  bool closing_cross_checked = false;
  std::vector<VbvRotate6CategorySummary> categories;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps = 3'031'632;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline VbvRotate6RoundSummary summarize_vbv_rotate6_rounds(
    const std::vector<VbvRotate6RoundEntry>& entries,
    const VbvRotate6FreshEncode* closing = nullptr) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  VbvRotate6RoundSummary out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.rounds = 0;
    out.entries = 0;
    out.held_count = 0;
    out.all_held = false;
    out.closing_cross_checked = false;
    out.categories.clear();
    out.lines.clear();
    out.hash = 0;
    // Legacy red stays retained even on refusal.
    out.legacy_failure_window_bps = 3'031'632;
    out.legacy_held = false;
    out.legacy_retained = true;
    return out;
  };
  const std::string prefix = "M9_ROTATE6_ROUND_SUMMARY_";
  if (static_cast<std::int64_t>(entries.size()) !=
      kVbvRotate6Entries)
    return refuse(prefix + "ENTRY_COUNT:entries=" +
                  std::to_string(entries.size()) +
                  ":expected=24 (6 rounds x 4 categories)");
  static const char* kOrder[4] = {
      "synthetic_static", "camera_motion", "beach_v17",
      kVbvFreshCameraCategory};
  std::vector<VbvRotate6CategorySummary> categories;
  for (const char* c : kOrder) {
    VbvRotate6CategorySummary s;
    s.category = c;
    categories.push_back(s);
  }
  std::int64_t held_count = 0;
  for (std::int64_t i = 0; i < kVbvRotate6Entries; ++i) {
    const VbvRotate6RoundEntry& e =
        entries[static_cast<std::size_t>(i)];
    if (e.rotation_index != i)
      return refuse(prefix + "INDEX_SEQUENCE:position=" +
                    std::to_string(i) + ":rotation_index=" +
                    std::to_string(e.rotation_index) +
                    ":expected=" + std::to_string(i));
    const std::string want = vbv_rotate_category(i);
    if (e.category != want)
      return refuse(prefix + "CATEGORY_MISMATCH:index=" +
                    std::to_string(i) + ":category=" +
                    e.category + ":expected=" + want);
    if ((e.category == "camera_motion" ||
         e.category == kVbvFreshCameraCategory) &&
        e.guarantees_window_cap)
      return refuse(prefix + "GUARANTEES_UPGRADE_REFUSED:index=" +
                    std::to_string(i) + ":category=" +
                    e.category +
                    ":guarantees_window_cap=true"
                    ":expected=false:never_upgraded=true");
    if (e.legacy_failure_window_bps != 3'031'632 ||
        e.legacy_held || !e.legacy_retained)
      return refuse(prefix + "LEGACY_DRIFT:index=" +
                    std::to_string(i) +
                    ":legacy_failure_window_bps=" +
                    std::to_string(
                        e.legacy_failure_window_bps) +
                    ":legacy_held=" +
                    bool_name(e.legacy_held) +
                    ":legacy_retained=" +
                    bool_name(e.legacy_retained) +
                    ":expected=3031632/false/true");
    VbvRotate6CategorySummary& s =
        categories[static_cast<std::size_t>(i % 4)];
    ++s.runs;
    if (e.held) {
      ++s.held;
      ++held_count;
    }
    if (e.guarantees_window_cap)
      ++s.guarantees_true;
    else
      ++s.guarantees_false;
  }
  bool closing_checked = false;
  if (closing != nullptr) {
    if (!closing->ok())
      return refuse(prefix + "CLOSING_REFUSED:" +
                    closing->error);
    const VbvRotate6RoundEntry& last = entries.back();
    if (closing->rotate.rotation_index != 23 ||
        closing->rotate.selected_category !=
            kVbvFreshCameraCategory ||
        closing->held != last.held ||
        closing->guarantees_window_cap ||
        last.guarantees_window_cap ||
        closing->legacy_failure_window_bps != 3'031'632 ||
        closing->legacy_held || !closing->legacy_retained)
      return refuse(prefix +
                    "CLOSING_MISMATCH:index=23"
                    ":closing_held=" +
                    bool_name(closing->held) +
                    ":entry_held=" + bool_name(last.held) +
                    ":guarantees_window_cap=false"
                    ":expected=camera_fresh_rerender/false");
    closing_checked = true;
  }
  out.rounds = kVbvRotate6Rounds;
  out.entries = kVbvRotate6Entries;
  out.held_count = held_count;
  out.all_held = held_count == kVbvRotate6Entries;
  out.closing_cross_checked = closing_checked;
  out.categories = categories;
  for (const VbvRotate6CategorySummary& s : categories)
    out.lines.push_back(
        "M9_ROTATE6_CATEGORY category=" + s.category +
        " runs=" + std::to_string(s.runs) +
        " held=" + std::to_string(s.held) +
        " guarantees_true=" +
        std::to_string(s.guarantees_true) +
        " guarantees_false=" +
        std::to_string(s.guarantees_false));
  out.lines.push_back(
      "M9_ROTATE6_ROUND_SUMMARY rounds=6 entries=24"
      " held=" +
      std::to_string(held_count) + " all_held=" +
      bool_name(out.all_held) + " closing_index=23"
      " closing_category=camera_fresh_rerender"
      " closing_cross_checked=" +
      bool_name(closing_checked) +
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, 6u);
  h = hash_mix(h, static_cast<std::uint64_t>(held_count));
  h = hash_mix(h, closing_checked ? 1u : 2u);
  if (closing != nullptr) h = hash_mix(h, closing->hash);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Advance52 forty-four stages + summary read-back /
// cross-check = forty-six stages.
inline constexpr const char*
    kAvOffsetSvgBatchBatchIndexAuditExportFullSummarySchema =
        "wf_av_offset_svg_batch_batch_index_audit_export_full_"
        "summary_v1";

struct AvOffsetSvgBatchMulti3FortyFourStageBatchIndexAuditExportFullSummaryExport {
  std::string error;  // "" when chain + summary held
  // Held advance52 result (forty-four stages).
  AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
      base;
  std::string summary_json;    // 46-stage manifest
  std::string prev_chain_json;  // advance52 manifest
  std::vector<std::string> stages;  // 46 on success
  std::int64_t document_count = 0;
  std::int64_t mismatched = 0;   // 3 on success
  std::int64_t unaffected = 0;   // documents - 3
  std::uint64_t chain_hash = 0;       // FNV-1a of summary
  std::uint64_t prev_chain_hash = 0;  // advance52 chain_hash
  std::vector<std::string> lines;     // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline const std::vector<std::string>&
av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export_stages() {
  static const std::vector<std::string> kStages = [] {
    std::vector<std::string> stages =
        av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export_stages();
    stages.push_back(
        "batch_index_audit_export_full_summary_readback");
    stages.push_back(
        "batch_index_audit_export_full_summary_cross_check");
    return stages;
  }();
  return kStages;
}

// Forty-six-stage summary manifest rebuilt from the held
// advance52 result alone.
inline std::string
build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport&
        base) {
  std::string json = "{\n  \"schema\": \"";
  json += kAvOffsetSvgBatchBatchIndexAuditExportFullSummarySchema;
  json += "\",\n  \"stage_count\": 46,\n  \"stages\": [";
  const std::vector<std::string>& stages =
      av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export_stages();
  for (std::size_t i = 0; i < stages.size(); ++i) {
    if (i > 0) json += ", ";
    json += "\"" + stages[i] + "\"";
  }
  json += "],\n  \"document_count\": " +
          std::to_string(base.document_count) +
          ",\n  \"localized_ids\": [";
  for (std::size_t i = 0; i < base.localized_ids.size(); ++i) {
    if (i > 0) json += ", ";
    json += "\"" + base.localized_ids[i] + "\"";
  }
  json += "],\n  \"mismatched\": " +
          std::to_string(base.mismatched) +
          ",\n  \"unaffected\": " +
          std::to_string(base.unaffected) +
          ",\n  \"total_bytes\": " +
          std::to_string(base.total_bytes) +
          ",\n  \"prev_chain_hash\": \"" +
          advance21_detail::hex64(base.chain_hash) +
          "\"\n}\n";
  return json;
}

inline AvOffsetSvgBatchMulti3FortyFourStageBatchIndexAuditExportFullSummaryExport
cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
    AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
        base,
    const std::string& summary_json) {
  using namespace advance17_detail;
  AvOffsetSvgBatchMulti3FortyFourStageBatchIndexAuditExportFullSummaryExport
      out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.summary_json.clear();
    out.prev_chain_json.clear();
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
      "M10_SVG_BATCH_MULTI3_FORTYFOUR_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_EXPORT_";
  if (!base.ok()) {
    out.base = std::move(base);
    return refuse(prefix + "BASE_REFUSED:" + out.base.error);
  }
  out.base = std::move(base);
  if (out.base.stages !=
          av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export_stages() ||
      out.base.mismatched != 3 ||
      out.base.localized_ids.size() != 3 ||
      out.base.document_count < 4 ||
      out.base.unaffected != out.base.document_count - 3)
    return refuse(prefix + "BASE_SHAPE:stages=" +
                  std::to_string(out.base.stages.size()) +
                  ":documents=" +
                  std::to_string(out.base.document_count) +
                  ":mismatched=" +
                  std::to_string(out.base.mismatched) +
                  ":expected=44 stages,documents>=4,"
                  "mismatched=3");
  // Held advance52 manifest must byte-match the manifest
  // rebuilt from its held advance51 base: a tampered
  // held result refuses here, before the summary cross.
  const std::string rebuilt_prev =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_manifest(
          out.base.base);
  if (out.base.chain_json != rebuilt_prev) {
    std::size_t diff = 0;
    while (diff < out.base.chain_json.size() &&
           diff < rebuilt_prev.size() &&
           out.base.chain_json[diff] == rebuilt_prev[diff])
      ++diff;
    return refuse(prefix + "PREV_CHAIN_BYTES_DISAGREE:held_bytes=" +
                  std::to_string(out.base.chain_json.size()) +
                  ":rebuilt_bytes=" +
                  std::to_string(rebuilt_prev.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  if (summary_json.empty())
    return refuse(prefix + "SUMMARY_EMPTY");
  const std::string manifest =
      build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
          out.base);
  if (summary_json != manifest) {
    std::size_t diff = 0;
    while (diff < summary_json.size() &&
           diff < manifest.size() &&
           summary_json[diff] == manifest[diff])
      ++diff;
    return refuse(prefix + "SUMMARY_BYTES_DISAGREE:handed_bytes=" +
                  std::to_string(summary_json.size()) +
                  ":manifest_bytes=" +
                  std::to_string(manifest.size()) +
                  ":first_diff_offset=" + std::to_string(diff));
  }
  out.summary_json = manifest;
  out.prev_chain_json = out.base.chain_json;
  out.stages =
      av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export_stages();
  out.document_count = out.base.document_count;
  out.mismatched = out.base.mismatched;
  out.unaffected = out.base.unaffected;
  out.prev_chain_hash = out.base.chain_hash;
  out.chain_hash = advance20_detail::fnv1a(manifest);
  out.lines.push_back(
      "M10_SVG_BATCH_MULTI3_FORTYFOUR_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_EXPORT stages=46 documents=" +
      std::to_string(out.document_count) + " mismatched=3"
      " unaffected=" +
      std::to_string(out.unaffected) + " chain_hash=" +
      advance21_detail::hex64(out.chain_hash) +
      " prev_chain_hash=" +
      advance21_detail::hex64(out.prev_chain_hash) +
      " summary_readback=true summary_cross_check=true"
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

// Export overload: summary manifest into its own
// directory (never clobbering), read back, crossed. A
// refusing cross-check removes the file just written.
inline AvOffsetSvgBatchMulti3FortyFourStageBatchIndexAuditExportFullSummaryExport
export_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary(
    AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport
        base,
    const std::filesystem::path& summary_dir) {
  const std::string prefix =
      "M10_SVG_BATCH_MULTI3_FORTYFOUR_STAGE_BATCH_INDEX_AUDIT_"
      "EXPORT_FULL_SUMMARY_EXPORT_";
  AvOffsetSvgBatchMulti3FortyFourStageBatchIndexAuditExportFullSummaryExport
      out;
  if (!base.ok()) {
    out.error = prefix + "BASE_REFUSED:" + base.error;
    out.base = std::move(base);
    return out;
  }
  const std::filesystem::path path =
      summary_dir /
      "batch_index_audit_export_full_summary.json";
  std::error_code ec;
  if (std::filesystem::exists(path, ec)) {
    out.error = prefix + "SUMMARY_TARGET_EXISTS:path=" +
                path.string();
    out.base = std::move(base);
    return out;
  }
  std::filesystem::create_directories(summary_dir, ec);
  {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file)
      file << build_av_offset_svg_batch_multi3_batch_index_audit_export_full_summary_manifest(
          base);
    if (!file) {
      std::filesystem::remove(path, ec);
      out.error = prefix + "SUMMARY_WRITE_FAILED:path=" +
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
      out.error = prefix + "SUMMARY_READ_FAILED:path=" +
                  path.string();
      out.base = std::move(base);
      return out;
    }
  }
  out = cross_check_av_offset_svg_batch_multi3_fortyfour_stage_batch_index_audit_export_full_summary_export(
      std::move(base), on_disk);
  if (!out.ok()) std::filesystem::remove(path, ec);
  return out;
}

}  // namespace wf::milestone
