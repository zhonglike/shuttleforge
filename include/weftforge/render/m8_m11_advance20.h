// Shuttleforge M8-M11 advance, twentieth cut
// (2026-12-26, based on advance19). Data-layer pieces
// only:
//
//  M9+: peak-anchored encode-profile recommendation --
//      recommend_vbv_profile_peak_anchored() wraps the
//      advance17 recommend_vbv_profile() with the
//      complexity peak/mean ratio the advance17 rule
//      ignored. A burst ratio above the disclosed
//      threshold (3.0) forces require_window_guarantee
//      on, so under the 3.0Mbps cap a high-peak content
//      falls back from tight_2p5m (VBV bound 3.36Mbps,
//      guarantees_window_cap=false) to default_2m
//      (bound 3.0Mbps, guaranteed), with a named reason
//      spelling out ratio/threshold/flags. This is the
//      advance19 blind spot made a rule: v17 pan-crop
//      frames measured mean 6.167 / peak 29.718
//      (ratio 4.82), auto chose tight_2p5m and the real
//      encode's worst sliding-1s window was 3031632bps
//      > 3000000 cap, recommendation_held=false; the
//      same frames under require-guarantee fell back
//      to default_2m, window 2669072bps, PSNR 44.37dB,
//      held=true (docs/reports/
//      m8-m11-advance19-20261225/
//      m9_auto_encode_verify_evidence.txt). That legacy
//      failure is retained below as a named constant +
//      note, never erased or rewritten as a pass. The
//      threshold is a disclosed guard heuristic between
//      the low-peak anchors (ratio ~1-1.5) and the v17
//      burst (4.82), not a measured guarantee; it only
//      ever tightens the guarantee requirement, never
//      loosens a caller's. Low-peak content still
//      recommends tight_2p5m exactly as advance17 did.
//      No encode runs in this layer: verification
//      consumes a caller-supplied observation (measured
//      elsewhere or explicitly dry). Hardware encode /
//      real GPU NOT_VERIFIED.
//
//  M10+: offset SVG peak annotation --
//      av_offset_series_svg_peak_annotated() renders
//      the advance16 offset document plus a peak-
//      annotation layer over the largest-|peak| bucket
//      (ring + leader + "peak <value>ms @ <t>s" label,
//      bucket window in the <title>);
//      av_offset_series_svg_multitrack_peak_annotated()
//      puts the same layer over the advance18
//      multi-track document (dissolve bands + cut
//      markers + legend), so the full-film SVG demo
//      path gains the annotation without losing its
//      tracks. Labels are XML-escaped; an empty/blank/
//      overlong/control-character label prefix and
//      every base/multi-track refusal are named
//      refusals producing no partial document. Pure
//      file output, not a web runtime; real vsync /
//      GPU / audio device NOT_VERIFIED.
//
//  AICL+: widget-tree keyboard navigation model --
//      AiclWidgetKeyboardNav wraps the advance19
//      AiclWidgetSelectionFocus with named keys:
//      ArrowUp/ArrowDown (bounded single-step focus),
//      PageUp/PageDown (page_size steps, clamped to
//      the panel ends, never wrapping), NextError
//      (focus the next row after the current focus
//      whose status class is Error or which carries a
//      named error; no wrap). Boundary moves, an
//      empty panel, no next error, an unknown key name
//      and an invalid page size are named refusals
//      leaving focus/selection/state hash untouched.
//      Navigation moves focus only; selection is the
//      caller's explicit act, unchanged by keys. Pure
//      data, no GUI window, nothing executed; the A3
//      online channel still needs owner authorization,
//      not done; nothing here widens AiPolicy
//      (ai_policy_widened=false on every result).
//
//  M11+: progress console snapshot sequence --
//      render_import_batch_progress_prefix_text()
//      renders the first N events of an advance18
//      progress report in the advance19 fixed-width
//      console layout, footer-marked PARTIAL while
//      N < total (the advance19 renderer rightly
//      refuses incomplete streams; a prefix snapshot
//      is a labelled partial, never presented as the
//      final text), and delegates to the advance19
//      renderer verbatim at N == total.
//      render_import_batch_progress_snapshot_sequence()
//      validates the full stream first, then renders
//      the deterministic checkpoint sequence (queued
//      block, each terminal flush, final). Any
//      refusal empties the whole sequence, never a
//      partial sequence. tools/
//      m11_progress_console_batch_demo.cpp runs a real
//      toy-fixture batch (formal_assets_present == 0)
//      through this sequence end to end.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance19.h"

namespace wf::milestone {

namespace advance20_detail {
inline std::string fmt_fixed(double v, int decimals) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
  return buf;
}
inline const char* bool_name(bool b) {
  return b ? "true" : "false";
}
inline std::uint64_t fnv1a(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  return h;
}
}  // namespace advance20_detail

// ============================ M9+ ===========================
// Peak-anchored recommendation over advance17.
// Disclosed guard threshold: peak/mean strictly above
// this is a burst the mean-only rule cannot see.
inline constexpr double kVbvPeakMeanRatioThreshold = 3.0;
// Legacy red record, retained verbatim (advance19 real
// encode, v17 pan-crop 240f 640x360, mean 6.167 /
// peak 29.718): the mean-only auto rule chose
// tight_2p5m, worst sliding-1s window 3031632bps over
// the 3000000 cap, recommendation_held=false. The
// peak rule below exists because of this row; it does
// not delete or soften it.
inline constexpr std::int64_t
    kVbvPeakAnchorLegacyFailureWindowBps = 3'031'632;
inline constexpr const char* kVbvPeakAnchorLegacyNote =
    "legacy advance19 measured failure retained: v17 "
    "pan-crop complexity mean=6.167 peak=29.718 "
    "mean-only auto chose tight_2p5m, worst window "
    "3031632bps > cap 3000000bps, "
    "guarantees_window_cap=false, "
    "recommendation_held=false; same frames with "
    "require_window_guarantee fell back to default_2m, "
    "window 2669072bps, PSNR 44.37dB, held=true";

struct VbvPeakAnchoredRecommendation {
  std::string error;  // "" when a profile is recommended
  // The final advance17 recommendation (after the
  // peak rule possibly forced the guarantee).
  VbvProfileRecommendation recommendation;
  // Profile the mean-only advance17 rule alone chose
  // ("" on refusal before any recommendation).
  std::string base_profile_name;
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  // peak/mean; 1.0 for flat zero content, +inf when
  // mean == 0 < peak (a pure burst).
  double peak_mean_ratio = 0.0;
  double peak_mean_ratio_threshold =
      kVbvPeakMeanRatioThreshold;
  bool high_peak = false;  // ratio > threshold
  bool caller_require_window_guarantee = false;
  // caller requirement OR high_peak; never loosened.
  bool effective_require_window_guarantee = false;
  // The peak rule itself switched the requirement on
  // (high peak and the caller had not required it).
  bool peak_forced_guarantee = false;
  // Peak forcing changed the outcome tight -> default.
  bool peak_fallback_applied = false;
  // Named rule outcome, e.g.
  // PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_FALLBACK_
  // DEFAULT / PEAK_MEAN_RATIO_WITHIN_ANCHOR.
  std::string reason;
  std::string legacy_failure_note =
      kVbvPeakAnchorLegacyNote;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Recommend with the peak/mean burst rule. Refusals
// propagate verbatim from recommend_vbv_profile()
// (invalid statistics/cap, and no guaranteed profile
// under the cap once the peak rule forces the
// guarantee); the ratio/flags/reason are still filled
// so the refusal is diagnosable, lines stay empty.
inline VbvPeakAnchoredRecommendation
recommend_vbv_profile_peak_anchored(
    const VbvProfileRecommendInput& in) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvPeakAnchoredRecommendation out;
  out.complexity_mean = in.complexity.mean;
  out.complexity_peak = in.complexity.peak;
  out.caller_require_window_guarantee =
      in.require_window_guarantee;
  out.effective_require_window_guarantee =
      in.require_window_guarantee;

  const VbvProfileRecommendation base =
      recommend_vbv_profile(in);
  if (!base.ok()) {
    out.error = base.error;
    out.reason = "PEAK_ANCHORED_BASE_REFUSED";
    return out;
  }
  out.base_profile_name = base.profile_name;

  const double mean = in.complexity.mean;
  const double peak = in.complexity.peak;
  out.peak_mean_ratio =
      mean > 0.0
          ? peak / mean
          : (peak > 0.0
                 ? std::numeric_limits<double>::infinity()
                 : 1.0);
  out.high_peak =
      out.peak_mean_ratio > kVbvPeakMeanRatioThreshold;
  out.effective_require_window_guarantee =
      in.require_window_guarantee || out.high_peak;
  out.peak_forced_guarantee =
      out.high_peak && !in.require_window_guarantee;

  VbvProfileRecommendation final_rec = base;
  if (out.effective_require_window_guarantee !=
      in.require_window_guarantee) {
    VbvProfileRecommendInput forced = in;
    forced.require_window_guarantee = true;
    final_rec = recommend_vbv_profile(forced);
    if (!final_rec.ok()) {
      out.error = final_rec.error;
      out.reason =
          "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_"
          "NO_GUARANTEED_PROFILE";
      return out;
    }
  }
  out.recommendation = final_rec;
  out.peak_fallback_applied =
      out.peak_forced_guarantee &&
      base.profile_name == kVbvProfileTightName &&
      final_rec.profile_name == kVbvProfileDefaultName;

  if (!out.high_peak)
    out.reason = "PEAK_MEAN_RATIO_WITHIN_ANCHOR";
  else if (in.require_window_guarantee)
    out.reason =
        "PEAK_MEAN_RATIO_HIGH_GUARANTEE_ALREADY_REQUIRED";
  else if (out.peak_fallback_applied)
    out.reason =
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_FALLBACK_"
        "DEFAULT";
  else if (final_rec.profile_name == kVbvProfileTightName)
    out.reason =
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_CAP_COVERS_"
        "TIGHT_BOUND";
  else
    out.reason =
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_ALREADY_"
        "DEFAULT";

  out.lines.push_back(
      "M9_PEAK_ANCHORED profile=" + final_rec.profile_name +
      " base_profile=" + base.profile_name +
      " reason=" + out.reason +
      " complexity_mean=" + fmt_fixed(mean, 4) +
      " complexity_peak=" + fmt_fixed(peak, 4) +
      " peak_mean_ratio=" +
      fmt_fixed(out.peak_mean_ratio, 4) +
      " peak_mean_ratio_threshold=" +
      fmt_fixed(kVbvPeakMeanRatioThreshold, 4) +
      " high_peak=" + bool_name(out.high_peak) +
      " caller_require_window_guarantee=" +
      bool_name(in.require_window_guarantee) +
      " effective_require_window_guarantee=" +
      bool_name(out.effective_require_window_guarantee) +
      " peak_forced_guarantee=" +
      bool_name(out.peak_forced_guarantee) +
      " peak_fallback_applied=" +
      bool_name(out.peak_fallback_applied) +
      " window_bound=" +
      std::to_string(final_rec.window_bound_bps) +
      " window_cap=" + std::to_string(in.window_cap_bps) +
      " guarantees_window_cap=" +
      bool_name(final_rec.guarantees_window_cap));
  if (out.high_peak)
    out.lines.push_back(
        "M9_PEAK_ANCHOR_LEGACY legacy_failure_window_bps=" +
        std::to_string(
            kVbvPeakAnchorLegacyFailureWindowBps) +
        " retained_not_erased=true note=\"" +
        out.legacy_failure_note + "\"");

  std::uint64_t h = kHashSeed;
  h = hash_mix(h, final_rec.hash);
  h = hash_str(h, base.profile_name);
  h = hash_double_milli(
      h, std::isfinite(out.peak_mean_ratio)
             ? out.peak_mean_ratio
             : 1'000'000.0);
  h = hash_mix(h, out.high_peak ? 1u : 2u);
  h = hash_mix(
      h, out.effective_require_window_guarantee ? 3u : 4u);
  h = hash_mix(h, out.peak_fallback_applied ? 5u : 6u);
  h = hash_str(h, out.reason);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// The peak-anchored recommendation as an advance18
// auto capture-profile resolution, so the advance19
// verifier (and the capture chain log shape) consume
// it unchanged. A refused recommendation resolves to
// a named refusal with no profile/log lines.
inline CaptureProfileModeResult
peak_anchored_capture_resolution(
    const VbvPeakAnchoredRecommendation& rec) {
  CaptureProfileModeResult out;
  out.mode_requested = kCaptureProfileAutoMode;
  out.mode_effective = "auto";
  if (!rec.ok()) {
    out.error = "M9_PEAK_ANCHORED_RESOLUTION_FAILED:" +
                rec.error;
    return out;
  }
  const VbvProfileRecommendation& r = rec.recommendation;
  out.profile_name = r.profile_name;
  out.entry = r.entry;
  out.window_cap_bps = r.window_cap_bps;
  out.window_bound_bps = r.window_bound_bps;
  out.guarantees_window_cap = r.guarantees_window_cap;
  out.has_recommendation = true;
  out.recommendation = r;
  out.log_lines = rec.lines;
  out.hash = rec.hash;
  return out;
}

// Verify one caller-supplied observation against the
// peak-anchored recommendation (advance19 verdicts:
// measured window within/over cap, PSNR interval,
// recommendation_held). This layer runs no encode;
// the observation is measured elsewhere or explicitly
// dry, and the caller labels it as such.
inline AutoEncodeVerification verify_peak_anchored_auto_encode(
    const VbvPeakAnchoredRecommendation& rec,
    const AutoEncodeObservation& obs) {
  if (!rec.ok()) {
    AutoEncodeVerification out;
    out.error = "M9_PEAK_ANCHORED_VERIFY_FAILED:" + rec.error;
    return out;
  }
  return verify_auto_encode_observation(
      peak_anchored_capture_resolution(rec), obs);
}

// ============================ M10+ ==========================
// Offset SVG + largest-|peak| bucket annotation.
inline constexpr std::size_t kAvOffsetSvgPeakLabelMaxBytes =
    64;

struct AvOffsetSvgPeakAnnotatedConfig {
  AvOffsetSvgConfig base;
  // Annotation label prefix, XML-escaped on render;
  // the rendered label is "<prefix> <peak>ms @ <t>s".
  std::string label_prefix = "peak";
};

struct AvOffsetSvgPeakAnnotated {
  std::string error;  // "" when svg is a full document
  std::string svg;    // empty on refusal, never partial
  bool multitrack = false;
  std::int64_t dissolve_span_count = 0;
  std::int64_t cut_point_count = 0;
  std::int64_t clipped_span_count = 0;
  // Largest-|peak| bucket (first on ties, the same
  // bucket the advance16 peak point marks).
  std::int64_t peak_bucket_index = -1;
  double peak_ms = 0.0;
  double peak_bucket_t_start_s = 0.0;
  double peak_bucket_t_end_s = 0.0;
  // Bucket midpoint: the time the label names (the
  // bucket window itself is in the <title>).
  double peak_t_s = 0.0;
  double peak_x_px = 0.0;
  double peak_y_px = 0.0;
  std::string label;  // raw composed label (unescaped)
  std::uint64_t hash = 0;  // FNV-1a over svg bytes
  bool ok() const { return error.empty(); }
};

namespace advance20_detail {
// Named label-prefix validation, shared by both entry
// points and run before any document is rendered.
inline std::string peak_label_prefix_error(
    const std::string& prefix) {
  if (prefix.empty()) return "AV_OFFSET_SVG_PEAK_LABEL_EMPTY";
  bool blank = true;
  for (std::size_t i = 0; i < prefix.size(); ++i) {
    const unsigned char c =
        static_cast<unsigned char>(prefix[i]);
    if (c < 0x20 || c == 0x7f)
      return "AV_OFFSET_SVG_PEAK_LABEL_CONTROL_CHAR:" +
             std::to_string(i);
    if (c != ' ' && c != '\t') blank = false;
  }
  if (blank) return "AV_OFFSET_SVG_PEAK_LABEL_BLANK";
  if (prefix.size() > kAvOffsetSvgPeakLabelMaxBytes)
    return "AV_OFFSET_SVG_PEAK_LABEL_TOO_LONG:" +
           std::to_string(prefix.size()) + ":max=" +
           std::to_string(kAvOffsetSvgPeakLabelMaxBytes);
  return "";
}

// Inject the peak-annotation layer before </svg> of an
// already-rendered offset document. Domains are the
// ones the document was rendered with (fixed layout
// ml=64, mr=16, mt=36, mb=44, as advance16/18).
// `viz` must be a validated, non-empty series (the
// base/multi-track renderers have already refused
// otherwise); a document not ending in </svg> is a
// named refusal with no partial output.
inline AvOffsetSvgPeakAnnotated inject_peak_annotation(
    const std::string& document, const AvOffsetSeriesViz& viz,
    int width, int height, double t_min_s, double t_max_s,
    double y_min_ms, double y_max_ms,
    const std::string& label_prefix) {
  using advance16_detail::px;
  using advance16_detail::xml_escape;
  AvOffsetSvgPeakAnnotated out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.svg.clear();
    return out;
  };
  if (viz.points.empty())
    return refuse("AV_OFFSET_SVG_PEAK_EMPTY");
  const std::string close = "</svg>\n";
  if (document.size() < close.size() ||
      document.compare(document.size() - close.size(),
                       close.size(), close) != 0)
    return refuse("AV_OFFSET_SVG_PEAK_BASE_SHAPE");

  std::size_t peak_idx = 0;
  for (std::size_t i = 1; i < viz.points.size(); ++i)
    if (std::abs(viz.points[i].peak_ms) >
        std::abs(viz.points[peak_idx].peak_ms))
      peak_idx = i;
  const AvOffsetBucket& p = viz.points[peak_idx];
  out.peak_bucket_index =
      static_cast<std::int64_t>(peak_idx);
  out.peak_ms = p.peak_ms;
  out.peak_bucket_t_start_s = p.t_start_s;
  out.peak_bucket_t_end_s = p.t_end_s;
  out.peak_t_s = 0.5 * (p.t_start_s + p.t_end_s);

  const double ml = 64.0, mr = 16.0, mt = 36.0, mb = 44.0;
  const double plot_w = width - ml - mr;
  const double plot_h = height - mt - mb;
  const double x = ml + (out.peak_t_s - t_min_s) /
                            (t_max_s - t_min_s) * plot_w;
  const double y = mt + (y_max_ms - p.peak_ms) /
                            (y_max_ms - y_min_ms) * plot_h;
  out.peak_x_px = x;
  out.peak_y_px = y;

  out.label = label_prefix + " " + fmt_fixed(p.peak_ms, 2) +
              "ms @ " + fmt_fixed(out.peak_t_s, 2) + "s";
  const std::string title =
      label_prefix + " bucket " + fmt_fixed(p.t_start_s, 2) +
      "s.." + fmt_fixed(p.t_end_s, 2) + "s peak " +
      fmt_fixed(p.peak_ms, 2) + "ms";
  // Label sits beside the ring, anchored away from the
  // nearer plot edge, clamped inside the plot vertically.
  const bool anchor_end = x > ml + plot_w - 220.0;
  const double text_x = anchor_end ? x - 10.0 : x + 10.0;
  double text_y = y < mt + 28.0 ? y + 18.0 : y - 12.0;
  text_y = std::clamp(text_y, mt + 12.0, mt + plot_h - 4.0);

  std::string layer;
  layer += "<g id=\"peak-annotation\">\n";
  layer += "<circle class=\"peak-annotation-ring\" cx=\"" +
           px(x) + "\" cy=\"" + px(y) +
           "\" r=\"7\" fill=\"none\" stroke=\"#c0392b\" "
           "stroke-width=\"2\"><title>" +
           xml_escape(title) + "</title></circle>\n";
  layer += "<line class=\"peak-annotation-leader\" x1=\"" +
           px(x) + "\" y1=\"" + px(y) + "\" x2=\"" +
           px(text_x) + "\" y2=\"" + px(text_y - 4.0) +
           "\" stroke=\"#c0392b\" stroke-width=\"1\"/>\n";
  layer += "<text class=\"peak-annotation-label\" x=\"" +
           px(text_x) + "\" y=\"" + px(text_y) +
           "\" text-anchor=\"" +
           (anchor_end ? "end" : "start") +
           "\" font-family=\"sans-serif\" font-size=\"12\" "
           "fill=\"#922b21\">" +
           xml_escape(out.label) + "</text>\n";
  layer += "</g>\n";

  out.svg = document.substr(0, document.size() -
                                    close.size()) +
            layer + close;
  out.hash = fnv1a(out.svg);
  return out;
}

// Y domain exactly as advance16 computes it, for the
// multi-track document (which reports only its x
// domain).
inline void offset_y_domain(const AvOffsetSeriesViz& viz,
                            double& y_lo, double& y_hi) {
  y_lo = std::min(0.0, viz.source_min_ms);
  y_hi = std::max(0.0, viz.source_max_ms);
  for (const AvOffsetBucket& p : viz.points) {
    y_lo = std::min(y_lo, p.min_ms);
    y_hi = std::max(y_hi, p.max_ms);
  }
  if (y_hi - y_lo < 1e-9) {
    y_lo -= 0.5;
    y_hi += 0.5;
  }
  const double pad = 0.05 * (y_hi - y_lo);
  y_lo -= pad;
  y_hi += pad;
}
}  // namespace advance20_detail

// Advance16 offset document + peak annotation. Named
// refusals (no partial document): label prefix
// empty/blank/overlong/control-char, plus every
// advance16 refusal propagated verbatim.
inline AvOffsetSvgPeakAnnotated
av_offset_series_svg_peak_annotated(
    const AvOffsetSeriesViz& viz,
    const AvOffsetSvgPeakAnnotatedConfig& cfg = {}) {
  const std::string label_error =
      advance20_detail::peak_label_prefix_error(
          cfg.label_prefix);
  if (!label_error.empty()) {
    AvOffsetSvgPeakAnnotated out;
    out.error = label_error;
    return out;
  }
  const AvOffsetSvg base =
      av_offset_series_svg(viz, cfg.base);
  if (!base.ok()) {
    AvOffsetSvgPeakAnnotated out;
    out.error = base.error;
    return out;
  }
  return advance20_detail::inject_peak_annotation(
      base.svg, viz, cfg.base.width, cfg.base.height,
      base.t_min_s, base.t_max_s, base.y_min_ms,
      base.y_max_ms, cfg.label_prefix);
}

// Advance18 multi-track document + the same peak
// annotation layer (the full-film SVG demo path).
// Named refusals as above, with every multi-track
// refusal propagated verbatim and no partial document.
inline AvOffsetSvgPeakAnnotated
av_offset_series_svg_multitrack_peak_annotated(
    const AvOffsetSeriesViz& viz,
    const AvOffsetSvgMultiTrackConfig& cfg,
    const std::string& label_prefix = "peak") {
  const std::string label_error =
      advance20_detail::peak_label_prefix_error(label_prefix);
  if (!label_error.empty()) {
    AvOffsetSvgPeakAnnotated out;
    out.multitrack = true;
    out.error = label_error;
    return out;
  }
  const AvOffsetSvgMultiTrack doc =
      av_offset_series_svg_multitrack(viz, cfg);
  if (!doc.ok()) {
    AvOffsetSvgPeakAnnotated out;
    out.multitrack = true;
    out.error = doc.error;
    return out;
  }
  double y_lo = 0.0, y_hi = 0.0;
  advance20_detail::offset_y_domain(viz, y_lo, y_hi);
  AvOffsetSvgPeakAnnotated out =
      advance20_detail::inject_peak_annotation(
          doc.svg, viz, cfg.base.width, cfg.base.height,
          doc.t_min_s, doc.t_max_s, y_lo, y_hi, label_prefix);
  out.multitrack = true;
  out.dissolve_span_count = doc.dissolve_span_count;
  out.cut_point_count = doc.cut_point_count;
  out.clipped_span_count = doc.clipped_span_count;
  return out;
}

// ============================ AICL+ =========================
// Keyboard navigation over the selection/focus model.
inline constexpr const char* kAiclKeyboardNavAiPolicyNote =
    "A3 online channel not authorized; keyboard "
    "navigation is pure data over the widget tree and "
    "does not widen AiPolicy";
inline constexpr std::int64_t kAiclKeyboardNavMaxPageSize =
    1000;

enum class AiclNavKey {
  ArrowUp,
  ArrowDown,
  PageUp,
  PageDown,
  NextError,
};
inline const char* aicl_nav_key_name(AiclNavKey k) {
  switch (k) {
    case AiclNavKey::ArrowUp: return "ArrowUp";
    case AiclNavKey::ArrowDown: return "ArrowDown";
    case AiclNavKey::PageUp: return "PageUp";
    case AiclNavKey::PageDown: return "PageDown";
    case AiclNavKey::NextError: return "NextError";
  }
  return "?";
}

struct AiclNavKeyParse {
  std::string error;  // "" when key is named
  AiclNavKey key = AiclNavKey::ArrowDown;
  bool ok() const { return error.empty(); }
};
inline AiclNavKeyParse aicl_nav_key_from_name(
    const std::string& name) {
  AiclNavKeyParse out;
  if (name == "ArrowUp")
    out.key = AiclNavKey::ArrowUp;
  else if (name == "ArrowDown")
    out.key = AiclNavKey::ArrowDown;
  else if (name == "PageUp")
    out.key = AiclNavKey::PageUp;
  else if (name == "PageDown")
    out.key = AiclNavKey::PageDown;
  else if (name == "NextError")
    out.key = AiclNavKey::NextError;
  else
    out.error = "AICL_KEY_NAV_UNKNOWN_KEY:" + name +
                ":known=ArrowUp,ArrowDown,PageUp,PageDown,"
                "NextError";
  return out;
}

struct AiclKeyboardNavResult {
  std::string error;  // "" when the key applied
  std::string key;    // named key attempted
  std::string focused_before;  // "" = none
  std::string focused_after;   // "" = none
  std::string selected_id;     // never moved by keys
  std::int64_t focus_index = -1;  // after, -1 = none
  std::int64_t row_count = 0;
  std::int64_t page_size = 0;
  // Page keys only: the page step hit the panel end
  // and clamped instead of landing a full page away.
  bool clamped = false;
  std::vector<std::string> events;
  bool matches_full_rebuild = false;
  std::uint64_t state_hash = 0;
  // Always false: navigation is pure data, A3 stays
  // unauthorized, AiPolicy is not widened.
  bool ai_policy_widened = false;
  bool ok() const { return error.empty(); }
};

class AiclWidgetKeyboardNav {
 public:
  // Seed rows/selection/focus/page size. An invalid
  // page size or a refused seed leaves any previous
  // state intact.
  AiclSelectionFocusResult reset(
      const std::vector<AiclPanelRow>& rows,
      const std::string& selected_id = "",
      const std::string& focused_id = "",
      std::int64_t page_size = 10) {
    if (page_size < 1 ||
        page_size > kAiclKeyboardNavMaxPageSize) {
      AiclSelectionFocusResult out;
      out.op = "KEY_NAV_RESET";
      out.error = "AICL_KEY_NAV_PAGE_SIZE_INVALID:" +
                  std::to_string(page_size) + ":valid=1.." +
                  std::to_string(kAiclKeyboardNavMaxPageSize);
      out.selected_id = sf_.selected_id();
      out.focused_id = sf_.focused_id();
      return out;
    }
    AiclSelectionFocusResult seeded =
        sf_.reset(rows, selected_id, focused_id);
    if (seeded.ok()) {
      rows_ = rows;
      page_size_ = page_size;
    }
    return seeded;
  }

  // Consume one poll diff (advance19 survival rules);
  // the tracked rows update only on success, so
  // NextError always reads the committed snapshot.
  AiclSelectionFocusResult apply(
      const AiclPanelPollDiff& diff,
      const std::vector<AiclPanelRow>& next_rows) {
    AiclSelectionFocusResult applied = sf_.apply(diff, next_rows);
    if (applied.ok()) rows_ = next_rows;
    return applied;
  }

  AiclKeyboardNavResult handle_key_name(
      const std::string& name) {
    const AiclNavKeyParse parsed = aicl_nav_key_from_name(name);
    if (!parsed.ok()) {
      AiclKeyboardNavResult out = snapshot(name);
      out.error = parsed.error;
      return out;
    }
    return handle_key(parsed.key);
  }

  // One named key. Focus-only movement, no wrap:
  // ArrowDown/ArrowUp step one row (from no focus they
  // enter at the first/last row, advance19 entry);
  // PageDown/PageUp step page_size rows clamped to
  // the last/first row (from no focus they enter like
  // the arrows); NextError focuses the first error
  // row strictly after the current focus (from no
  // focus, the first error row). Every boundary is a
  // named refusal leaving state untouched.
  AiclKeyboardNavResult handle_key(AiclNavKey key) {
    const std::string name = aicl_nav_key_name(key);
    AiclKeyboardNavResult out = snapshot(name);
    auto refuse = [&out](const std::string& error) {
      out.error = error;
      out.events.clear();
      return out;
    };
    if (!sf_.seeded())
      return refuse("AICL_KEY_NAV_NOT_SEEDED:" + name);
    const std::vector<std::string>& order = sf_.order();
    const std::int64_t n =
        static_cast<std::int64_t>(order.size());
    if (n == 0)
      return refuse("AICL_KEY_NAV_EMPTY_PANEL:" + name);
    const std::int64_t cur = focus_index();

    if (key == AiclNavKey::NextError) {
      std::int64_t errors = 0;
      std::int64_t target = -1;
      for (std::int64_t i = 0; i < n; ++i) {
        if (!is_error_row(rows_[static_cast<std::size_t>(i)]))
          continue;
        ++errors;
        if (target < 0 && i > cur) target = i;
      }
      if (target < 0)
        return refuse(
            "AICL_KEY_NAV_NO_NEXT_ERROR:after=" +
            (cur < 0 ? std::string("none")
                     : order[static_cast<std::size_t>(cur)]) +
            ":errors=" + std::to_string(errors));
      return move_to(out, target,
                     "KEY_NAV_NEXT_ERROR:" +
                         (cur < 0
                              ? std::string("none")
                              : order[static_cast<std::size_t>(
                                    cur)]) +
                         "->" +
                         order[static_cast<std::size_t>(
                             target)]);
    }

    const bool down = key == AiclNavKey::ArrowDown ||
                      key == AiclNavKey::PageDown;
    const bool page = key == AiclNavKey::PageDown ||
                      key == AiclNavKey::PageUp;
    if (cur < 0) {
      const std::int64_t target = down ? 0 : n - 1;
      return move_to(out, target,
                     "KEY_NAV_ENTER:" + name + "->" +
                         order[static_cast<std::size_t>(
                             target)]);
    }
    if (!page) {
      if (down && cur == n - 1)
        return refuse("AICL_KEY_NAV_AT_END:" +
                      order[static_cast<std::size_t>(cur)]);
      if (!down && cur == 0)
        return refuse("AICL_KEY_NAV_AT_START:" +
                      order[static_cast<std::size_t>(cur)]);
      const std::int64_t target = cur + (down ? 1 : -1);
      return move_to(out, target,
                     "KEY_NAV_" +
                         std::string(down ? "DOWN" : "UP") +
                         ":" +
                         order[static_cast<std::size_t>(cur)] +
                         "->" +
                         order[static_cast<std::size_t>(
                             target)]);
    }
    const std::int64_t raw =
        cur + (down ? page_size_ : -page_size_);
    const std::int64_t target =
        std::clamp(raw, std::int64_t{0}, n - 1);
    if (target == cur)
      return refuse(
          std::string("AICL_KEY_NAV_PAGE_AT_") +
          (down ? "END:" : "START:") +
          order[static_cast<std::size_t>(cur)]);
    out.clamped = target != raw;
    return move_to(
        out, target,
        "KEY_NAV_PAGE_" + std::string(down ? "DOWN" : "UP") +
            ":" + order[static_cast<std::size_t>(cur)] +
            "->" + order[static_cast<std::size_t>(target)] +
            ":clamped=" +
            advance20_detail::bool_name(out.clamped));
  }

  bool seeded() const { return sf_.seeded(); }
  const std::string& selected_id() const {
    return sf_.selected_id();
  }
  const std::string& focused_id() const {
    return sf_.focused_id();
  }
  const std::vector<std::string>& order() const {
    return sf_.order();
  }
  const AiclWidgetTree& tree() const { return sf_.tree(); }
  std::int64_t page_size() const { return page_size_; }
  std::uint64_t state_hash() const { return sf_.state_hash(); }

 private:
  static bool is_error_row(const AiclPanelRow& r) {
    return r.status_class == AiclPanelStatusClass::Error ||
           !r.error.empty();
  }
  std::int64_t focus_index() const {
    const std::vector<std::string>& order = sf_.order();
    for (std::size_t i = 0; i < order.size(); ++i)
      if (order[i] == sf_.focused_id())
        return static_cast<std::int64_t>(i);
    return -1;
  }
  AiclKeyboardNavResult snapshot(const std::string& key) const {
    AiclKeyboardNavResult out;
    out.key = key;
    out.focused_before = sf_.focused_id();
    out.focused_after = sf_.focused_id();
    out.selected_id = sf_.selected_id();
    out.focus_index = focus_index();
    out.row_count =
        static_cast<std::int64_t>(sf_.order().size());
    out.page_size = page_size_;
    out.state_hash = sf_.state_hash();
    out.ai_policy_widened = false;
    return out;
  }
  // Commit a focus move through the advance19 model
  // (its rebuild consistency assertion rides along);
  // a refusal there leaves the snapshot fields as the
  // untouched state.
  AiclKeyboardNavResult move_to(AiclKeyboardNavResult out,
                                std::int64_t target,
                                const std::string& event) {
    const std::string id =
        sf_.order()[static_cast<std::size_t>(target)];
    const AiclSelectionFocusResult moved = sf_.focus(id);
    if (!moved.ok()) {
      out.error = moved.error;
      out.events.clear();
      out.focused_after = sf_.focused_id();
      out.focus_index = focus_index();
      out.state_hash = sf_.state_hash();
      return out;
    }
    out.focused_after = sf_.focused_id();
    out.selected_id = sf_.selected_id();
    out.focus_index = target;
    out.matches_full_rebuild = moved.matches_full_rebuild;
    out.state_hash = sf_.state_hash();
    out.events.push_back(event);
    return out;
  }

  AiclWidgetSelectionFocus sf_;
  std::vector<AiclPanelRow> rows_;
  std::int64_t page_size_ = 10;
};

// ============================ M11+ ==========================
// Progress console prefix snapshots + checkpoint
// sequence over the advance19 text renderer.
struct ImportBatchProgressPrefixText {
  std::string error;  // "" when text is a full snapshot
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  std::int64_t event_count = 0;        // events rendered
  std::int64_t total_event_count = 0;  // events in report
  bool partial = false;  // event_count < total_event_count
  int formal_assets_present = 0;
  std::uint64_t hash = 0;  // FNV-1a over text bytes
  bool ok() const { return error.empty(); }
};

// Render the first `event_count` events in the
// advance19 layout. At event_count == total this is
// exactly render_import_batch_progress_text() (full
// stream validation included). Below total the footer
// is PARTIAL-marked and only the prefix shape is
// validated (strictly rising sequence, named kind,
// non-empty item, positive total): a partial snapshot
// of a still-running stream is legitimate console
// output, never a claim the batch finished. Named
// refusals produce no text.
inline ImportBatchProgressPrefixText
render_import_batch_progress_prefix_text(
    const ImportBatchProgressReport& report,
    std::int64_t event_count,
    const ImportBatchProgressTextConfig& cfg = {}) {
  using advance19_detail::fit_width;
  ImportBatchProgressPrefixText out;
  out.formal_assets_present = report.formal_assets_present;
  out.total_event_count =
      static_cast<std::int64_t>(report.events.size());
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.text.clear();
    out.line_count = 0;
    return out;
  };
  if (cfg.width < kImportBatchProgressTextMinWidth ||
      cfg.width > kImportBatchProgressTextMaxWidth)
    return refuse(
        "IMPORT_BATCH_TEXT_WIDTH_INVALID:" +
        std::to_string(cfg.width) + ":valid=" +
        std::to_string(kImportBatchProgressTextMinWidth) +
        ".." +
        std::to_string(kImportBatchProgressTextMaxWidth));
  if (cfg.expect_formal_assets_zero &&
      report.formal_assets_present != 0)
    return refuse(
        "IMPORT_BATCH_TEXT_FORMAL_ASSETS_PRESENT:" +
        std::to_string(report.formal_assets_present) +
        ":expected=0");
  if (report.events.empty())
    return refuse(
        "IMPORT_BATCH_TEXT_NO_EVENTS:" +
        (report.error.empty() ? std::string("empty report")
                              : report.error));
  if (event_count < 1 || event_count > out.total_event_count)
    return refuse(
        "IMPORT_BATCH_PREFIX_EVENT_COUNT_INVALID:" +
        std::to_string(event_count) + ":valid=1.." +
        std::to_string(out.total_event_count));

  if (event_count == out.total_event_count) {
    const ImportBatchProgressText full =
        render_import_batch_progress_text(report, cfg);
    if (!full.ok()) return refuse(full.error);
    out.text = full.text;
    out.line_count = full.line_count;
    out.event_count = full.event_count;
    out.partial = false;
    out.hash = full.hash;
    return out;
  }

  for (std::int64_t i = 0; i < event_count; ++i) {
    const ImportBatchProgressEvent& e =
        report.events[static_cast<std::size_t>(i)];
    const char* bad = nullptr;
    if (e.sequence <= 0 ||
        (i > 0 && e.sequence <=
                      report
                          .events[static_cast<std::size_t>(
                              i - 1)]
                          .sequence))
      bad = "SEQUENCE_NOT_RISING";
    else if (e.item_id.empty())
      bad = "ITEM_ID_EMPTY";
    else if (std::string(import_batch_progress_kind_name(
                 e.kind)) == "?")
      bad = "KIND_INVALID";
    else if (e.total <= 0)
      bad = "TOTAL_NOT_POSITIVE";
    else if (import_batch_progress_is_terminal(e.kind) &&
             (e.completed < 0 || e.completed > e.total))
      bad = "COMPLETED_OUT_OF_RANGE";
    if (bad != nullptr)
      return refuse("IMPORT_BATCH_PREFIX_EVENT_INVALID:" +
                    std::to_string(i) + ":" + bad);
  }

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::size_t detail_width =
      width - (5 + 1 + 20 + 1 + 10 + 1 + 22 + 1);
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "  SEQ " + fit_width("ITEM", 20) + " " +
          fit_width("KIND", 10) + " " +
          fit_width("PROGRESS", 22) + " DETAIL",
      width));
  lines.push_back(std::string(width, '-'));
  std::map<std::string, std::int64_t> kind_counts;
  std::int64_t queued = 0;
  for (std::int64_t i = 0; i < event_count; ++i) {
    const ImportBatchProgressEvent& e =
        report.events[static_cast<std::size_t>(i)];
    ++kind_counts[import_batch_progress_kind_name(e.kind)];
    if (e.kind == ImportBatchProgressKind::Queued) ++queued;
    char seq[32];
    std::snprintf(seq, sizeof(seq), "%5lld",
                  static_cast<long long>(e.sequence));
    std::string progress;
    if (import_batch_progress_is_terminal(e.kind)) {
      const int filled =
          static_cast<int>(e.completed * 8 / e.total);
      char buf[64];
      std::snprintf(
          buf, sizeof(buf), "[%s%s] %2lld/%2lld %3.0f%%",
          std::string(static_cast<std::size_t>(filled), '#')
              .c_str(),
          std::string(static_cast<std::size_t>(8 - filled),
                      '-')
              .c_str(),
          static_cast<long long>(e.completed),
          static_cast<long long>(e.total),
          e.fraction * 100.0);
      progress = buf;
    } else {
      char buf[64];
      std::snprintf(buf, sizeof(buf),
                    "[--------] --/%2lld --%%",
                    static_cast<long long>(e.total));
      progress = buf;
    }
    const std::string detail =
        e.detail.empty() ? "-" : e.detail;
    lines.push_back(fit_width(
        std::string(seq) + " " + fit_width(e.item_id, 20) +
            " " +
            fit_width(
                import_batch_progress_kind_name(e.kind), 10) +
            " " + fit_width(progress, 22) + " " +
            fit_width(detail, detail_width),
        width));
  }
  std::string footer =
      "PARTIAL events=" + std::to_string(event_count) + "/" +
      std::to_string(out.total_event_count) + " TOTAL " +
      std::to_string(queued);
  for (const auto& [kind, count] : kind_counts)
    footer += " " + kind + "=" + std::to_string(count);
  footer += " formal_assets_present=" +
            std::to_string(report.formal_assets_present);
  if (!report.error.empty())
    footer += " batch_error=" + report.error;
  lines.push_back(std::string(width, '-'));
  lines.push_back(fit_width(footer, width));

  for (const std::string& line : lines) {
    out.text += line;
    out.text += '\n';
  }
  out.line_count = static_cast<std::int64_t>(lines.size());
  out.event_count = event_count;
  out.partial = true;
  out.hash = advance20_detail::fnv1a(out.text);
  return out;
}

struct ImportBatchProgressSnapshotSequence {
  std::string error;  // "" when every snapshot rendered
  // Checkpoint snapshots in order; empty on refusal,
  // never a partial sequence.
  std::vector<std::string> snapshots;
  std::vector<std::int64_t> snapshot_event_counts;
  int formal_assets_present = 0;
  std::uint64_t hash = 0;  // over all snapshot bytes
  bool ok() const { return error.empty(); }
};

// Deterministic checkpoint sequence over a completed
// report: after the QUEUED block, after each terminal
// flush, and the final full snapshot (deduplicated).
// The full stream is validated first through the
// advance19 renderer, so an invalid stream refuses
// the whole sequence by name.
inline ImportBatchProgressSnapshotSequence
render_import_batch_progress_snapshot_sequence(
    const ImportBatchProgressReport& report,
    const ImportBatchProgressTextConfig& cfg = {}) {
  ImportBatchProgressSnapshotSequence out;
  out.formal_assets_present = report.formal_assets_present;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.snapshots.clear();
    out.snapshot_event_counts.clear();
    return out;
  };
  const ImportBatchProgressText full =
      render_import_batch_progress_text(report, cfg);
  if (!full.ok()) return refuse(full.error);

  std::vector<std::int64_t> checkpoints;
  std::int64_t queued_end = 0;
  for (std::size_t i = 0; i < report.events.size(); ++i) {
    const ImportBatchProgressEvent& e = report.events[i];
    if (e.kind == ImportBatchProgressKind::Queued)
      queued_end = static_cast<std::int64_t>(i) + 1;
    if (import_batch_progress_is_terminal(e.kind))
      checkpoints.push_back(static_cast<std::int64_t>(i) + 1);
  }
  if (queued_end > 0) checkpoints.push_back(queued_end);
  checkpoints.push_back(
      static_cast<std::int64_t>(report.events.size()));
  std::sort(checkpoints.begin(), checkpoints.end());
  checkpoints.erase(
      std::unique(checkpoints.begin(), checkpoints.end()),
      checkpoints.end());

  std::string joined;
  for (const std::int64_t count : checkpoints) {
    const ImportBatchProgressPrefixText snap =
        render_import_batch_progress_prefix_text(report, count,
                                                 cfg);
    if (!snap.ok()) return refuse(snap.error);
    out.snapshots.push_back(snap.text);
    out.snapshot_event_counts.push_back(count);
    joined += snap.text;
    joined += '\x1e';  // record separator between snapshots
  }
  out.hash = advance20_detail::fnv1a(joined);
  return out;
}

}  // namespace wf::milestone
