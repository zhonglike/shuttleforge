// Shuttleforge M8-M11 advance, twenty-sixth cut
// (2026-12-26, based on advance25). Data-layer pieces
// only; M8 is not touched by this cut:
//
//  M9+: camera fresh per-frame re-render encode spot
//      check -- verify_vbv_regression_camera_fresh_
//      rerender_spotcheck() is the fresh-frame
//      counterpart of the advance25 derived-frame
//      camera spot check: the caller must claim a
//      fresh per-frame true re-render (structured
//      flag plus the disclosure tokens in the frame-
//      source label), derived frames refuse by name
//      here (they belong to the advance25 path), and
//      the measured frame complexity (mean / peak /
//      min over frames-1 pairs, mean|frame diff|+0.01)
//      rides the verdict with shape checks. 240 frames
//      delegate to the advance25 camera verdict; a
//      reduced 120-frame run is judged against the
//      same resolved case and disclosed as reduced
//      with a mandatory reason, never dressed as the
//      full case. Tight guarantees_window_cap=false
//      stands (VBV bound 3360000 > cap 3000000), the
//      legacy red 3031632bps stays retained /
//      held=false. This layer runs no encode and no
//      render: tools/m9_camera_fresh_rerender_demo.cpp
//      judges the ffmpeg strict-VBV encode of frames
//      from tools/m9_rerender_frames.py (tri Vulkan
//      shader, llvmpipe software, U_TIME camera).
//      Hardware encode / real GPU NOT_VERIFIED.
//
//  M10+: SVG batch multi-document tamper localization
//      recovery sequence -- run_av_offset_svg_batch_
//      tamper_localization_sequence() exports a batch
//      of at least two documents, verifies clean,
//      tampers one byte of one named document (same
//      size), requires the named HASH_MISMATCH:<id>
//      refusal, then audits EVERY document against
//      the batch index entries (per-document id /
//      file / path / index position / expected vs
//      actual hash) proving exactly the tampered
//      document mismatches and every other document
//      is unaffected, restores the exact bytes, and
//      verifies clean with the identical hash. This
//      is the localization counterpart of the
//      advance24 document chain (which named the id
//      but audited no neighbours) and the advance25
//      index-side recovery. An unknown tamper id or
//      a single-document batch refuses before any
//      write. peak_bucket_index_rederived=false and
//      real_gpu=NOT_VERIFIED ride the summary line.
//
//  AICL+: Enter-expand + poll-heal-prune snapshot
//      sequence assertion -- verify_aicl_panel_enter_
//      poll_snapshot_sequence() asserts a recorded
//      sequence of advance24/25 expanded-cursor
//      snapshots step by step: each snapshot ok, hash
//      recomputed over its text, uniform line width,
//      expanded_count equal to the expected expanded
//      set with an ERROR DETAIL block per expected
//      row, expected/forbidden text needles, focus
//      where checked, and every expanded row that
//      disappears between consecutive steps named by
//      an ENTER_TOGGLE_PRUNED:<id> (poll heal) or
//      ENTER_COLLAPSE:<id> (Enter) event on that
//      step -- a silently vanishing expansion is a
//      named sequence refusal. The sequence must
//      start unexpanded, reach an expanded step, and
//      end healed-pruned to zero expansions.
//      ai_policy_widened=false at every step, A3
//      online channel still unauthorized, not done.
//      tools/aicl_panel_enter_poll_sequence_demo.cpp
//      wires it to real .aicl packages (break ->
//      Enter expand -> fix -> poll prune).
//
//  M11+: verdict+progress+determinism three-section
//      fixed-width report -- render_import_batch_
//      verdict_progress_determinism_report() renders
//      ONE fixed-width text with three named
//      sections: [1/3 VERDICT] the advance22 verdict
//      console verbatim, [2/3 PROGRESS] one advance20
//      progress snapshot per run under its RUN header
//      (live event order, labelled), [3/3
//      DETERMINISM] the per-worker canonical hash
//      table with hashes_equal / first-diff naming,
//      and a closing footer carrying
//      formal_assets_present=0 as the last line. A
//      nonzero formal count at any layer refuses by
//      name with no text (advance25 console gate
//      reused); a width disagreement refuses instead
//      of truncating. deterministic=false renders as
//      a verdict with the first differing run named,
//      never softened. Real std::thread workers=1/4
//      hash equality is the demo's job
//      (tools/m11_verdict_progress_determinism_
//      report_demo.cpp); this layer is pure data.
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

#include "weftforge/render/m8_m11_advance25.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Camera fresh per-frame re-render encode spot check.
struct VbvCameraFreshRerenderInput {
  AutoEncodeObservation obs;
  // Measured frame complexity over complexity_pairs
  // consecutive frame pairs (mean|frame diff| + 0.01,
  // rgb24): the same statistic the regression table
  // probes and tools/m9_rerender_frames.py finalize
  // reports. complexity_pairs must equal frames - 1.
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 0.0;
  std::int64_t complexity_pairs = 0;
  // Structured frame-source claim. Fresh per-frame
  // true re-render only: derived frames (decoded
  // from an earlier encode, pan-crop of a still, ...)
  // refuse by name on this path.
  bool fresh_per_frame_rerender = false;
  bool derived_frames = false;
  // Renderer that produced the frames, e.g.
  // "tri Vulkan shader llvmpipe software U_TIME".
  std::string renderer_label;
  // Must carry the disclosure tokens
  // "fresh per-frame true re-render" and
  // "NOT derived" verbatim.
  std::string frame_source_label;
  // Mandatory when obs.frames == 120 (reduced run);
  // must be empty for the full 240-frame case.
  std::string reduced_reason;
};

struct VbvCameraFreshRerenderSpotCheck {
  std::string error;  // "" when the verdict was computed
  // Advance25 camera verdict; populated on the full
  // 240-frame path, empty on the reduced 120 path
  // (judged here against the same resolved case).
  VbvCameraRealEncodeSpotCheck camera;
  std::int64_t frames = 0;
  bool reduced_frames = false;  // 120, disclosed
  bool fresh_per_frame_rerender = true;
  bool derived_frames = false;
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  double complexity_min = 0.0;
  std::int64_t complexity_pairs = 0;
  // Tight caliber, as advance25: never upgraded by a
  // measured window within cap.
  bool guarantees_window_cap = false;
  bool held = false;
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Judge one measured tight_2p5m encode of FRESH
// per-frame re-rendered camera frames. The caller ran
// the re-render (per-frame, time uniform advancing)
// and ffmpeg strict VBV, and measured window / PSNR /
// avg / complexity. Held=false is a verdict with
// lines, not a refusal.
inline VbvCameraFreshRerenderSpotCheck
verify_vbv_regression_camera_fresh_rerender_spotcheck(
    const VbvCameraFreshRerenderInput& in,
    const VbvRegressionDryConfig& dry_cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvCameraFreshRerenderSpotCheck out;
  out.frames = in.obs.frames;
  out.complexity_mean = in.complexity_mean;
  out.complexity_peak = in.complexity_peak;
  out.complexity_min = in.complexity_min;
  out.complexity_pairs = in.complexity_pairs;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.held = false;
    return out;
  };
  const std::string prefix = "M9_CAMERA_FRESH_RERENDER_";
  if (in.derived_frames)
    return refuse(prefix +
                  "DERIVED_FRAMES_REFUSED:derived frames "
                  "belong to the advance25 camera spot "
                  "check, not the fresh re-render path");
  if (!in.fresh_per_frame_rerender)
    return refuse(prefix +
                  "NOT_CLAIMED:fresh_per_frame_rerender="
                  "false");
  const std::string& label = in.frame_source_label;
  if (label.find("fresh per-frame true re-render") ==
          std::string::npos ||
      label.find("NOT derived") == std::string::npos)
    return refuse(
        prefix +
        "FRAME_SOURCE_LABEL_NOT_FRESH_DISCLOSED:need "
        "tokens \"fresh per-frame true re-render\" and "
        "\"NOT derived\":label=\"" +
        label + "\"");
  const std::string renderer_err =
      advance21_detail::label_error(in.renderer_label,
                                    "M9_CAMERA_FRESH_RENDERER",
                                    128);
  if (!renderer_err.empty()) return refuse(renderer_err);
  if (in.obs.width != 640 || in.obs.height != 360)
    return refuse(prefix + "SHAPE_UNEXPECTED:size=" +
                  std::to_string(in.obs.width) + "x" +
                  std::to_string(in.obs.height) +
                  ":expected=640x360");
  if (in.obs.frames != 240 && in.obs.frames != 120)
    return refuse(prefix + "FRAME_COUNT_UNEXPECTED:frames=" +
                  std::to_string(in.obs.frames) +
                  ":expected=240(full) or 120(reduced, "
                  "disclosed)");
  out.reduced_frames = in.obs.frames == 120;
  if (out.reduced_frames && in.reduced_reason.empty())
    return refuse(prefix +
                  "REDUCED_REASON_MISSING:frames=120 "
                  "must disclose why the full 240-frame "
                  "case was not run");
  if (!out.reduced_frames && !in.reduced_reason.empty())
    return refuse(prefix +
                  "REDUCED_REASON_UNEXPECTED:frames=240 "
                  "is the full case, no reduced reason "
                  "may ride it");
  if (!in.reduced_reason.empty()) {
    const std::string reason_err =
        advance21_detail::label_error(
            in.reduced_reason, "M9_CAMERA_FRESH_REDUCED_REASON",
            256);
    if (!reason_err.empty()) return refuse(reason_err);
  }
  // Complexity shape: finite, ordered, pairs exact.
  // The statistic is mean|diff| + 0.01, so min >= 0.01
  // up to caller rounding (4 decimals in evidence).
  if (!std::isfinite(in.complexity_mean) ||
      !std::isfinite(in.complexity_peak) ||
      !std::isfinite(in.complexity_min) ||
      in.complexity_min < 0.009 ||
      in.complexity_mean < in.complexity_min ||
      in.complexity_peak < in.complexity_mean)
    return refuse(prefix + "COMPLEXITY_SHAPE_INVALID:mean=" +
                  fmt_fixed(in.complexity_mean, 4) +
                  ":peak=" + fmt_fixed(in.complexity_peak, 4) +
                  ":min=" + fmt_fixed(in.complexity_min, 4) +
                  ":need 0.01<=min<=mean<=peak");
  if (in.complexity_pairs != in.obs.frames - 1)
    return refuse(prefix + "COMPLEXITY_PAIRS_MISMATCH:pairs=" +
                  std::to_string(in.complexity_pairs) +
                  ":frames=" + std::to_string(in.obs.frames) +
                  ":expected_pairs=" +
                  std::to_string(in.obs.frames - 1));

  std::int64_t window_cap = 0;
  std::string psnr_verdict;
  if (!out.reduced_frames) {
    out.camera =
        verify_vbv_regression_camera_real_encode_spotcheck(
            in.obs, label, dry_cfg);
    if (!out.camera.ok())
      return refuse(prefix + "CAMERA_SPOTCHECK_REFUSED:" +
                    out.camera.error);
    out.held = out.camera.held;
    window_cap = out.camera.spotcheck.window_cap_bps;
    psnr_verdict = out.camera.spotcheck.psnr_verdict;
    out.lines = out.camera.lines;
  } else {
    // Reduced run: judge against the same resolved
    // camera case (cap + expected PSNR interval),
    // disclosed as reduced on every line it touches.
    const VbvRegressionSpotCheckCase resolved =
        resolve_vbv_regression_camera_spotcheck_case(dry_cfg);
    if (!resolved.ok())
      return refuse(prefix + "CASE_RESOLVE_REFUSED:" +
                    resolved.error);
    if (in.obs.measured_worst_window_bps <= 0 ||
        !std::isfinite(in.obs.measured_psnr_db) ||
        in.obs.measured_psnr_db <= 0.0 ||
        in.obs.measured_avg_bps <= 0)
      return refuse(prefix + "OBSERVATION_INVALID:window=" +
                    std::to_string(
                        in.obs.measured_worst_window_bps) +
                    ":psnr=" +
                    fmt_fixed(in.obs.measured_psnr_db, 4) +
                    ":avg=" +
                    std::to_string(in.obs.measured_avg_bps));
    const VbvRegressionDryCaseResult& c = resolved.case_result;
    window_cap = c.window_cap_bps;
    const VbvProfileRecommendation& rec =
        c.recommendation.recommendation;
    psnr_verdict =
        in.obs.measured_psnr_db < rec.expected_psnr_low_db
            ? "BELOW_EXPECTED_INTERVAL"
            : (in.obs.measured_psnr_db >
                       rec.expected_psnr_high_db
                   ? "ABOVE_EXPECTED_INTERVAL"
                   : "WITHIN_EXPECTED_INTERVAL");
    const bool within =
        in.obs.measured_worst_window_bps <= window_cap;
    out.held = within &&
               psnr_verdict != "BELOW_EXPECTED_INTERVAL";
    out.lines.push_back(
        "M9_CAMERA_FRESH_REDUCED case=" + c.id +
        " category=" + c.category + " profile=" +
        c.profile_name + " frames=120 full_case_frames=240"
        " reduced=true reduced_reason=\"" +
        in.reduced_reason + "\"");
    out.lines.push_back(
        "M9_CAMERA_FRESH_REDUCED_WINDOW measured_worst_"
        "window_bps=" +
        std::to_string(in.obs.measured_worst_window_bps) +
        " window_cap_bps=" + std::to_string(window_cap) +
        " window_verdict=" +
        (within ? "MEASURED_WITHIN_CAP"
                : "MEASURED_OVER_CAP") +
        " guarantees_window_cap=false"
        " measured_psnr_db=" +
        fmt_fixed(in.obs.measured_psnr_db, 2) +
        " psnr_verdict=" + psnr_verdict +
        " measured_avg_bps=" +
        std::to_string(in.obs.measured_avg_bps) +
        " held=" + bool_name(out.held));
  }
  out.guarantees_window_cap = false;
  out.legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  out.legacy_held = false;
  out.legacy_retained = true;
  const double ratio = in.complexity_mean > 0.0
                           ? in.complexity_peak /
                                 in.complexity_mean
                           : 0.0;
  out.lines.push_back(
      "M9_CAMERA_FRESH_RERENDER case=camera_motion_tight"
      " category=camera_motion profile=tight_2p5m frames=" +
      std::to_string(in.obs.frames) +
      " size=640x360 fresh_per_frame_rerender=true"
      " derived_frames=false reduced_frames=" +
      bool_name(out.reduced_frames) + " renderer=\"" +
      in.renderer_label + "\" complexity_mean=" +
      fmt_fixed(in.complexity_mean, 4) +
      " complexity_peak=" + fmt_fixed(in.complexity_peak, 4) +
      " complexity_min=" + fmt_fixed(in.complexity_min, 4) +
      " complexity_pairs=" +
      std::to_string(in.complexity_pairs) +
      " peak_mean_ratio=" + fmt_fixed(ratio, 4));
  out.lines.push_back(
      "M9_CAMERA_FRESH_RERENDER_VERDICT measured_worst_"
      "window_bps=" +
      std::to_string(in.obs.measured_worst_window_bps) +
      " window_cap_bps=" + std::to_string(window_cap) +
      " window_margin_bps=" +
      std::to_string(window_cap -
                     in.obs.measured_worst_window_bps) +
      " measured_psnr_db=" +
      fmt_fixed(in.obs.measured_psnr_db, 2) +
      " psnr_verdict=" + psnr_verdict +
      " measured_avg_bps=" +
      std::to_string(in.obs.measured_avg_bps) +
      " held=" + bool_name(out.held) +
      " guarantees_window_cap=false"
      " legacy_failure_window_bps=3031632"
      " legacy_held=false legacy_retained=true"
      " hardware_encode=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED");
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.camera.hash);
  h = hash_str(h, label);
  h = hash_str(h, in.renderer_label);
  h = hash_double_milli(h, in.complexity_mean);
  h = hash_double_milli(h, in.complexity_peak);
  h = hash_double_milli(h, in.complexity_min);
  h = hash_mix(h, static_cast<std::uint64_t>(in.obs.frames));
  h = hash_mix(h, out.reduced_frames ? 1u : 2u);
  h = hash_mix(h, out.held ? 3u : 4u);
  h = hash_mix(h, 5u);  // guarantees_window_cap=false
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// SVG batch multi-document tamper localization.
struct AvOffsetSvgBatchTamperLocalizationConfig {
  // Document id whose file gets one byte flipped
  // (same size) between the clean and restored
  // verifications. The index is never touched.
  std::string tamper_id;
  AvOffsetSvgBatchConfig export_cfg;
  AvOffsetSvgBatchVerifyConfig verify_cfg;
};

// One document audited against its batch index entry
// while the tamper is in place.
struct AvOffsetSvgBatchDocumentAudit {
  std::string id;
  std::string file_name;
  std::string path;  // output_dir / file_name
  std::int64_t index_position = -1;
  std::uint64_t expected_hash = 0;  // index entry claim
  std::uint64_t actual_hash = 0;    // FNV-1a of disk bytes
  std::int64_t expected_bytes = 0;
  std::int64_t actual_bytes = 0;
  bool matches = false;
};

struct AvOffsetSvgBatchTamperLocalizationSequence {
  std::string error;  // "" when the whole sequence held
  AvOffsetSvgBatchExport exported;
  AvOffsetSvgBatchVerification clean;
  // The named refusal the tampered batch produced
  // (HASH_MISMATCH:<tamper_id> on success).
  std::string tamper_error;
  // Per-document audit taken while tampered, index
  // order: exactly the localized document mismatches.
  std::vector<AvOffsetSvgBatchDocumentAudit> audit;
  std::vector<std::string> mismatched_ids;
  std::string localized_id;
  std::string localized_file;
  std::string localized_path;
  std::int64_t localized_index_position = -1;
  AvOffsetSvgBatchVerification restored;
  // Completed stage names, in order: export,
  // verify_clean, document_tamper, verify_refused,
  // localized, document_restore, verify_restored.
  std::vector<std::string> stages;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Full localization recovery sequence over one output
// directory. Export targets must not pre-exist
// (advance22 rule); on a sequence refusal after
// export the exported files stay in place for
// inspection, with the tampered document restored to
// the exact exported bytes before returning whenever
// it was touched.
inline AvOffsetSvgBatchTamperLocalizationSequence
run_av_offset_svg_batch_tamper_localization_sequence(
    const std::vector<AvOffsetSvgBatchItem>& items,
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchTamperLocalizationConfig& cfg) {
  using namespace advance17_detail;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchTamperLocalizationSequence out;
  out.localized_id = cfg.tamper_id;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    return out;
  };
  const std::string prefix = "M10_SVG_BATCH_LOCALIZE_";
  if (items.size() < 2)
    return refuse(prefix + "MULTI_DOCUMENT_REQUIRED:documents=" +
                  std::to_string(items.size()) +
                  ":minimum=2");
  // Tamper target resolved before any write, so an
  // unknown id leaves the directory untouched.
  const AvOffsetSvgBatchItem* victim = nullptr;
  std::string known;
  for (const AvOffsetSvgBatchItem& item : items) {
    if (!known.empty()) known += ",";
    known += item.id;
    if (item.id == cfg.tamper_id) victim = &item;
  }
  if (victim == nullptr)
    return refuse(prefix + "TAMPER_ID_UNKNOWN:" +
                  cfg.tamper_id + ":known=" + known);
  out.localized_file = victim->file_name;
  out.localized_path =
      (output_dir / victim->file_name).string();
  if (cfg.export_cfg.index_file_name !=
      cfg.verify_cfg.index_file_name)
    return refuse(prefix + "INDEX_NAME_MISMATCH:export=" +
                  cfg.export_cfg.index_file_name +
                  ":verify=" +
                  cfg.verify_cfg.index_file_name);

  out.exported =
      export_av_offset_svg_batch(items, output_dir,
                                 cfg.export_cfg);
  if (!out.exported.ok())
    return refuse(prefix + "EXPORT_REFUSED:" +
                  out.exported.error);
  out.stages.push_back("export");
  for (std::size_t i = 0; i < out.exported.entries.size();
       ++i)
    if (out.exported.entries[i].id == cfg.tamper_id)
      out.localized_index_position =
          static_cast<std::int64_t>(i);
  if (out.localized_index_position < 0)
    return refuse(prefix + "TAMPER_NOT_IN_INDEX:" +
                  cfg.tamper_id);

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
  out.stages.push_back("verify_clean");

  // Tamper one byte of the named document (same
  // size); the index and every other document stay
  // byte-exact.
  const fs::path victim_path = output_dir / victim->file_name;
  std::string original;
  if (!advance23_detail::read_file_bytes(victim_path,
                                         original)
           .empty() ||
      original.empty())
    return refuse(prefix + "TAMPER_READ_FAILED:" +
                  victim->file_name);
  std::string tampered = original;
  const std::size_t at = tampered.size() / 2;
  tampered[at] = tampered[at] == '0' ? '1' : '0';
  if (tampered == original ||
      tampered.size() != original.size())
    return refuse(prefix + "TAMPER_NO_CHANGE:" +
                  victim->file_name);
  if (!advance22_detail::write_file_bytes(victim_path,
                                          tampered))
    return refuse(prefix + "TAMPER_WRITE_FAILED:" +
                  victim->file_name);
  out.stages.push_back("document_tamper");

  const AvOffsetSvgBatchVerification tamper =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  out.tamper_error = tamper.error;

  // Audit every document against its index entry
  // while the tamper is in place, then restore the
  // exact exported bytes before any verdict.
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
      audit_error = prefix + "AUDIT_READ_FAILED:" + e.id +
                    ":path=" + a.path;
      break;
    }
    a.actual_bytes = static_cast<std::int64_t>(disk.size());
    a.actual_hash = advance20_detail::fnv1a(disk);
    a.matches = a.actual_hash == a.expected_hash &&
                a.actual_bytes == a.expected_bytes;
    if (!a.matches) out.mismatched_ids.push_back(a.id);
    out.audit.push_back(std::move(a));
  }
  const bool restored_write =
      advance22_detail::write_file_bytes(victim_path,
                                         original);
  if (!restored_write)
    return refuse(prefix + "RESTORE_WRITE_FAILED:" +
                  victim->file_name);
  out.stages.push_back("document_restore");
  if (!audit_error.empty()) return refuse(audit_error);
  if (tamper.ok())
    return refuse(prefix + "TAMPER_VERIFIED_CLEAN:" +
                  cfg.tamper_id);
  const std::string expected_refusal =
      "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:" + cfg.tamper_id;
  if (tamper.error.rfind(expected_refusal, 0) != 0)
    return refuse(prefix +
                  "TAMPER_WRONG_REFUSAL:expected=" +
                  expected_refusal + ":actual=" + tamper.error);
  if (!tamper.lines.empty() || !tamper.documents.empty())
    return refuse(prefix + "TAMPER_REFUSAL_NOT_EMPTY:" +
                  cfg.tamper_id);
  // verify_refused / localized are recorded after
  // document_restore in wall-clock order; the stage
  // list is re-ordered to the logical sequence.
  out.stages.insert(out.stages.end() - 1, "verify_refused");
  if (out.mismatched_ids.size() != 1 ||
      out.mismatched_ids.front() != cfg.tamper_id) {
    std::string got;
    for (const std::string& id : out.mismatched_ids) {
      if (!got.empty()) got += ",";
      got += id;
    }
    return refuse(prefix + "LOCALIZATION_MISMATCH:expected=" +
                  cfg.tamper_id + ":mismatched=" +
                  (got.empty() ? std::string("none") : got));
  }
  out.stages.insert(out.stages.end() - 1, "localized");

  std::string restored_disk;
  if (!advance23_detail::read_file_bytes(victim_path,
                                         restored_disk)
           .empty() ||
      restored_disk != original)
    return refuse(prefix + "RESTORE_BYTES_MISMATCH:" +
                  victim->file_name);
  out.restored =
      verify_av_offset_svg_batch(output_dir, cfg.verify_cfg);
  if (!out.restored.ok())
    return refuse(prefix + "RESTORED_VERIFY_REFUSED:" +
                  out.restored.error);
  if (out.restored.hash != out.clean.hash ||
      out.restored.total_bytes != out.clean.total_bytes)
    return refuse(prefix + "RESTORED_HASH_DRIFT:clean=" +
                  advance21_detail::hex64(out.clean.hash) +
                  ":restored=" +
                  advance21_detail::hex64(out.restored.hash));
  out.stages.push_back("verify_restored");

  std::string stage_list;
  for (const std::string& s : out.stages) {
    if (!stage_list.empty()) stage_list += ",";
    stage_list += s;
  }
  out.lines.push_back(
      "M10_SVG_BATCH_LOCALIZE_EXPORT documents=" +
      std::to_string(out.exported.entries.size()) +
      " total_bytes=" +
      std::to_string(out.exported.total_bytes) + " index=" +
      cfg.export_cfg.index_file_name + " index_bytes=" +
      std::to_string(out.exported.index_json.size()));
  out.lines.push_back(
      "M10_SVG_BATCH_LOCALIZE_VERIFY_CLEAN documents=" +
      std::to_string(out.clean.documents.size()) +
      " total_bytes=" + std::to_string(out.clean.total_bytes) +
      " verify_hash=" +
      advance21_detail::hex64(out.clean.hash) +
      " entries_match_export=true");
  out.lines.push_back(
      "M10_SVG_BATCH_LOCALIZE_TAMPER_REFUSED id=" +
      cfg.tamper_id + " file=" + out.localized_file +
      " path=" + out.localized_path + " index_position=" +
      std::to_string(out.localized_index_position) +
      " error=\"" + out.tamper_error + "\"");
  for (const AvOffsetSvgBatchDocumentAudit& a : out.audit)
    out.lines.push_back(
        "M10_SVG_BATCH_LOCALIZE_AUDIT id=" + a.id +
        " file=" + a.file_name + " path=" + a.path +
        " index_position=" +
        std::to_string(a.index_position) +
        " match=" +
        advance20_detail::bool_name(a.matches) +
        " expected_hash=" +
        advance21_detail::hex64(a.expected_hash) +
        " actual_hash=" +
        advance21_detail::hex64(a.actual_hash) +
        " expected_bytes=" + std::to_string(a.expected_bytes) +
        " actual_bytes=" + std::to_string(a.actual_bytes));
  out.lines.push_back(
      "M10_SVG_BATCH_LOCALIZE_RESTORED id=" + cfg.tamper_id +
      " file=" + out.localized_file + " verify_hash=" +
      advance21_detail::hex64(out.restored.hash) +
      " hash_matches_clean=true bytes_match_export=true");
  out.lines.push_back(
      "M10_SVG_BATCH_LOCALIZE documents=" +
      std::to_string(out.clean.documents.size()) +
      " localized_id=" + out.localized_id +
      " localized_file=" + out.localized_file +
      " localized_path=" + out.localized_path +
      " localized_index_position=" +
      std::to_string(out.localized_index_position) +
      " mismatched=1 unaffected=" +
      std::to_string(out.clean.documents.size() - 1) +
      " stages=" + stage_list +
      " peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED");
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
  h = hash_str(h, stage_list);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Enter-expand + poll-heal-prune snapshot sequence.
struct AiclPanelEnterPollSnapshotStep {
  std::string label;  // unique, e.g. "enter-expanded"
  AiclPanelExpandedCursorText snapshot;
  // Toggle events that produced this step (poll apply
  // / Enter results): a disappearing expansion must
  // be named here by ENTER_TOGGLE_PRUNED:<id> or
  // ENTER_COLLAPSE:<id>.
  std::vector<std::string> events;
  std::vector<std::string> expected_expanded_ids;
  bool check_focus = false;
  std::string expected_focused_id;
  std::vector<std::string> expected_text_needles;
  std::vector<std::string> forbidden_text_needles;
};

struct AiclPanelEnterPollSnapshotSequence {
  std::string error;  // "" when the sequence asserted
  std::int64_t step_count = 0;
  std::vector<std::int64_t> expanded_counts;
  std::vector<std::uint64_t> snapshot_hashes;
  // Expanded ids pruned by a poll heal somewhere in
  // the sequence, in prune order, deduplicated.
  std::vector<std::string> pruned_ids;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  bool a3_online_authorized = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Assert one recorded break -> Enter expand -> fix ->
// poll prune snapshot sequence. Shape: at least three
// steps, first unexpanded, some step expanded, last
// healed back to zero expansions; every disappearance
// named by its prune/collapse event.
inline AiclPanelEnterPollSnapshotSequence
verify_aicl_panel_enter_poll_snapshot_sequence(
    const std::vector<AiclPanelEnterPollSnapshotStep>&
        steps) {
  using namespace advance17_detail;
  AiclPanelEnterPollSnapshotSequence out;
  out.step_count = static_cast<std::int64_t>(steps.size());
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    return out;
  };
  const std::string prefix = "AICL_PANEL_ENTER_POLL_SEQUENCE_";
  if (steps.size() < 3)
    return refuse(prefix + "TOO_SHORT:steps=" +
                  std::to_string(steps.size()) +
                  ":minimum=3(healthy,expanded,healed)");
  if (!steps.front().expected_expanded_ids.empty())
    return refuse(prefix + "FIRST_STEP_EXPANDED:label=" +
                  steps.front().label + ":expanded=" +
                  std::to_string(
                      steps.front()
                          .expected_expanded_ids.size()));
  if (!steps.back().expected_expanded_ids.empty())
    return refuse(prefix + "LAST_STEP_NOT_HEALED:label=" +
                  steps.back().label + ":expanded=" +
                  std::to_string(
                      steps.back().expected_expanded_ids.size()));
  bool any_expanded = false;
  for (const AiclPanelEnterPollSnapshotStep& s : steps)
    if (!s.expected_expanded_ids.empty()) any_expanded = true;
  if (!any_expanded)
    return refuse(prefix + "NEVER_EXPANDED:steps=" +
                  std::to_string(steps.size()));

  std::set<std::string> labels;
  std::vector<std::string> prev_expanded;
  for (std::size_t i = 0; i < steps.size(); ++i) {
    const AiclPanelEnterPollSnapshotStep& s = steps[i];
    const std::string at = ":step=" + std::to_string(i) +
                           ":label=" + s.label;
    if (s.label.empty() ||
        advance22_detail::has_control_char(s.label))
      return refuse(prefix + "LABEL_INVALID:step=" +
                    std::to_string(i));
    if (!labels.insert(s.label).second)
      return refuse(prefix + "LABEL_DUPLICATE" + at);
    const AiclPanelExpandedCursorText& snap = s.snapshot;
    if (!snap.ok())
      return refuse(prefix + "SNAPSHOT_REFUSED" + at +
                    ":error=" + snap.error);
    if (snap.ai_policy_widened)
      return refuse(prefix + "AI_POLICY_WIDENED" + at);
    if (snap.text.empty() || snap.text.back() != '\n')
      return refuse(prefix + "SNAPSHOT_TEXT_SHAPE" + at);
    if (snap.hash != advance20_detail::fnv1a(snap.text))
      return refuse(prefix + "SNAPSHOT_HASH_MISMATCH" + at +
                    ":declared=" +
                    advance21_detail::hex64(snap.hash) +
                    ":recomputed=" +
                    advance21_detail::hex64(
                        advance20_detail::fnv1a(snap.text)));
    // Uniform fixed width, line count exact.
    std::vector<std::string> text_lines;
    std::size_t pos = 0;
    while (pos < snap.text.size()) {
      const std::size_t nl = snap.text.find('\n', pos);
      if (nl == std::string::npos) break;
      text_lines.push_back(snap.text.substr(pos, nl - pos));
      pos = nl + 1;
    }
    if (snap.line_count !=
        static_cast<std::int64_t>(text_lines.size()))
      return refuse(prefix + "SNAPSHOT_LINE_COUNT" + at +
                    ":declared=" +
                    std::to_string(snap.line_count) +
                    ":actual=" +
                    std::to_string(text_lines.size()));
    for (std::size_t li = 0; li < text_lines.size(); ++li) {
      if (text_lines[li].size() != text_lines.front().size() ||
          advance22_detail::has_control_char(text_lines[li]))
        return refuse(prefix + "SNAPSHOT_LINE_WIDTH" + at +
                      ":line=" + std::to_string(li) +
                      ":width=" +
                      std::to_string(text_lines[li].size()) +
                      ":expected=" +
                      std::to_string(
                          text_lines.front().size()));
    }
    if (snap.expanded_count !=
        static_cast<std::int64_t>(
            s.expected_expanded_ids.size()))
      return refuse(prefix + "EXPANDED_COUNT" + at +
                    ":snapshot=" +
                    std::to_string(snap.expanded_count) +
                    ":expected=" +
                    std::to_string(
                        s.expected_expanded_ids.size()));
    std::set<std::string> expected_set;
    for (const std::string& id : s.expected_expanded_ids) {
      if (!expected_set.insert(id).second)
        return refuse(prefix + "EXPECTED_EXPANDED_DUPLICATE" +
                      at + ":id=" + id);
      if (snap.text.find("ERROR DETAIL id=" + id) ==
          std::string::npos)
        return refuse(prefix + "EXPANDED_BLOCK_MISSING" + at +
                      ":id=" + id);
    }
    if (s.check_focus && snap.focused_id != s.expected_focused_id)
      return refuse(prefix + "FOCUS" + at + ":snapshot=" +
                    snap.focused_id + ":expected=" +
                    s.expected_focused_id);
    for (const std::string& needle :
         s.expected_text_needles)
      if (snap.text.find(needle) == std::string::npos)
        return refuse(prefix + "TEXT_NEEDLE_MISSING" + at +
                      ":needle=\"" + needle + "\"");
    for (const std::string& needle :
         s.forbidden_text_needles)
      if (snap.text.find(needle) != std::string::npos)
        return refuse(prefix + "TEXT_NEEDLE_FORBIDDEN" + at +
                      ":needle=\"" + needle + "\"");
    // Every expansion that vanished since the previous
    // step must be named by this step's events.
    for (const std::string& id : prev_expanded) {
      if (expected_set.count(id) != 0) continue;
      const std::string prune = "ENTER_TOGGLE_PRUNED:" + id;
      const std::string collapse = "ENTER_COLLAPSE:" + id;
      bool named = false;
      bool pruned = false;
      for (const std::string& e : s.events) {
        if (e.rfind(prune, 0) == 0) {
          named = true;
          pruned = true;
        }
        if (e.rfind(collapse, 0) == 0) named = true;
      }
      if (!named)
        return refuse(prefix + "EXPANSION_VANISHED_UNNAMED" +
                      at + ":id=" + id +
                      ":need event " + prune + " or " +
                      collapse);
      if (pruned &&
          std::find(out.pruned_ids.begin(),
                    out.pruned_ids.end(),
                    id) == out.pruned_ids.end())
        out.pruned_ids.push_back(id);
    }
    prev_expanded = s.expected_expanded_ids;
    out.expanded_counts.push_back(snap.expanded_count);
    out.snapshot_hashes.push_back(snap.hash);
    std::string expanded_list;
    for (const std::string& id : s.expected_expanded_ids) {
      if (!expanded_list.empty()) expanded_list += ",";
      expanded_list += id;
    }
    out.lines.push_back(
        "AICL_PANEL_ENTER_POLL_STEP step=" +
        std::to_string(i) + " label=" + s.label +
        " expanded=" + std::to_string(snap.expanded_count) +
        " expanded_ids=" +
        (expanded_list.empty() ? std::string("none")
                               : expanded_list) +
        " focus=" +
        (snap.focused_id.empty() ? std::string("none")
                                 : snap.focused_id) +
        " snapshot_hash=" +
        advance21_detail::hex64(snap.hash) +
        " ai_policy_widened=false");
  }
  if (out.pruned_ids.empty())
    return refuse(prefix +
                  "NO_POLL_PRUNE:sequence ends healed but "
                  "no ENTER_TOGGLE_PRUNED event named the "
                  "healing (Enter collapse alone is not "
                  "the poll-heal path)");
  std::string pruned_list;
  for (const std::string& id : out.pruned_ids) {
    if (!pruned_list.empty()) pruned_list += ",";
    pruned_list += id;
  }
  out.lines.push_back(
      "AICL_PANEL_ENTER_POLL_SEQUENCE steps=" +
      std::to_string(steps.size()) +
      " pruned_ids=" + pruned_list +
      " final_expanded=0 ai_policy_widened=false"
      " a3_online_authorized=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  std::uint64_t h = kHashSeed;
  for (std::size_t i = 0; i < steps.size(); ++i) {
    h = hash_str(h, steps[i].label);
    h = hash_mix(h, out.snapshot_hashes[i]);
  }
  for (const std::string& id : out.pruned_ids)
    h = hash_str(h, id);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// Verdict+progress+determinism three-section report.
struct ImportBatchVerdictProgressDeterminismReportConfig {
  // Must equal the merged snapshot's line width; a
  // disagreement refuses instead of truncating.
  int width = 100;
  // Progress events per run snapshot; -1 = final.
  std::int64_t snapshot_event_count = -1;
};

struct ImportBatchVerdictProgressDeterminismReport {
  std::string error;  // "" when the report rendered
  ImportBatchVerdictProgressConsoleText console;
  std::string text;  // empty on refusal, never partial
  std::int64_t line_count = 0;
  int width = 0;
  std::int64_t run_count = 0;
  std::vector<int> worker_counts;
  std::vector<std::uint64_t> canonical_hashes;
  std::uint64_t canonical_hash = 0;  // first run's
  bool hashes_equal = false;
  bool deterministic = false;
  bool snapshot_partial = false;
  // Asserted 0 at every layer; the footer line of
  // text carries formal_assets_present=0 verbatim.
  int formal_assets_present = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;  // FNV-1a over report text
  bool ok() const { return error.empty(); }
};

namespace advance26_detail {
inline std::vector<std::string> split_fixed_lines(
    const std::string& text) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < text.size()) {
    const std::size_t nl = text.find('\n', pos);
    if (nl == std::string::npos) break;
    out.push_back(text.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}
}  // namespace advance26_detail

// Render one advance24 merged snapshot plus its
// worker counts as the three-section report. The
// advance25 console gate runs first (formal count at
// every layer, merged line widths); the report body
// is then assembled from the merged parts verbatim.
inline ImportBatchVerdictProgressDeterminismReport
render_import_batch_verdict_progress_determinism_report(
    const ImportBatchVerdictProgressMerged& merged,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressDeterminismReportConfig&
        cfg = {}) {
  using namespace advance17_detail;
  using advance19_detail::fit_width;
  using advance20_detail::bool_name;
  ImportBatchVerdictProgressDeterminismReport out;
  out.width = cfg.width;
  out.worker_counts = worker_counts;
  out.run_count = static_cast<std::int64_t>(
      merged.progress_snapshots.size());
  out.deterministic = merged.deterministic;
  out.snapshot_partial = merged.snapshot_partial;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    out.lines.clear();
    out.canonical_hashes.clear();
    return out;
  };
  const std::string prefix =
      "IMPORT_BATCH_VERDICT_PROGRESS_DETERMINISM_REPORT_";
  ImportBatchVerdictProgressConsoleConfig console_cfg;
  console_cfg.width = cfg.width;
  out.console = render_import_batch_verdict_progress_console(
      merged, console_cfg);
  if (!out.console.ok())
    return refuse(prefix + "CONSOLE_REFUSED:" +
                  out.console.error);
  const ImportBatchWorkerDeterminism& verdict =
      merged.verdict_render.verdict;
  if (worker_counts.size() !=
          merged.progress_snapshots.size() ||
      worker_counts.size() != verdict.summaries.size() ||
      worker_counts != verdict.worker_counts)
    return refuse(prefix + "WORKER_SHAPE_MISMATCH:given=" +
                  std::to_string(worker_counts.size()) +
                  ":progress_runs=" +
                  std::to_string(
                      merged.progress_snapshots.size()) +
                  ":verdict_summaries=" +
                  std::to_string(verdict.summaries.size()));
  if (worker_counts.empty())
    return refuse(prefix + "NO_RUNS");
  for (std::size_t i = 0; i < verdict.summaries.size();
       ++i) {
    const ImportBatchCanonicalSummary& s =
        verdict.summaries[i];
    if (!s.ok())
      return refuse(prefix + "SUMMARY_REFUSED:index=" +
                    std::to_string(i) + ":workers=" +
                    std::to_string(worker_counts[i]) + ":" +
                    s.error);
    if (s.formal_assets_present != 0)
      return refuse(prefix + "FORMAL_ASSETS_PRESENT:summary_"
                             "index=" +
                    std::to_string(i) + ":workers=" +
                    std::to_string(worker_counts[i]) + "=" +
                    std::to_string(s.formal_assets_present) +
                    ":expected=0");
    out.canonical_hashes.push_back(s.canonical_hash);
  }
  out.canonical_hash = out.canonical_hashes.front();
  std::int64_t first_diff = -1;
  for (std::size_t i = 1; i < out.canonical_hashes.size();
       ++i)
    if (out.canonical_hashes[i] != out.canonical_hash) {
      first_diff = static_cast<std::int64_t>(i);
      break;
    }
  out.hashes_equal = first_diff < 0;
  // The determinism flag must agree with the hash
  // table this report prints (terminal-table equality
  // is the verdict's own advance22 console check,
  // already run inside the merged render).
  if (out.deterministic && !out.hashes_equal)
    return refuse(prefix +
                  "DETERMINISM_INCONSISTENT:deterministic="
                  "true but canonical hashes differ at "
                  "index=" +
                  std::to_string(first_diff));

  const std::size_t width = static_cast<std::size_t>(cfg.width);
  std::string workers_list;
  for (std::size_t i = 0; i < worker_counts.size(); ++i) {
    if (i > 0) workers_list += ",";
    workers_list += std::to_string(worker_counts[i]);
  }
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "M11 VERDICT+PROGRESS+DETERMINISM REPORT runs=" +
          std::to_string(out.run_count) +
          " workers=" + workers_list +
          " deterministic=" + bool_name(out.deterministic) +
          " width=" + std::to_string(cfg.width),
      width));
  lines.push_back(std::string(width, '='));
  lines.push_back(fit_width(
      "[1/3 VERDICT] canonical summary verdict console"
      " (verbatim)",
      width));
  for (const std::string& line :
       advance26_detail::split_fixed_lines(
           merged.verdict_render.console.text))
    lines.push_back(line);
  lines.push_back(std::string(width, '='));
  lines.push_back(fit_width(
      "[2/3 PROGRESS] per-run progress snapshots"
      " live_order=true (excluded from verdict)",
      width));
  for (std::size_t i = 0;
       i < merged.progress_snapshots.size(); ++i) {
    const ImportBatchProgressPrefixText& snap =
        merged.progress_snapshots[i];
    lines.push_back(fit_width(
        "RUN " + std::to_string(i) + " workers=" +
            std::to_string(worker_counts[i]) +
            " PROGRESS events=" +
            std::to_string(snap.event_count) + "/" +
            std::to_string(snap.total_event_count) +
            " partial=" + bool_name(snap.partial) +
            " formal_assets_present=0 live_order=true",
        width));
    lines.push_back(std::string(width, '-'));
    for (const std::string& line :
         advance26_detail::split_fixed_lines(snap.text))
      lines.push_back(line);
  }
  lines.push_back(std::string(width, '='));
  lines.push_back(fit_width(
      "[3/3 DETERMINISM] per-worker canonical hashes"
      " (live order excluded)",
      width));
  for (std::size_t i = 0; i < verdict.summaries.size();
       ++i) {
    const ImportBatchCanonicalSummary& s =
        verdict.summaries[i];
    lines.push_back(fit_width(
        "workers=" + std::to_string(worker_counts[i]) +
            " canonical_hash=" +
            advance21_detail::hex64(s.canonical_hash) +
            " done=" + std::to_string(s.done) +
            " failed=" + std::to_string(s.failed),
        width));
    lines.push_back(fit_width(
        "  cancelled=" + std::to_string(s.cancelled) +
            " timeout=" + std::to_string(s.timeout) +
            " formal_assets_present=0",
        width));
  }
  lines.push_back(fit_width(
      std::string("hashes_equal=") +
          bool_name(out.hashes_equal) +
          " deterministic=" + bool_name(out.deterministic) +
          " canonical_hash=" +
          advance21_detail::hex64(out.canonical_hash) +
          (first_diff >= 0
               ? " first_diff_index=" +
                     std::to_string(first_diff) +
                     " first_diff_workers=" +
                     std::to_string(worker_counts[static_cast<
                         std::size_t>(first_diff)])
               : std::string(" first_diff=none")),
      width));
  lines.push_back(std::string(width, '='));
  // Footer: last line, formal count verbatim.
  lines.push_back(fit_width(
      std::string("formal_assets_present=0 deterministic=") +
          bool_name(out.deterministic) +
          " hashes_equal=" + bool_name(out.hashes_equal) +
          " live_order_excluded_from_verdict=true",
      width));
  for (const std::string& line : lines) {
    if (static_cast<int>(line.size()) != cfg.width ||
        advance22_detail::has_control_char(line))
      return refuse(prefix + "REPORT_LINE_SHAPE:width=" +
                    std::to_string(line.size()) +
                    ":expected=" + std::to_string(cfg.width));
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.formal_assets_present = 0;
  out.hash = advance20_detail::fnv1a(out.text);
  out.lines.push_back(
      "M11_VERDICT_PROGRESS_DETERMINISM_REPORT runs=" +
      std::to_string(out.run_count) + " workers=" +
      workers_list + " deterministic=" +
      bool_name(out.deterministic) + " hashes_equal=" +
      bool_name(out.hashes_equal) + " canonical_hash=" +
      advance21_detail::hex64(out.canonical_hash) +
      " width=" + std::to_string(cfg.width) +
      " report_lines=" + std::to_string(out.line_count) +
      " console_hash=" +
      advance21_detail::hex64(out.console.hash) +
      " report_hash=" + advance21_detail::hex64(out.hash) +
      " formal_assets_present=0");
  return out;
}

// Reports overload: advance24 merge first (its formal
// gate refuses nonzero reports), then the report
// rendering above.
inline ImportBatchVerdictProgressDeterminismReport
render_import_batch_verdict_progress_determinism_report(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchVerdictProgressDeterminismReportConfig&
        cfg = {},
    const ImportBatchCanonicalConfig& canonical_cfg = {}) {
  ImportBatchVerdictProgressMergedConfig merged_cfg;
  merged_cfg.width = cfg.width;
  merged_cfg.snapshot_event_count = cfg.snapshot_event_count;
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(
          reports, worker_counts, merged_cfg, canonical_cfg);
  if (!merged.ok()) {
    ImportBatchVerdictProgressDeterminismReport out;
    out.width = cfg.width;
    out.worker_counts = worker_counts;
    out.error =
        "IMPORT_BATCH_VERDICT_PROGRESS_DETERMINISM_REPORT_"
        "MERGED_REFUSED:" +
        merged.error;
    return out;
  }
  return render_import_batch_verdict_progress_determinism_report(
      merged, worker_counts, cfg);
}

}  // namespace wf::milestone
