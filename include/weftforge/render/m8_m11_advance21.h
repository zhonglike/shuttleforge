// Shuttleforge M8-M11 advance, twenty-first cut
// (2026-12-26, based on advance20). Data-layer pieces
// only:
//
//  M9+: peak-anchor same-frames re-encode verdict --
//      verify_peak_anchor_reencode() packages the
//      advance20 peak-anchored recommendation with one
//      caller-measured encode observation of the SAME
//      frames and refuses by name when the peak rule
//      did not actually fall back tight_2p5m ->
//      default_2m (a low-peak or already-default
//      recommendation cannot masquerade as a peak-
//      anchor re-verification), when the frame-source
//      label is empty/blank/overlong/control-char, or
//      when the recommendation/observation refuses.
//      The advance19 legacy failure (mean-only auto
//      chose tight_2p5m, worst sliding-1s window
//      3031632bps > 3000000 cap, held=false) is carried
//      on every result and line as retained, never
//      erased. No encode runs in this layer: the
//      observation is measured by the caller (tools/
//      m9_peak_anchor_reencode_demo.cpp recommend /
//      verify modes + ffmpeg strict VBV 2M/2.4M/600k,
//      evidence docs/reports/
//      m8-m11-advance21-20261225/
//      m9_peak_anchor_reencode_summary.txt). Hardware
//      encode / real GPU NOT_VERIFIED.
//
//  M10+: full-film multi-track SVG + peak annotation
//      wired together --
//      build_full_film_multitrack_peak_annotated_svg()
//      runs the advance19 full-film builder (65 s
//      document shape: dissolve bands + hard-cut
//      markers + legend over the advance16 offset
//      document) and the advance20 peak-annotation
//      layer over the same downsampled series, then
//      cross-checks that the annotated document is
//      exactly the advance19 document with the
//      annotation layer injected before </svg>
//      (M10_FULLFILM_PEAK_BASE_MISMATCH otherwise).
//      Illegal label prefixes and every full-film /
//      multi-track refusal are named refusals with no
//      partial document. tools/
//      m10_svg_peak_annotated_fullfilm_demo.cpp writes
//      the annotated full-film SVG; XML well-
//      formedness is proven externally (python3
//      xml.etree ElementTree parse). Pure file output,
//      not a web runtime; real vsync / GPU / audio
//      device NOT_VERIFIED.
//
//  AICL+: keyboard-navigation panel text cursor --
//      render_aicl_panel_cursor_text() renders the
//      advance20 keyboard-nav focus/selection state
//      as a fixed-width text snapshot: '>' marks the
//      focused row, '*' the selected row, every line
//      exactly the configured width, header/footer
//      naming focus/selected/focus_index. The nav
//      overload refuses an unseeded nav and rows that
//      do not match the nav's committed order; empty
//      panel, duplicate/empty row id, control
//      characters, unknown focus/selection and an
//      invalid width are named refusals with no text.
//      Pure data, no GUI window, nothing executed; the
//      A3 online channel still needs owner
//      authorization, not done; nothing here widens
//      AiPolicy (ai_policy_widened=false on every
//      result).
//
//  M11+: multi-worker batch determinism summary --
//      summarize_import_batch_canonical() reduces an
//      advance18 progress report to its schedule-order
//      terminal outcome per item (kind + detail),
//      terminal kind counts and formal count, hashed
//      canonically with live-event interleaving
//      (QUEUED/STARTED/PROGRESS order and counts)
//      deliberately excluded: completion order under
//      several workers is timing, the summary is not.
//      verify_import_batch_worker_determinism()
//      compares runs at several worker counts (the
//      demo/test use 1/2/4, serial first) against the
//      serial canonical hash + terminal table; a
//      mismatch is a named verdict line
//      (deterministic=false), shape problems are
//      named refusals. Failure isolation is visible
//      in the terminal table: a corrupt/exception
//      item is FAILED, its neighbours stay DONE, at
//      every worker count. formal_assets_present must
//      be 0 under the default config (toy fixtures,
//      never formal). tools/
//      m11_batch_worker_determinism_demo.cpp runs the
//      real toy batch at workers=1/2/4 end to end.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance20.h"

namespace wf::milestone {

namespace advance21_detail {
inline std::string hex64(std::uint64_t v) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(v));
  return buf;
}
// Shared named label validation (frame-source label).
inline std::string label_error(const std::string& label,
                               const char* prefix,
                               std::size_t max_bytes) {
  if (label.empty()) return std::string(prefix) + "_EMPTY";
  bool blank = true;
  for (std::size_t i = 0; i < label.size(); ++i) {
    const unsigned char c =
        static_cast<unsigned char>(label[i]);
    if (c < 0x20 || c == 0x7f)
      return std::string(prefix) + "_CONTROL_CHAR:" +
             std::to_string(i);
    if (c != ' ' && c != '\t') blank = false;
  }
  if (blank) return std::string(prefix) + "_BLANK";
  if (label.size() > max_bytes)
    return std::string(prefix) + "_TOO_LONG:" +
           std::to_string(label.size()) +
           ":max=" + std::to_string(max_bytes);
  return "";
}
}  // namespace advance21_detail

// ============================ M9+ ===========================
// Peak-anchor same-frames re-encode verdict.
inline constexpr std::size_t
    kPeakAnchorReencodeFrameSourceMaxBytes = 128;

struct PeakAnchorReencodeVerification {
  std::string error;  // "" when the verdict was computed
  VbvPeakAnchoredRecommendation recommendation;
  AutoEncodeVerification verification;
  std::string frame_source_label;
  // Legacy red record, retained on every result.
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_retained = true;
  bool recommendation_held = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Verify one measured re-encode of the same frames the
// peak rule judged. Only a genuine peak fallback
// (base tight_2p5m -> default_2m forced by the
// peak/mean ratio) counts as a peak-anchor
// re-verification; anything else refuses by name so
// the legacy 3031632bps failure is never "re-verified"
// by an unrelated encode. This layer runs no encode.
inline PeakAnchorReencodeVerification
verify_peak_anchor_reencode(
    const VbvProfileRecommendInput& in,
    const AutoEncodeObservation& obs,
    const std::string& frame_source_label) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  PeakAnchorReencodeVerification out;
  out.frame_source_label = frame_source_label;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.recommendation_held = false;
    return out;
  };
  const std::string label_err = advance21_detail::label_error(
      frame_source_label,
      "M9_PEAK_ANCHOR_REENCODE_FRAME_SOURCE",
      kPeakAnchorReencodeFrameSourceMaxBytes);
  if (!label_err.empty()) return refuse(label_err);

  out.recommendation =
      recommend_vbv_profile_peak_anchored(in);
  if (!out.recommendation.ok())
    return refuse(
        "M9_PEAK_ANCHOR_REENCODE_RECOMMENDATION_REFUSED:" +
        out.recommendation.error);
  if (!out.recommendation.peak_fallback_applied)
    return refuse(
        "M9_PEAK_ANCHOR_REENCODE_NO_FALLBACK:reason=" +
        out.recommendation.reason + ":base_profile=" +
        out.recommendation.base_profile_name +
        ":profile=" +
        out.recommendation.recommendation.profile_name +
        ":high_peak=" +
        bool_name(out.recommendation.high_peak));

  out.verification = verify_peak_anchored_auto_encode(
      out.recommendation, obs);
  if (!out.verification.ok())
    return refuse(
        "M9_PEAK_ANCHOR_REENCODE_OBSERVATION_REFUSED:" +
        out.verification.error);
  out.recommendation_held =
      out.verification.recommendation_held;

  out.lines = out.recommendation.lines;
  out.lines.insert(out.lines.end(),
                   out.verification.lines.begin(),
                   out.verification.lines.end());
  const VbvProfileEntry& entry =
      out.recommendation.recommendation.entry;
  out.lines.push_back(
      "M9_PEAK_ANCHOR_REENCODE profile=" +
      out.verification.profile_name + " base_profile=" +
      out.recommendation.base_profile_name +
      " frame_source=\"" + frame_source_label + "\"" +
      " frames=" + std::to_string(obs.frames) + " size=" +
      std::to_string(obs.width) + "x" +
      std::to_string(obs.height) +
      " bitrate=" +
      std::to_string(entry.profile.bitrate_bps) +
      " maxrate=" +
      std::to_string(entry.profile.maxrate_bps) +
      " bufsize=" +
      std::to_string(entry.profile.bufsize_bits) +
      " measured_worst_window_bps=" +
      std::to_string(
          out.verification.measured_worst_window_bps) +
      " window_cap_bps=" +
      std::to_string(out.verification.window_cap_bps) +
      " window_within_cap=" +
      bool_name(out.verification.window_within_cap) +
      " measured_psnr_db=" +
      fmt_fixed(out.verification.measured_psnr_db, 2) +
      " psnr_verdict=" + out.verification.psnr_verdict +
      " measured_avg_bps=" +
      std::to_string(out.verification.measured_avg_bps) +
      " recommendation_held=" +
      bool_name(out.recommendation_held) +
      " legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_retained=true");

  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.recommendation.hash);
  h = hash_mix(h, out.verification.hash);
  h = hash_str(h, frame_source_label);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.legacy_failure_window_bps));
  h = hash_mix(h, out.recommendation_held ? 1u : 2u);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Full-film multi-track SVG + peak annotation, wired.
struct FullFilmMultitrackPeakAnnotatedSvg {
  std::string error;  // "" when svg is a full document
  // Advance19 full-film result. On refusal its
  // svg_result.svg is cleared: no document leaks
  // through a refused result.
  FullFilmMultitrackSvg film;
  AvOffsetSvgPeakAnnotated annotated;
  std::uint64_t hash = 0;  // film hash + annotated hash
  bool ok() const { return error.empty(); }
};

inline FullFilmMultitrackPeakAnnotatedSvg
build_full_film_multitrack_peak_annotated_svg(
    const DissolveDocument& doc,
    const FullFilmAlignConfig& cfg, int target_points,
    const AvOffsetSvgConfig& base_cfg,
    const std::string& label_prefix = "peak") {
  using namespace advance17_detail;
  FullFilmMultitrackPeakAnnotatedSvg out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.film.svg_result.svg.clear();
    out.annotated.error = error;
    out.annotated.svg.clear();
    return out;
  };

  out.film = build_full_film_multitrack_svg(
      doc, cfg, target_points, base_cfg);
  if (!out.film.ok()) return refuse(out.film.error);

  // Rebuild the same downsampled series the advance19
  // builder drew from, so the annotation layer marks
  // the identical buckets.
  const FullFilmOffsetSeries series =
      build_full_film_offset_series(doc, cfg);
  if (!series.ok()) return refuse(series.error);
  const AvOffsetSeriesViz viz =
      downsample_av_offset_series(series.samples,
                                  target_points);
  if (!viz.ok()) return refuse(viz.error);

  AvOffsetSvgMultiTrackConfig mt;
  mt.base = base_cfg;
  mt.dissolve_spans = out.film.dissolve_spans;
  mt.cut_points = out.film.cut_points;
  mt.dissolve_legend = "dissolve span";
  mt.cut_legend = "hard cut";
  out.annotated =
      av_offset_series_svg_multitrack_peak_annotated(
          viz, mt, label_prefix);
  if (!out.annotated.ok())
    return refuse(out.annotated.error);

  // Wiring cross-check: annotated == advance19 document
  // with exactly the peak-annotation layer injected
  // before the closing tag. Anything else means the
  // two builders diverged and the demo would show a
  // different film than the summary describes.
  const std::string& base_svg = out.film.svg_result.svg;
  const std::string& ann_svg = out.annotated.svg;
  const std::string close = "</svg>\n";
  const bool base_shape =
      base_svg.size() >= close.size() &&
      base_svg.compare(base_svg.size() - close.size(),
                       close.size(), close) == 0;
  const std::string base_body =
      base_shape
          ? base_svg.substr(0, base_svg.size() - close.size())
          : std::string();
  if (!base_shape || ann_svg.size() <= base_svg.size() ||
      ann_svg.compare(0, base_body.size(), base_body) != 0 ||
      ann_svg.compare(ann_svg.size() - close.size(),
                      close.size(), close) != 0 ||
      ann_svg.find("id=\"peak-annotation\"") ==
          std::string::npos)
    return refuse("M10_FULLFILM_PEAK_BASE_MISMATCH");

  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.film.hash);
  h = hash_mix(h, out.annotated.hash);
  h = hash_str(h, out.annotated.label);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Keyboard-navigation panel text cursor snapshot.
inline constexpr int kAiclPanelCursorMinWidth = 48;
inline constexpr int kAiclPanelCursorMaxWidth = 200;
inline constexpr const char* kAiclPanelCursorAiPolicyNote =
    "A3 online channel not authorized; panel cursor "
    "text is pure data over the widget tree and does "
    "not widen AiPolicy";

struct AiclPanelCursorTextConfig {
  int width = 80;  // every line exactly this wide
};

struct AiclPanelCursorText {
  std::string error;  // "" when text is a full snapshot
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  std::int64_t row_count = 0;
  std::int64_t focus_index = -1;     // -1 = no focus
  std::int64_t selected_index = -1;  // -1 = no selection
  std::string focused_id;            // "" = none
  std::string selected_id;           // "" = none
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  std::uint64_t hash = 0;  // FNV-1a over text bytes
  bool ok() const { return error.empty(); }
};

// Fixed-width snapshot. Row layout (width W):
//   [> or space][* or space] space id(20) space
//   status(14) space class(6) space tail(W-46)
// where tail is "title detail" plus " !error" when the
// row carries a named error, truncated with "..." by
// the advance19 fit_width rule. Header names rows /
// selected / focus / focus_index; footer repeats
// focus/selected and ai_policy_widened=false.
inline AiclPanelCursorText render_aicl_panel_cursor_text(
    const std::vector<AiclPanelRow>& rows,
    const std::string& selected_id,
    const std::string& focused_id,
    const AiclPanelCursorTextConfig& cfg = {}) {
  using advance19_detail::fit_width;
  AiclPanelCursorText out;
  out.row_count = static_cast<std::int64_t>(rows.size());
  out.focused_id = focused_id;
  out.selected_id = selected_id;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    return out;
  };
  if (cfg.width < kAiclPanelCursorMinWidth ||
      cfg.width > kAiclPanelCursorMaxWidth)
    return refuse(
        "AICL_PANEL_CURSOR_WIDTH_INVALID:" +
        std::to_string(cfg.width) + ":valid=" +
        std::to_string(kAiclPanelCursorMinWidth) + ".." +
        std::to_string(kAiclPanelCursorMaxWidth));
  if (rows.empty())
    return refuse("AICL_PANEL_CURSOR_EMPTY_PANEL");

  std::set<std::string> ids;
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const AiclPanelRow& r = rows[i];
    if (r.id.empty())
      return refuse("AICL_PANEL_CURSOR_ROW_ID_EMPTY:" +
                    std::to_string(i));
    if (!ids.insert(r.id).second)
      return refuse("AICL_PANEL_CURSOR_DUPLICATE_ID:" + r.id);
    const std::pair<const char*, const std::string*> fields[] = {
        {"id", &r.id},       {"status", &r.status},
        {"title", &r.title}, {"detail", &r.detail},
        {"error", &r.error}};
    for (const auto& [field, value] : fields)
      for (std::size_t k = 0; k < value->size(); ++k) {
        const unsigned char c =
            static_cast<unsigned char>((*value)[k]);
        if (c < 0x20 || c == 0x7f)
          return refuse(
              "AICL_PANEL_CURSOR_CONTROL_CHAR:" + r.id +
              ":" + field + ":" + std::to_string(k));
      }
    if (r.id == focused_id)
      out.focus_index = static_cast<std::int64_t>(i);
    if (r.id == selected_id)
      out.selected_index = static_cast<std::int64_t>(i);
  }
  if (!focused_id.empty() && out.focus_index < 0)
    return refuse("AICL_PANEL_CURSOR_FOCUS_UNKNOWN:" +
                  focused_id);
  if (!selected_id.empty() && out.selected_index < 0)
    return refuse("AICL_PANEL_CURSOR_SELECTED_UNKNOWN:" +
                  selected_id);

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::size_t tail_width = width - 46;
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "AICL PANEL rows=" + std::to_string(rows.size()) +
          " selected=" +
          (selected_id.empty() ? "none" : selected_id) +
          " focus=" +
          (focused_id.empty() ? "none" : focused_id) +
          " focus_index=" + std::to_string(out.focus_index),
      width));
  lines.push_back(std::string(width, '-'));
  lines.push_back(fit_width(
      "   " + fit_width("ID", 20) + " " +
          fit_width("STATUS", 14) + " " +
          fit_width("CLASS", 6) + " TITLE/DETAIL/ERROR",
      width));
  for (const AiclPanelRow& r : rows) {
    std::string tail = r.title;
    if (!r.detail.empty()) tail += " " + r.detail;
    if (!r.error.empty()) tail += " !" + r.error;
    std::string line;
    line.push_back(r.id == focused_id ? '>' : ' ');
    line.push_back(r.id == selected_id ? '*' : ' ');
    line.push_back(' ');
    line += fit_width(r.id, 20);
    line.push_back(' ');
    line += fit_width(r.status, 14);
    line.push_back(' ');
    line += fit_width(aicl_panel_status_class_name(
                          r.status_class),
                      6);
    line.push_back(' ');
    line += fit_width(tail, tail_width);
    lines.push_back(line);
  }
  lines.push_back(std::string(width, '-'));
  lines.push_back(fit_width(
      "focus=" +
          (focused_id.empty() ? "none" : focused_id) +
          " selected=" +
          (selected_id.empty() ? "none" : selected_id) +
          " ai_policy_widened=false",
      width));

  for (const std::string& line : lines) {
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.hash = advance20_detail::fnv1a(out.text);
  return out;
}

// Nav overload: the snapshot of the advance20 keyboard
// nav's committed state. Rows must be the exact rows
// the nav was seeded/applied with (same ids, same
// order); anything else refuses by name instead of
// rendering a cursor over a different panel.
inline AiclPanelCursorText render_aicl_panel_cursor_text(
    const AiclWidgetKeyboardNav& nav,
    const std::vector<AiclPanelRow>& rows,
    const AiclPanelCursorTextConfig& cfg = {}) {
  if (!nav.seeded()) {
    AiclPanelCursorText out;
    out.error = "AICL_PANEL_CURSOR_NOT_SEEDED";
    out.focused_id = nav.focused_id();
    out.selected_id = nav.selected_id();
    return out;
  }
  const std::vector<std::string>& order = nav.order();
  bool mismatch = order.size() != rows.size();
  for (std::size_t i = 0; !mismatch && i < rows.size(); ++i)
    mismatch = order[i] != rows[i].id;
  if (mismatch) {
    AiclPanelCursorText out;
    out.error =
        "AICL_PANEL_CURSOR_ROWS_ORDER_MISMATCH:nav_rows=" +
        std::to_string(order.size()) +
        ":given_rows=" + std::to_string(rows.size());
    out.focused_id = nav.focused_id();
    out.selected_id = nav.selected_id();
    return out;
  }
  return render_aicl_panel_cursor_text(
      rows, nav.selected_id(), nav.focused_id(), cfg);
}

// ============================ M11+ ==========================
// Multi-worker batch canonical summary + determinism.
struct ImportBatchCanonicalConfig {
  bool expect_formal_assets_zero = true;
};

struct ImportBatchCanonicalSummary {
  std::string error;  // "" when the summary is computed
  // Schedule-order terminal outcome per item.
  std::vector<std::pair<std::string, std::string>>
      terminal_by_item;
  std::vector<std::pair<std::string, std::string>>
      terminal_detail_by_item;
  std::int64_t done = 0;
  std::int64_t failed = 0;
  std::int64_t cancelled = 0;
  std::int64_t timeout = 0;
  int formal_assets_present = 0;
  // Advance18 report hash (includes live kind counts).
  std::uint64_t report_summary_hash = 0;
  // Canonical hash: terminal table + terminal counts +
  // formal count only; live-event interleaving and
  // worker count excluded by construction.
  std::uint64_t canonical_hash = 0;
  std::vector<std::string> lines;  // empty on refusal
  bool ok() const { return error.empty(); }
};

inline ImportBatchCanonicalSummary
summarize_import_batch_canonical(
    const ImportBatchProgressReport& report,
    const ImportBatchCanonicalConfig& cfg = {}) {
  using namespace advance17_detail;
  ImportBatchCanonicalSummary out;
  out.formal_assets_present = report.formal_assets_present;
  out.report_summary_hash = report.summary_hash;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.terminal_by_item.clear();
    out.terminal_detail_by_item.clear();
    return out;
  };
  if (!report.ok())
    return refuse("IMPORT_BATCH_CANONICAL_BATCH_REFUSED:" +
                  report.error);
  if (!report.stream_validation_error.empty())
    return refuse("IMPORT_BATCH_CANONICAL_STREAM_INVALID:" +
                  report.stream_validation_error);
  if (cfg.expect_formal_assets_zero &&
      report.formal_assets_present != 0)
    return refuse(
        "IMPORT_BATCH_CANONICAL_FORMAL_ASSETS_PRESENT:" +
        std::to_string(report.formal_assets_present) +
        ":expected=0");
  if (report.terminal_by_item.empty())
    return refuse("IMPORT_BATCH_CANONICAL_EMPTY");

  std::map<std::string, std::string> detail_by_id;
  for (const ImportBatchProgressEvent& e : report.events) {
    if (!import_batch_progress_is_terminal(e.kind)) continue;
    if (!detail_by_id.emplace(e.item_id, e.detail).second)
      return refuse(
          "IMPORT_BATCH_CANONICAL_DUPLICATE_TERMINAL:" +
          e.item_id);
  }

  std::set<std::string> seen;
  for (const auto& [id, kind] : report.terminal_by_item) {
    if (!seen.insert(id).second)
      return refuse("IMPORT_BATCH_CANONICAL_DUPLICATE_ITEM:" +
                    id);
    if (kind == "DONE")
      ++out.done;
    else if (kind == "FAILED")
      ++out.failed;
    else if (kind == "CANCELLED")
      ++out.cancelled;
    else if (kind == "TIMEOUT")
      ++out.timeout;
    else
      return refuse("IMPORT_BATCH_CANONICAL_KIND_INVALID:" +
                    id + ":" + kind);
    const auto it = detail_by_id.find(id);
    if (it == detail_by_id.end())
      return refuse(
          "IMPORT_BATCH_CANONICAL_TERMINAL_DETAIL_MISSING:" +
          id);
    out.terminal_by_item.emplace_back(id, kind);
    out.terminal_detail_by_item.emplace_back(id, it->second);
  }

  std::uint64_t h = kHashSeed;
  for (std::size_t i = 0; i < out.terminal_by_item.size();
       ++i) {
    h = hash_str(h, out.terminal_by_item[i].first);
    h = hash_str(h, out.terminal_by_item[i].second);
    h = hash_str(h, out.terminal_detail_by_item[i].second);
  }
  h = hash_mix(h, static_cast<std::uint64_t>(out.done));
  h = hash_mix(h, static_cast<std::uint64_t>(out.failed));
  h = hash_mix(h, static_cast<std::uint64_t>(out.cancelled));
  h = hash_mix(h, static_cast<std::uint64_t>(out.timeout));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.formal_assets_present));
  out.canonical_hash = h;

  out.lines.push_back(
      "M11_BATCH_CANONICAL items=" +
      std::to_string(out.terminal_by_item.size()) +
      " done=" + std::to_string(out.done) +
      " failed=" + std::to_string(out.failed) +
      " cancelled=" + std::to_string(out.cancelled) +
      " timeout=" + std::to_string(out.timeout) +
      " formal_assets_present=" +
      std::to_string(out.formal_assets_present) +
      " canonical_hash=" +
      advance21_detail::hex64(out.canonical_hash) +
      " report_summary_hash=" +
      advance21_detail::hex64(out.report_summary_hash) +
      " live_event_order_excluded=true");
  for (std::size_t i = 0; i < out.terminal_by_item.size();
       ++i)
    out.lines.push_back(
        "M11_BATCH_CANONICAL_ITEM id=" +
        out.terminal_by_item[i].first +
        " terminal=" + out.terminal_by_item[i].second +
        " detail=" + out.terminal_detail_by_item[i].second);
  return out;
}

struct ImportBatchWorkerDeterminism {
  std::string error;  // "" when the verdict was computed
  std::vector<int> worker_counts;
  std::vector<ImportBatchCanonicalSummary> summaries;
  // Canonical hash of the first (serial) run.
  std::uint64_t canonical_hash = 0;
  // Every run's canonical hash + terminal table equals
  // the first run's. A mismatch is a verdict, not a
  // refusal: ok() stays true, deterministic=false and
  // the lines name the first differing run.
  bool deterministic = false;
  int formal_assets_present = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline ImportBatchWorkerDeterminism
verify_import_batch_worker_determinism(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchCanonicalConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  ImportBatchWorkerDeterminism out;
  out.worker_counts = worker_counts;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.summaries.clear();
    out.deterministic = false;
    return out;
  };
  if (reports.empty())
    return refuse("IMPORT_BATCH_DETERMINISM_NO_RUNS");
  if (reports.size() != worker_counts.size())
    return refuse(
        "IMPORT_BATCH_DETERMINISM_SIZE_MISMATCH:reports=" +
        std::to_string(reports.size()) +
        ":workers=" + std::to_string(worker_counts.size()));
  std::set<int> seen_workers;
  for (const int w : worker_counts) {
    if (w < 1 || w > kImportBatchThreadedMaxWorkers)
      return refuse(
          "IMPORT_BATCH_DETERMINISM_WORKERS_INVALID:" +
          std::to_string(w) + ":valid=1.." +
          std::to_string(kImportBatchThreadedMaxWorkers));
    if (!seen_workers.insert(w).second)
      return refuse(
          "IMPORT_BATCH_DETERMINISM_DUPLICATE_WORKERS:" +
          std::to_string(w));
  }

  for (std::size_t i = 0; i < reports.size(); ++i) {
    ImportBatchCanonicalSummary summary =
        summarize_import_batch_canonical(reports[i], cfg);
    if (!summary.ok())
      return refuse(
          "IMPORT_BATCH_DETERMINISM_RUN_REFUSED:index=" +
          std::to_string(i) + ":workers=" +
          std::to_string(worker_counts[i]) + ":" +
          summary.error);
    out.lines.push_back(
        "M11_BATCH_DETERMINISM_RUN index=" +
        std::to_string(i) + " workers=" +
        std::to_string(worker_counts[i]) +
        " canonical_hash=" +
        advance21_detail::hex64(summary.canonical_hash) +
        " report_summary_hash=" +
        advance21_detail::hex64(summary.report_summary_hash) +
        " done=" + std::to_string(summary.done) +
        " failed=" + std::to_string(summary.failed) +
        " formal_assets_present=" +
        std::to_string(summary.formal_assets_present));
    out.summaries.push_back(std::move(summary));
  }

  out.canonical_hash = out.summaries.front().canonical_hash;
  out.formal_assets_present =
      out.summaries.front().formal_assets_present;
  out.deterministic = true;
  std::int64_t first_diff = -1;
  for (std::size_t i = 1; i < out.summaries.size(); ++i) {
    const ImportBatchCanonicalSummary& s = out.summaries[i];
    if (s.canonical_hash != out.canonical_hash ||
        s.terminal_by_item !=
            out.summaries.front().terminal_by_item ||
        s.terminal_detail_by_item !=
            out.summaries.front().terminal_detail_by_item) {
      out.deterministic = false;
      first_diff = static_cast<std::int64_t>(i);
      break;
    }
  }
  std::string workers_list;
  for (std::size_t i = 0; i < worker_counts.size(); ++i) {
    if (i > 0) workers_list += ",";
    workers_list += std::to_string(worker_counts[i]);
  }
  out.lines.push_back(
      "M11_BATCH_DETERMINISM workers=" + workers_list +
      " deterministic=" + bool_name(out.deterministic) +
      " canonical_hash=" +
      advance21_detail::hex64(out.canonical_hash) +
      " formal_assets_present=" +
      std::to_string(out.formal_assets_present) +
      (first_diff >= 0
           ? " first_diff_index=" +
                 std::to_string(first_diff) +
                 " first_diff_workers=" +
                 std::to_string(
                     worker_counts[static_cast<std::size_t>(
                         first_diff)])
           : std::string()));

  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.canonical_hash);
  h = hash_mix(h, out.deterministic ? 1u : 2u);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
