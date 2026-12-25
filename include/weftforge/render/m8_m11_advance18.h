// Shuttleforge M8-M11 advance, eighteenth cut
// (2026-12-26, based on advance17). Data-layer pieces
// only:
//
//  M9+: capture-chain auto profile mode --
//      resolve_capture_profile_mode() is the single
//      entry the capture chain (tools/m9_capture_
//      chain.sh via tools/m9_profile_auto_demo.cpp)
//      calls for M9_PROFILE. Modes: "" (default,
//      behaviour unchanged: default_2m), the explicit
//      advance15 names default_2m / tight_2p5m, and
//      "auto", which feeds caller-supplied frame-diff
//      complexity statistics + window cap into the
//      advance17 recommend_vbv_profile() and returns
//      the chosen profile with named log lines spelling
//      out the reason (complexity band/mean/peak), the
//      profile values, the VBV window bound vs cap and
//      guarantees_window_cap (tight_2p5m bound 3.36M >
//      3.0M cap is false, never silently repaired).
//      Unknown modes are named-refused
//      (M9_PROFILE_UNKNOWN:...:known=default_2m,
//      tight_2p5m,auto) before anything runs; auto
//      without complexity statistics is named-refused
//      (M9_PROFILE_AUTO_COMPLEXITY_MISSING), never a
//      silent fallback to the default. No hardware
//      encode; real GPU NOT_VERIFIED.
//
//  M10+: multi-track offset SVG report -- the
//      advance16 av_offset_series_svg() document plus
//      a dissolve-span band layer (translucent rects
//      with escaped labels) and a cut-point marker
//      layer (dashed lines + top markers + escaped
//      labels), with a legend. Spans may be derived
//      from the viz buckets' dissolving_count runs.
//      Empty tracks, non-finite/backwards/overlapping
//      spans, unsorted/duplicate/out-of-domain cut
//      points and a failed/empty source viz are named
//      refusals producing no partial document.
//      Deterministic fixed layout; labels XML-escaped
//      (control characters folded). Pure file output,
//      not a web runtime; real vsync/GPU/audio device
//      NOT_VERIFIED.
//
//  AICL+: widget-tree incremental update model --
//      AiclWidgetTreeIncremental consumes advance13
//      AiclPanelPollDiff values (the differ the
//      advance14 console snapshot also annotates) and
//      updates the advance17 widget tree node cache
//      per added/removed/changed row (named ops),
//      instead of rebinding every row. The diff is
//      verified against the tracked row store and the
//      caller's next snapshot field by field: stale
//      sequences, added/removed/changed ids that do
//      not match the store, and changes in fields the
//      differ does not track (title/kind) are named
//      refusals leaving state intact. Every applied
//      tree is asserted hash-identical to a full
//      bind_aicl_panel_widgets() rebuild of the same
//      snapshot+diff; divergence is a named refusal,
//      never shipped. Pure data layer, no GUI window,
//      nothing executed; A3 online channel still
//      needs owner authorization, not done; nothing
//      here widens AiPolicy.
//
//  M11+: batch progress event stream -- named events
//      (QUEUED/STARTED/PROGRESS/DONE/FAILED/
//      CANCELLED/TIMEOUT) around the advance17
//      cancellable thread pool. QUEUED is emitted in
//      schedule order before the pool starts, STARTED
//      and checkpoint PROGRESS live from workers
//      (callback serialised under a mutex, sequence
//      numbers strictly increasing; a throwing
//      callback is caught, named and counted, never
//      failing a job), and exactly one terminal event
//      per item is flushed after join in schedule
//      order so the summary (terminal kind/detail per
//      item, kind counts, summary hash) is
//      deterministic under any worker count or
//      completion order. Cancelled-not-started jobs
//      get QUEUED -> CANCELLED with no STARTED.
//      Failure/exception/cancel/timeout isolation is
//      the advance17 pool's, unchanged.
//      formal_assets_present == 0 assertion retained
//      for toy batches. A stream validator names
//      ordering violations (terminal before queued,
//      duplicate terminal, progress after terminal,
//      missing terminal, ...).
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance17.h"

namespace wf::milestone {

namespace advance18_detail {
inline std::string fmt_fixed(double v, int decimals) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
  return buf;
}
inline const char* bool_name(bool b) {
  return b ? "true" : "false";
}
}  // namespace advance18_detail

// ============================ M9+ ===========================
// Capture-chain profile mode resolution (explicit /
// default / auto via the advance17 recommender).
inline constexpr const char* kCaptureProfileAutoMode =
    "auto";
inline constexpr const char* kCaptureProfileKnownModes =
    "default_2m,tight_2p5m,auto";

struct CaptureProfileModeInput {
  // "" = default (unchanged behaviour), "default_2m" /
  // "tight_2p5m" explicit, "auto" = recommender.
  std::string mode;
  // Required for auto only; ignored otherwise.
  FrameDiffComplexityStats complexity;
  bool has_complexity = false;
  std::int64_t window_cap_bps = 3'000'000;
  bool require_window_guarantee = false;
};

struct CaptureProfileModeResult {
  std::string error;  // "" when a profile is resolved
  std::string mode_requested;
  // "default" / "explicit" / "auto".
  std::string mode_effective;
  std::string profile_name;
  VbvProfileEntry entry;
  std::int64_t window_cap_bps = 0;
  std::int64_t window_bound_bps = 0;
  bool guarantees_window_cap = false;
  // Auto only: the full advance17 recommendation.
  bool has_recommendation = false;
  VbvProfileRecommendation recommendation;
  // Named log lines for the capture chain to print
  // verbatim (selection reason, profile, bound,
  // guarantees). Empty on refusal.
  std::vector<std::string> log_lines;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline CaptureProfileModeResult
resolve_capture_profile_mode(
    const CaptureProfileModeInput& in) {
  using namespace advance17_detail;
  using advance18_detail::bool_name;
  using advance18_detail::fmt_fixed;
  CaptureProfileModeResult out;
  out.mode_requested = in.mode;
  out.window_cap_bps = in.window_cap_bps;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.profile_name.clear();
    out.log_lines.clear();
    return out;
  };
  if (in.window_cap_bps <= 0)
    return refuse("M9_PROFILE_CAP_INVALID:" +
                  std::to_string(in.window_cap_bps));

  std::string chosen;
  std::string reason;
  if (in.mode.empty()) {
    out.mode_effective = "default";
    chosen = kVbvProfileDefaultName;
    reason = "default_unchanged";
  } else if (in.mode == kVbvProfileDefaultName ||
             in.mode == kVbvProfileTightName) {
    out.mode_effective = "explicit";
    chosen = in.mode;
    reason = "explicit_mode";
  } else if (in.mode == kCaptureProfileAutoMode) {
    out.mode_effective = "auto";
    if (!in.has_complexity)
      return refuse(
          "M9_PROFILE_AUTO_COMPLEXITY_MISSING:"
          "auto mode needs frame-diff complexity "
          "statistics (mean/peak/frame_pairs); refusing "
          "instead of silently falling back to "
          "default_2m");
    VbvProfileRecommendInput rec_in;
    rec_in.complexity = in.complexity;
    rec_in.window_cap_bps = in.window_cap_bps;
    rec_in.require_window_guarantee =
        in.require_window_guarantee;
    out.recommendation = recommend_vbv_profile(rec_in);
    if (!out.recommendation.ok())
      return refuse("M9_PROFILE_AUTO_RECOMMEND_FAILED:" +
                    out.recommendation.error);
    out.has_recommendation = true;
    chosen = out.recommendation.profile_name;
    reason = "complexity_band=" +
             out.recommendation.complexity_band;
  } else {
    return refuse("M9_PROFILE_UNKNOWN:" + in.mode +
                  ":known=" + kCaptureProfileKnownModes);
  }

  const VbvProfileLookup lookup = vbv_profile_lookup(chosen);
  if (!lookup.ok())  // builtin registry: cannot happen
    return refuse("M9_PROFILE_LOOKUP_FAILED:" +
                  lookup.error);
  out.entry = lookup.entry;
  out.profile_name = lookup.entry.name;
  out.window_bound_bps = lookup.entry.window_bound_bps;
  out.guarantees_window_cap =
      out.window_bound_bps <= in.window_cap_bps;

  const VbvProfile& p = out.entry.profile;
  std::string line =
      std::string(out.mode_effective == "auto"
                      ? "M9_PROFILE_AUTO_SELECTED"
                      : "M9_PROFILE_SELECTED") +
      " mode=" + out.mode_effective +
      " profile=" + out.profile_name +
      " reason=" + reason;
  if (out.has_recommendation) {
    const VbvProfileRecommendation& r = out.recommendation;
    line += " complexity_mean=" + fmt_fixed(r.complexity_mean, 4) +
            " complexity_peak=" + fmt_fixed(r.complexity_peak, 4) +
            " frame_pairs=" +
            std::to_string(in.complexity.frame_pairs) +
            " require_window_guarantee=" +
            bool_name(in.require_window_guarantee) +
            " expected_psnr_anchor_db=" +
            fmt_fixed(r.expected_psnr_anchor_db, 2) +
            " expected_psnr_low_db=" +
            fmt_fixed(r.expected_psnr_low_db, 2) +
            " expected_psnr_high_db=" +
            fmt_fixed(r.expected_psnr_high_db, 2) +
            " extrapolated=" + bool_name(r.extrapolated);
  }
  line += " bitrate=" + std::to_string(p.bitrate_bps) +
          " maxrate=" + std::to_string(p.maxrate_bps) +
          " bufsize=" + std::to_string(p.bufsize_bits) +
          " window_bound=" +
          std::to_string(out.window_bound_bps) +
          " window_cap=" +
          std::to_string(out.window_cap_bps) +
          " guarantees_window_cap=" +
          bool_name(out.guarantees_window_cap);
  out.log_lines.push_back(line);
  if (out.has_recommendation) {
    out.log_lines.push_back(
        "M9_PROFILE_AUTO_BASIS profile=" + out.profile_name +
        " basis=\"" + out.recommendation.basis + "\"");
    out.log_lines.push_back(
        "M9_PROFILE_AUTO_GUARANTEE profile=" +
        out.profile_name + " guarantees_window_cap=" +
        bool_name(out.guarantees_window_cap) + " note=\"" +
        out.recommendation.guarantee_note + "\"");
  } else if (!out.guarantees_window_cap) {
    out.log_lines.push_back(
        "M9_PROFILE_WINDOW_NOT_GUARANTEED profile=" +
        out.profile_name + " window_bound=" +
        std::to_string(out.window_bound_bps) +
        " window_cap=" + std::to_string(out.window_cap_bps) +
        " note=\"sliding 1s window <= cap NOT guaranteed "
        "by bucket bound; the measured window gate "
        "decides\"");
  }

  std::uint64_t h = kHashSeed;
  h = hash_str(h, out.mode_effective);
  h = hash_str(h, out.profile_name);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.window_cap_bps));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.window_bound_bps));
  h = hash_mix(h, out.guarantees_window_cap ? 1u : 2u);
  if (out.has_recommendation)
    h = hash_mix(h, out.recommendation.hash);
  for (const std::string& l : out.log_lines)
    h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Multi-track offset SVG: advance16 document +
// dissolve-span band layer + cut-point marker layer.
struct AvDissolveSpan {
  double t_start_s = 0.0;
  double t_end_s = 0.0;  // must be > t_start_s
  std::string label;     // XML-escaped on render
};

struct AvCutPoint {
  double t_s = 0.0;
  std::string label;  // XML-escaped on render
};

struct AvOffsetSvgMultiTrackConfig {
  AvOffsetSvgConfig base;
  // Sorted by start, non-overlapping (touching ok).
  std::vector<AvDissolveSpan> dissolve_spans;
  // Strictly increasing t.
  std::vector<AvCutPoint> cut_points;
  std::string dissolve_legend = "dissolve";
  std::string cut_legend = "cut";
};

struct AvOffsetSvgMultiTrack {
  std::string error;  // "" when svg is a full document
  std::string svg;    // empty on refusal, never partial
  std::int64_t dissolve_span_count = 0;
  std::int64_t cut_point_count = 0;
  // Spans partially outside the x domain, clipped to
  // the plot (fully-outside spans are refused).
  std::int64_t clipped_span_count = 0;
  double t_min_s = 0.0;
  double t_max_s = 0.0;
  std::uint64_t hash = 0;  // FNV-1a over svg bytes
  bool ok() const { return error.empty(); }
};

struct AvDissolveSpansResult {
  std::string error;
  std::vector<AvDissolveSpan> spans;
  bool ok() const { return error.empty(); }
};

// Derive dissolve spans from contiguous viz buckets
// with dissolving_count > 0 (advance15 bucket field).
// Labels are "<prefix> 1", "<prefix> 2", ... in time
// order. Named refusals: failed viz, empty viz,
// bucket dissolving_count outside 0..count, backwards
// bucket time.
inline AvDissolveSpansResult dissolve_spans_from_viz(
    const AvOffsetSeriesViz& viz,
    const std::string& label_prefix = "dissolve") {
  AvDissolveSpansResult out;
  if (!viz.ok()) {
    out.error = "AV_DISSOLVE_SPANS_SOURCE_ERROR:" +
                viz.error;
    return out;
  }
  if (viz.points.empty()) {
    out.error = "AV_DISSOLVE_SPANS_EMPTY";
    return out;
  }
  bool open = false;
  AvDissolveSpan cur;
  for (std::size_t i = 0; i < viz.points.size(); ++i) {
    const AvOffsetBucket& p = viz.points[i];
    if (!std::isfinite(p.t_start_s) ||
        !std::isfinite(p.t_end_s) ||
        p.t_end_s < p.t_start_s) {
      out.error = "AV_DISSOLVE_SPANS_BUCKET_INVALID:" +
                  std::to_string(i) + ":TIME";
      out.spans.clear();
      return out;
    }
    if (p.dissolving_count < 0 ||
        p.dissolving_count > p.count) {
      out.error =
          "AV_DISSOLVE_SPANS_BUCKET_INVALID:" +
          std::to_string(i) + ":DISSOLVING_COUNT";
      out.spans.clear();
      return out;
    }
    if (p.dissolving_count > 0) {
      if (!open) {
        open = true;
        cur = AvDissolveSpan{};
        cur.t_start_s = p.t_start_s;
        cur.label = label_prefix + " " +
                    std::to_string(out.spans.size() + 1);
      }
      cur.t_end_s = p.t_end_s;
    } else if (open) {
      open = false;
      if (cur.t_end_s > cur.t_start_s)
        out.spans.push_back(cur);
    }
  }
  if (open && cur.t_end_s > cur.t_start_s)
    out.spans.push_back(cur);
  return out;
}

// Cut points at every dissolve span boundary (start
// and end), labelled from the span. Adjacent spans
// sharing a boundary produce one cut.
inline std::vector<AvCutPoint> cut_points_from_dissolve_spans(
    const std::vector<AvDissolveSpan>& spans) {
  std::vector<AvCutPoint> out;
  for (const AvDissolveSpan& s : spans) {
    const AvCutPoint start{s.t_start_s,
                           s.label + " start"};
    const AvCutPoint end{s.t_end_s, s.label + " end"};
    if (out.empty() || out.back().t_s != start.t_s)
      out.push_back(start);
    if (out.back().t_s != end.t_s) out.push_back(end);
  }
  return out;
}

// Render the multi-track document. The base layer is
// exactly av_offset_series_svg(viz, cfg.base); the
// dissolve/cut layers and legend are injected before
// </svg> using the same fixed layout (ml=64, mr=16,
// mt=36, mb=44) and the base result's x domain.
// Named refusals (no partial document): both tracks
// empty (AV_OFFSET_SVG_MULTITRACK_EMPTY_TRACKS),
// span non-finite/backwards/unsorted/overlapping/
// fully outside domain, cut non-finite/unsorted/
// duplicate/outside domain, plus every base refusal
// propagated verbatim.
inline AvOffsetSvgMultiTrack av_offset_series_svg_multitrack(
    const AvOffsetSeriesViz& viz,
    const AvOffsetSvgMultiTrackConfig& cfg) {
  using advance16_detail::label_num;
  using advance16_detail::px;
  using advance16_detail::xml_escape;
  AvOffsetSvgMultiTrack out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.svg.clear();
    return out;
  };
  if (cfg.dissolve_spans.empty() && cfg.cut_points.empty())
    return refuse("AV_OFFSET_SVG_MULTITRACK_EMPTY_TRACKS");
  for (std::size_t i = 0; i < cfg.dissolve_spans.size();
       ++i) {
    const AvDissolveSpan& s = cfg.dissolve_spans[i];
    const char* bad = nullptr;
    if (!std::isfinite(s.t_start_s) ||
        !std::isfinite(s.t_end_s))
      bad = "NONFINITE";
    else if (s.t_end_s <= s.t_start_s)
      bad = "NOT_POSITIVE_WIDTH";
    else if (i > 0 &&
             s.t_start_s <
                 cfg.dissolve_spans[i - 1].t_start_s)
      bad = "NOT_SORTED";
    else if (i > 0 &&
             s.t_start_s < cfg.dissolve_spans[i - 1].t_end_s)
      bad = "OVERLAPS_PREVIOUS";
    if (bad != nullptr)
      return refuse("AV_OFFSET_SVG_DISSOLVE_SPAN_INVALID:" +
                    std::to_string(i) + ":" + bad);
  }
  for (std::size_t i = 0; i < cfg.cut_points.size(); ++i) {
    const AvCutPoint& c = cfg.cut_points[i];
    const char* bad = nullptr;
    if (!std::isfinite(c.t_s))
      bad = "NONFINITE";
    else if (i > 0 && c.t_s < cfg.cut_points[i - 1].t_s)
      bad = "NOT_SORTED";
    else if (i > 0 && c.t_s == cfg.cut_points[i - 1].t_s)
      bad = "DUPLICATE";
    if (bad != nullptr)
      return refuse("AV_OFFSET_SVG_CUT_POINT_INVALID:" +
                    std::to_string(i) + ":" + bad);
  }

  const AvOffsetSvg base =
      av_offset_series_svg(viz, cfg.base);
  if (!base.ok()) return refuse(base.error);
  out.t_min_s = base.t_min_s;
  out.t_max_s = base.t_max_s;
  for (std::size_t i = 0; i < cfg.dissolve_spans.size();
       ++i) {
    const AvDissolveSpan& s = cfg.dissolve_spans[i];
    if (s.t_end_s <= out.t_min_s ||
        s.t_start_s >= out.t_max_s)
      return refuse(
          "AV_OFFSET_SVG_DISSOLVE_SPAN_OUTSIDE_DOMAIN:" +
          std::to_string(i));
    if (s.t_start_s < out.t_min_s ||
        s.t_end_s > out.t_max_s)
      ++out.clipped_span_count;
  }
  for (std::size_t i = 0; i < cfg.cut_points.size(); ++i) {
    const double t = cfg.cut_points[i].t_s;
    if (t < out.t_min_s || t > out.t_max_s)
      return refuse(
          "AV_OFFSET_SVG_CUT_POINT_OUTSIDE_DOMAIN:" +
          std::to_string(i));
  }
  out.dissolve_span_count =
      static_cast<std::int64_t>(cfg.dissolve_spans.size());
  out.cut_point_count =
      static_cast<std::int64_t>(cfg.cut_points.size());

  const double ml = 64.0, mr = 16.0, mt = 36.0, mb = 44.0;
  const double plot_w = cfg.base.width - ml - mr;
  const double plot_h = cfg.base.height - mt - mb;
  auto x_px = [&](double t) {
    return ml + (t - out.t_min_s) /
                    (out.t_max_s - out.t_min_s) * plot_w;
  };

  std::string layers;
  layers += "<g id=\"dissolve-track\">\n";
  for (const AvDissolveSpan& s : cfg.dissolve_spans) {
    const double x0 =
        x_px(std::max(s.t_start_s, out.t_min_s));
    const double x1 =
        x_px(std::min(s.t_end_s, out.t_max_s));
    const std::string label = xml_escape(s.label);
    layers += "<rect class=\"dissolve-span\" x=\"" + px(x0) +
              "\" y=\"" + px(mt) + "\" width=\"" +
              px(std::max(x1 - x0, 0.0)) + "\" height=\"" +
              px(plot_h) +
              "\" fill=\"#f39c12\" fill-opacity=\"0.18\" "
              "stroke=\"#b9770e\" stroke-width=\"0.5\">"
              "<title>" +
              label + " " + label_num(s.t_start_s) + "s.." +
              label_num(s.t_end_s) + "s</title></rect>\n";
    if (!s.label.empty())
      layers += "<text class=\"dissolve-label\" x=\"" +
                px(0.5 * (x0 + x1)) + "\" y=\"" +
                px(mt + 12) +
                "\" text-anchor=\"middle\" "
                "font-family=\"sans-serif\" "
                "font-size=\"10\" fill=\"#7e5109\">" +
                label + "</text>\n";
  }
  layers += "</g>\n<g id=\"cut-track\">\n";
  for (const AvCutPoint& c : cfg.cut_points) {
    const double x = x_px(c.t_s);
    const std::string label = xml_escape(c.label);
    layers += "<line class=\"cut-point\" x1=\"" + px(x) +
              "\" y1=\"" + px(mt) + "\" x2=\"" + px(x) +
              "\" y2=\"" + px(mt + plot_h) +
              "\" stroke=\"#8e44ad\" stroke-width=\"1.2\" "
              "stroke-dasharray=\"6 3\"><title>" +
              label + " " + label_num(c.t_s) +
              "s</title></line>\n";
    layers += "<polygon class=\"cut-marker\" points=\"" +
              px(x - 5) + "," + px(mt) + " " + px(x + 5) +
              "," + px(mt) + " " + px(x) + "," +
              px(mt + 8) + "\" fill=\"#8e44ad\"/>\n";
    if (!c.label.empty())
      layers += "<text class=\"cut-label\" x=\"" +
                px(x + 4) + "\" y=\"" + px(mt + 24) +
                "\" font-family=\"sans-serif\" "
                "font-size=\"10\" fill=\"#6c3483\">" +
                label + "</text>\n";
  }
  layers += "</g>\n";
  // Legend, top-right inside the plot.
  const double lx = cfg.base.width - mr - 168.0;
  layers += "<g id=\"multitrack-legend\">\n";
  if (!cfg.dissolve_spans.empty()) {
    layers += "<rect x=\"" + px(lx) + "\" y=\"" +
              px(mt + 6) +
              "\" width=\"14\" height=\"9\" "
              "fill=\"#f39c12\" fill-opacity=\"0.35\" "
              "stroke=\"#b9770e\" stroke-width=\"0.5\"/>\n";
    layers += "<text x=\"" + px(lx + 18) + "\" y=\"" +
              px(mt + 14) +
              "\" font-family=\"sans-serif\" "
              "font-size=\"11\" fill=\"#7e5109\">" +
              xml_escape(cfg.dissolve_legend) + "</text>\n";
  }
  if (!cfg.cut_points.empty()) {
    const double cy = cfg.dissolve_spans.empty()
                          ? mt + 6
                          : mt + 22;
    layers += "<line x1=\"" + px(lx + 7) + "\" y1=\"" +
              px(cy) + "\" x2=\"" + px(lx + 7) +
              "\" y2=\"" + px(cy + 9) +
              "\" stroke=\"#8e44ad\" stroke-width=\"1.2\" "
              "stroke-dasharray=\"3 2\"/>\n";
    layers += "<text x=\"" + px(lx + 18) + "\" y=\"" +
              px(cy + 8) +
              "\" font-family=\"sans-serif\" "
              "font-size=\"11\" fill=\"#6c3483\">" +
              xml_escape(cfg.cut_legend) + "</text>\n";
  }
  layers += "</g>\n";

  const std::string close = "</svg>\n";
  if (base.svg.size() < close.size() ||
      base.svg.compare(base.svg.size() - close.size(),
                       close.size(), close) != 0)
    return refuse("AV_OFFSET_SVG_MULTITRACK_BASE_SHAPE");
  out.svg = base.svg.substr(0, base.svg.size() -
                                   close.size()) +
            layers + close;
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : out.svg) {
    h ^= c;
    h *= 1099511628211ull;
  }
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Widget-tree incremental update from panel poll diffs.
struct AiclWidgetIncrementalResult {
  std::string error;  // "" when tree was applied
  AiclWidgetTree tree;
  // Named ops actually applied, in order:
  // "ADD row:<id>", "REMOVE row:<id>",
  // "CHANGE row:<id> fields=<a,b>", "SELECT <id|none>",
  // "RESET rows=<n>" (reset only).
  std::vector<std::string> ops;
  std::int64_t added = 0;
  std::int64_t removed = 0;
  std::int64_t changed = 0;
  std::int64_t unchanged = 0;
  std::int64_t sequence = 0;  // diff sequence applied
  // Consistency assertion vs full rebuild of the same
  // snapshot+selection+diff.
  bool matches_full_rebuild = false;
  std::uint64_t full_rebuild_hash = 0;
  bool ok() const { return error.empty(); }
};

namespace advance18_detail {
inline bool panel_row_equal(const AiclPanelRow& a,
                            const AiclPanelRow& b) {
  return a.id == b.id && a.kind == b.kind &&
         a.title == b.title && a.status == b.status &&
         a.status_class == b.status_class &&
         a.detail == b.detail && a.error == b.error &&
         a.jump.valid == b.jump.valid &&
         a.jump.file == b.jump.file &&
         a.jump.line == b.jump.line &&
         a.jump.column == b.jump.column;
}
// Fields the advance13 differ tracks; a change in any
// other field (kind/title) cannot arrive via a diff.
inline std::string untracked_field_change(
    const AiclPanelRow& a, const AiclPanelRow& b) {
  if (a.kind != b.kind) return "kind";
  if (a.title != b.title) return "title";
  return "";
}
inline void count_nodes(const AiclWidgetNode& n,
                        std::int64_t& nodes,
                        std::int64_t& buttons) {
  ++nodes;
  if (n.kind == AiclWidgetKind::Button) ++buttons;
  for (const AiclWidgetNode& c : n.children)
    count_nodes(c, nodes, buttons);
}
}  // namespace advance18_detail

// Stateful incremental binder. reset() binds a full
// snapshot and seeds the per-row node cache; apply()
// consumes one advance13 diff plus the caller's next
// snapshot (for order/selection) and updates only the
// touched row nodes. State commits only on success:
// any named refusal leaves rows/selection/tree as they
// were. The applied tree must hash-match a full
// bind_aicl_panel_widgets(next, selected, &diff)
// rebuild or the apply is refused as diverged.
class AiclWidgetTreeIncremental {
 public:
  AiclWidgetIncrementalResult reset(
      const std::vector<AiclPanelRow>& rows,
      const std::string& selected_id = "") {
    AiclWidgetIncrementalResult out;
    AiclWidgetTree tree =
        bind_aicl_panel_widgets(rows, selected_id);
    if (!tree.ok()) {
      out.error = "AICL_WIDGET_INCREMENTAL_RESET_FAILED:" +
                  tree.error;
      return out;
    }
    rows_.clear();
    node_cache_.clear();
    for (const AiclPanelRow& r : rows) {
      rows_.emplace(r.id, r);
      node_cache_.emplace(r.id, row_node(r));
    }
    order_.clear();
    for (const AiclPanelRow& r : rows)
      order_.push_back(r.id);
    selected_id_ = selected_id;
    last_sequence_ = 0;
    tree_ = tree;
    seeded_ = true;
    out.tree = tree_;
    out.ops.push_back("RESET rows=" +
                      std::to_string(rows.size()));
    out.unchanged =
        static_cast<std::int64_t>(rows.size());
    out.matches_full_rebuild = true;
    out.full_rebuild_hash = tree_.hash;
    return out;
  }

  AiclWidgetIncrementalResult apply(
      const AiclPanelPollDiff& diff,
      const std::vector<AiclPanelRow>& next_rows,
      const std::string& selected_id = "") {
    using namespace advance18_detail;
    AiclWidgetIncrementalResult out;
    out.sequence = diff.sequence;
    auto refuse = [&out](const std::string& error) {
      out.error = error;
      out.ops.clear();
      return out;
    };
    if (!seeded_)
      return refuse(
          "AICL_WIDGET_INCREMENTAL_NOT_SEEDED:"
          "reset() a snapshot before apply()");
    if (!diff.ok())
      return refuse("AICL_WIDGET_INCREMENTAL_DIFF_ERROR:" +
                    diff.error);
    if (diff.sequence <= last_sequence_)
      return refuse(
          "AICL_WIDGET_INCREMENTAL_STALE_DIFF:sequence=" +
          std::to_string(diff.sequence) + ":last_applied=" +
          std::to_string(last_sequence_));

    // Verify the diff against the tracked store.
    std::set<std::string> removed_ids;
    for (const std::string& id : diff.removed) {
      if (rows_.count(id) == 0)
        return refuse(
            "AICL_WIDGET_INCREMENTAL_REMOVE_UNKNOWN:" + id);
      if (!removed_ids.insert(id).second)
        return refuse(
            "AICL_WIDGET_INCREMENTAL_REMOVE_DUPLICATE:" +
            id);
    }
    std::map<std::string, AiclPanelRow> expected = rows_;
    for (const std::string& id : diff.removed)
      expected.erase(id);
    for (const AiclPanelRowChange& c : diff.changed) {
      const auto it = rows_.find(c.id);
      if (it == rows_.end() || removed_ids.count(c.id))
        return refuse(
            "AICL_WIDGET_INCREMENTAL_CHANGE_UNKNOWN:" +
            c.id);
      if (c.fields.empty())
        return refuse(
            "AICL_WIDGET_INCREMENTAL_CHANGE_NO_FIELDS:" +
            c.id);
      if (!panel_row_equal(it->second, c.before))
        return refuse(
            "AICL_WIDGET_INCREMENTAL_CHANGE_BEFORE_"
            "MISMATCH:" +
            c.id);
      const std::string untracked =
          untracked_field_change(c.before, c.after);
      if (!untracked.empty())
        return refuse(
            "AICL_WIDGET_INCREMENTAL_UNTRACKED_FIELD:" +
            untracked + ":" + c.id);
      expected[c.id] = c.after;
    }
    for (const AiclPanelRow& r : diff.added) {
      if (r.id.empty())
        return refuse(
            "AICL_WIDGET_INCREMENTAL_ADD_EMPTY_ID");
      if (expected.count(r.id) != 0)
        return refuse(
            "AICL_WIDGET_INCREMENTAL_ADD_EXISTING:" + r.id);
      expected.emplace(r.id, r);
    }
    const std::int64_t expect_unchanged =
        static_cast<std::int64_t>(rows_.size()) -
        static_cast<std::int64_t>(diff.removed.size()) -
        static_cast<std::int64_t>(diff.changed.size());
    if (diff.unchanged != expect_unchanged)
      return refuse(
          "AICL_WIDGET_INCREMENTAL_UNCHANGED_MISMATCH:"
          "diff=" +
          std::to_string(diff.unchanged) +
          ":store=" + std::to_string(expect_unchanged));

    // Verify the next snapshot is exactly the store
    // after the diff (order may change; content may
    // not sneak past the differ).
    std::set<std::string> next_ids;
    for (const AiclPanelRow& r : next_rows) {
      if (!next_ids.insert(r.id).second)
        return refuse(
            "AICL_WIDGET_INCREMENTAL_NEXT_DUPLICATE:" +
            r.id);
      const auto it = expected.find(r.id);
      if (it == expected.end())
        return refuse(
            "AICL_WIDGET_INCREMENTAL_NEXT_NOT_IN_DIFF:" +
            r.id);
      if (!panel_row_equal(it->second, r)) {
        const std::string untracked =
            untracked_field_change(it->second, r);
        if (!untracked.empty())
          return refuse(
              "AICL_WIDGET_INCREMENTAL_UNTRACKED_FIELD:" +
              untracked + ":" + r.id);
        return refuse(
            "AICL_WIDGET_INCREMENTAL_NEXT_MISMATCH:" +
            r.id);
      }
    }
    if (next_ids.size() != expected.size())
      return refuse(
          "AICL_WIDGET_INCREMENTAL_NEXT_MISSING_ROWS:"
          "next=" +
          std::to_string(next_ids.size()) + ":expected=" +
          std::to_string(expected.size()));

    // Apply to a working copy of the node cache: only
    // added/changed rows are rebound, removed rows are
    // dropped, unchanged row nodes are reused as-is.
    std::map<std::string, AiclWidgetNode> cache =
        node_cache_;
    for (const std::string& id : diff.removed) {
      cache.erase(id);
      out.ops.push_back("REMOVE row:" + id);
    }
    for (const AiclPanelRowChange& c : diff.changed) {
      cache[c.id] = row_node(c.after);
      std::string fields;
      for (std::size_t i = 0; i < c.fields.size(); ++i) {
        if (i) fields += ",";
        fields += c.fields[i];
      }
      out.ops.push_back("CHANGE row:" + c.id +
                        " fields=" + fields);
    }
    for (const AiclPanelRow& r : diff.added) {
      cache.emplace(r.id, row_node(r));
      out.ops.push_back("ADD row:" + r.id);
    }
    if (selected_id != selected_id_)
      out.ops.push_back("SELECT " +
                        (selected_id.empty()
                             ? std::string("none")
                             : selected_id));

    AiclWidgetTree tree = assemble(next_rows, selected_id,
                                  diff, cache);
    const AiclWidgetTree full = bind_aicl_panel_widgets(
        next_rows, selected_id, &diff);
    if (!full.ok())
      return refuse(
          "AICL_WIDGET_INCREMENTAL_REBUILD_FAILED:" +
          full.error);
    out.full_rebuild_hash = full.hash;
    out.matches_full_rebuild = tree.hash == full.hash &&
                               tree.node_count ==
                                   full.node_count &&
                               tree.button_count ==
                                   full.button_count;
    if (!out.matches_full_rebuild)
      return refuse(
          "AICL_WIDGET_INCREMENTAL_DIVERGED:"
          "incremental_hash=" +
          std::to_string(tree.hash) +
          ":full_rebuild_hash=" +
          std::to_string(full.hash));

    // Commit.
    rows_ = std::move(expected);
    node_cache_ = std::move(cache);
    order_.clear();
    for (const AiclPanelRow& r : next_rows)
      order_.push_back(r.id);
    selected_id_ = selected_id;
    last_sequence_ = diff.sequence;
    tree_ = tree;
    out.tree = tree_;
    out.added =
        static_cast<std::int64_t>(diff.added.size());
    out.removed =
        static_cast<std::int64_t>(diff.removed.size());
    out.changed =
        static_cast<std::int64_t>(diff.changed.size());
    out.unchanged = diff.unchanged;
    return out;
  }

  bool seeded() const { return seeded_; }
  std::int64_t last_sequence() const {
    return last_sequence_;
  }
  const AiclWidgetTree& tree() const { return tree_; }
  const std::string& selected_id() const {
    return selected_id_;
  }
  std::size_t tracked_rows() const { return rows_.size(); }

 private:
  // Row node exactly as bind_aicl_panel_widgets builds
  // it (single-row bind, root's second child), with
  // selection/marker cleared for caching; assembly
  // re-applies both.
  static AiclWidgetNode row_node(const AiclPanelRow& r) {
    const AiclWidgetTree one = bind_aicl_panel_widgets({r});
    // one.root.children: [summary, row]
    AiclWidgetNode node = one.root.children.at(1);
    node.selected = false;
    node.change_marker.clear();
    return node;
  }

  AiclWidgetTree assemble(
      const std::vector<AiclPanelRow>& rows,
      const std::string& selected_id,
      const AiclPanelPollDiff& diff,
      const std::map<std::string, AiclWidgetNode>& cache)
      const {
    using namespace advance17_detail;
    AiclWidgetTree out;
    out.selected_id = selected_id;
    std::map<std::string, std::string> markers;
    for (const AiclPanelRow& r : diff.added)
      markers[r.id] = "+";
    for (const AiclPanelRowChange& c : diff.changed)
      markers[c.id] = "*";
    std::int64_t packages = 0, scripts = 0, ok = 0,
                 warn = 0, error = 0;
    for (const AiclPanelRow& r : rows) {
      if (r.kind == AiclPanelRowKind::Package)
        ++packages;
      else
        ++scripts;
      switch (r.status_class) {
        case AiclPanelStatusClass::Ok: ++ok; break;
        case AiclPanelStatusClass::Warn: ++warn; break;
        case AiclPanelStatusClass::Error: ++error; break;
      }
      if (r.jump.valid) ++out.jumpable_rows;
    }
    out.row_count = static_cast<std::int64_t>(rows.size());
    out.empty = rows.empty();
    AiclWidgetNode root;
    root.id = "aicl_panel";
    root.kind = AiclWidgetKind::List;
    root.text = "AICL panel";
    AiclWidgetNode summary;
    summary.id = "aicl_panel:summary";
    summary.kind = AiclWidgetKind::Label;
    summary.text = "packages=" + std::to_string(packages) +
                   " scripts=" + std::to_string(scripts) +
                   " ok=" + std::to_string(ok) +
                   " warn=" + std::to_string(warn) +
                   " error=" + std::to_string(error) +
                   " jumpable=" +
                   std::to_string(out.jumpable_rows);
    summary.color =
        error > 0 ? AiclWidgetColorLevel::Error
        : warn > 0 ? AiclWidgetColorLevel::Warn
                   : AiclWidgetColorLevel::Ok;
    root.children.push_back(std::move(summary));
    if (rows.empty()) {
      AiclWidgetNode empty_node;
      empty_node.id = "aicl_panel:empty";
      empty_node.kind = AiclWidgetKind::Label;
      empty_node.text = "(no packages or scripts)";
      empty_node.enabled = false;
      root.children.push_back(std::move(empty_node));
    }
    std::set<std::string> ids;
    for (const AiclPanelRow& r : rows) {
      ids.insert(r.id);
      AiclWidgetNode node = cache.at(r.id);
      node.selected =
          !selected_id.empty() && r.id == selected_id;
      const auto marker = markers.find(r.id);
      node.change_marker =
          marker != markers.end() ? marker->second : "";
      root.children.push_back(std::move(node));
    }
    for (const std::string& removed_id : diff.removed) {
      if (ids.count(removed_id) != 0) continue;
      AiclWidgetNode gone;
      gone.id = "row:" + removed_id;
      gone.kind = AiclWidgetKind::List;
      gone.text = removed_id + " (removed)";
      gone.enabled = false;
      gone.change_marker = "-";
      root.children.push_back(std::move(gone));
    }
    out.root = std::move(root);
    advance18_detail::count_nodes(out.root, out.node_count,
                                  out.button_count);
    out.hash = hash_widget_node(kHashSeed, out.root);
    return out;
  }

  bool seeded_ = false;
  std::map<std::string, AiclPanelRow> rows_;
  std::map<std::string, AiclWidgetNode> node_cache_;
  std::vector<std::string> order_;
  std::string selected_id_;
  std::int64_t last_sequence_ = 0;
  AiclWidgetTree tree_;
};

// ============================ M11+ ==========================
// Batch progress event stream over the advance17 pool.
enum class ImportBatchProgressKind {
  Queued,
  Started,
  Progress,  // cooperative checkpoint reached
  Done,      // terminal: completed ok
  Failed,    // terminal: completed with named failure
             // or job exception
  Cancelled, // terminal: outcome CANCELLED
  Timeout,   // terminal: outcome TIMEOUT
};
inline const char* import_batch_progress_kind_name(
    ImportBatchProgressKind k) {
  switch (k) {
    case ImportBatchProgressKind::Queued: return "QUEUED";
    case ImportBatchProgressKind::Started: return "STARTED";
    case ImportBatchProgressKind::Progress:
      return "PROGRESS";
    case ImportBatchProgressKind::Done: return "DONE";
    case ImportBatchProgressKind::Failed: return "FAILED";
    case ImportBatchProgressKind::Cancelled:
      return "CANCELLED";
    case ImportBatchProgressKind::Timeout:
      return "TIMEOUT";
  }
  return "?";
}
inline bool import_batch_progress_is_terminal(
    ImportBatchProgressKind k) {
  return k == ImportBatchProgressKind::Done ||
         k == ImportBatchProgressKind::Failed ||
         k == ImportBatchProgressKind::Cancelled ||
         k == ImportBatchProgressKind::Timeout;
}

struct ImportBatchProgressEvent {
  std::int64_t sequence = 0;  // 1-based, strictly rising
  std::string item_id;
  ImportBatchProgressKind kind =
      ImportBatchProgressKind::Queued;
  int schedule_index = 0;
  // Terminal events: items terminally flushed so far
  // (schedule order) and batch total; fraction is
  // completed/total. Live events carry completed=-1,
  // fraction=-1 (not yet known deterministically).
  std::int64_t completed = -1;
  std::int64_t total = 0;
  double fraction = -1.0;
  // QUEUED: "priority=<n>"; STARTED: "worker_slot=<n>"
  // is timing-dependent and deliberately omitted --
  // detail is "started"; PROGRESS: checkpoint phase
  // (JOB_START/PRE_IMPORT/POST_IMPORT); terminal: "ok"
  // or the named outcome/result error.
  std::string detail;
};

struct ImportBatchProgressConfig {
  ImportBatchCancellableConfig batch;
  // Called serialised under a mutex (never concurrently)
  // for every event, live QUEUED/STARTED/PROGRESS and
  // schedule-order terminal flush. Throwing is caught,
  // named in event_callback_errors, and never fails a
  // job or the batch.
  std::function<void(const ImportBatchProgressEvent&)>
      on_event;
};

struct ImportBatchProgressReport {
  std::string error;  // batch-level refusal only
  ImportBatchCancellableReport batch;
  // Every event in emission order (sequence order).
  std::vector<ImportBatchProgressEvent> events;
  // Deterministic summary: terminal kind per item in
  // schedule order + kind counts (std::map order).
  std::vector<std::pair<std::string, std::string>>
      terminal_by_item;
  std::map<std::string, std::int64_t> event_kind_counts;
  std::vector<std::string> event_callback_errors;
  // Self-validation of the emitted stream ("" = valid).
  std::string stream_validation_error;
  int formal_assets_present = 0;
  // Deterministic hash over schedule order + terminal
  // kind/detail per item + kind counts + formal count;
  // worker count, completion order, live-event
  // interleaving and all timing excluded.
  std::uint64_t summary_hash = 0;
  bool ok() const { return error.empty(); }
};

// Validate an event stream against a schedule order.
// Returns "" when valid, else a named violation:
// sequence not strictly increasing, unknown item,
// event before QUEUED, duplicate QUEUED/STARTED/
// terminal, STARTED/PROGRESS after terminal, terminal
// fraction/completed inconsistent, missing terminal.
inline std::string validate_import_batch_progress_events(
    const std::vector<ImportBatchProgressEvent>& events,
    const std::vector<std::string>& schedule_order) {
  std::set<std::string> known(schedule_order.begin(),
                              schedule_order.end());
  struct State {
    bool queued = false;
    bool started = false;
    bool terminal = false;
  };
  std::map<std::string, State> state;
  std::int64_t last_sequence = 0;
  std::int64_t terminals = 0;
  for (const ImportBatchProgressEvent& e : events) {
    if (e.sequence <= last_sequence)
      return "IMPORT_BATCH_EVENT_SEQUENCE_NOT_INCREASING:" +
             std::to_string(e.sequence);
    last_sequence = e.sequence;
    if (known.count(e.item_id) == 0)
      return "IMPORT_BATCH_EVENT_UNKNOWN_ITEM:" +
             e.item_id;
    State& st = state[e.item_id];
    const std::string kind =
        import_batch_progress_kind_name(e.kind);
    if (e.kind == ImportBatchProgressKind::Queued) {
      if (st.queued)
        return "IMPORT_BATCH_EVENT_DUPLICATE_QUEUED:" +
               e.item_id;
      st.queued = true;
      continue;
    }
    if (!st.queued)
      return "IMPORT_BATCH_EVENT_BEFORE_QUEUED:" + kind +
             ":" + e.item_id;
    if (st.terminal)
      return "IMPORT_BATCH_EVENT_AFTER_TERMINAL:" + kind +
             ":" + e.item_id;
    if (e.kind == ImportBatchProgressKind::Started) {
      if (st.started)
        return "IMPORT_BATCH_EVENT_DUPLICATE_STARTED:" +
               e.item_id;
      st.started = true;
    } else if (import_batch_progress_is_terminal(e.kind)) {
      st.terminal = true;
      ++terminals;
      if (e.total !=
              static_cast<std::int64_t>(
                  schedule_order.size()) ||
          e.completed != terminals ||
          e.fraction < 0.0 || e.fraction > 1.0)
        return "IMPORT_BATCH_EVENT_TERMINAL_PROGRESS_"
               "INVALID:" +
               e.item_id;
    }
  }
  for (const std::string& id : schedule_order) {
    const auto it = state.find(id);
    if (it == state.end() || !it->second.queued)
      return "IMPORT_BATCH_EVENT_MISSING_QUEUED:" + id;
    if (!it->second.terminal)
      return "IMPORT_BATCH_EVENT_MISSING_TERMINAL:" + id;
  }
  return "";
}

// Run a batch with a progress event stream. Cheap
// shape refusals (same names as advance17) return
// before any event is emitted; a requirements refusal
// from the pool after QUEUED flushes FAILED terminals
// carrying the named batch error, so the stream stays
// valid. The caller's job_start/checkpoint observers
// in cfg.batch are chained (checkpoint observer runs
// after the PROGRESS event is emitted, so it may
// still cancel at that checkpoint).
inline ImportBatchProgressReport
run_import_batch_with_progress(
    const std::vector<ImportBatchItem>& items,
    const ImportBatchProgressConfig& cfg = {},
    std::vector<FormalAssetRequirement> requirements =
        diamond_beach_formal_requirements()) {
  using namespace advance17_detail;
  ImportBatchProgressReport out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.batch.error = error;
    out.batch.total = 0;
    return out;
  };
  // Preflight: same names/order as advance17 for the
  // checks that need no pipeline, so no event is
  // emitted for a batch that will be refused.
  if (items.empty()) return refuse("IMPORT_BATCH_EMPTY");
  if (cfg.batch.workers < 1 ||
      cfg.batch.workers > kImportBatchThreadedMaxWorkers)
    return refuse(
        "IMPORT_BATCH_THREADED_WORKERS_INVALID:" +
        std::to_string(cfg.batch.workers) + ":max=" +
        std::to_string(kImportBatchThreadedMaxWorkers));
  if (cfg.batch.per_job_timeout_ms < 0 ||
      cfg.batch.per_job_timeout_ms > 3'600'000)
    return refuse("IMPORT_BATCH_TIMEOUT_INVALID:" +
                  std::to_string(
                      cfg.batch.per_job_timeout_ms) +
                  ":valid=0..3600000");
  {
    std::set<std::string> item_ids;
    std::set<std::string> requirement_ids;
    bool any_toy = false, any_non_toy = false;
    for (const ImportBatchItem& item : items) {
      if (item.item_id.empty())
        return refuse("IMPORT_BATCH_ITEM_ID_EMPTY");
      if (!item_ids.insert(item.item_id).second)
        return refuse("IMPORT_BATCH_DUPLICATE_ITEM:" +
                      item.item_id);
      if (item.input.task.task_id != item.item_id)
        return refuse("IMPORT_BATCH_ITEM_TASK_MISMATCH:" +
                      item.item_id + ":" +
                      item.input.task.task_id);
      const std::string& req =
          item.input.task.candidate.requirement_id;
      if (!requirement_ids.insert(req).second)
        return refuse(
            "IMPORT_BATCH_THREADED_DUPLICATE_REQUIREMENT:" +
            req);
      if (item.input.toy_fixture_not_formal)
        any_toy = true;
      else
        any_non_toy = true;
    }
    if (any_toy && any_non_toy)
      return refuse("IMPORT_BATCH_MIXED_TOY_AND_FORMAL");
  }

  // Schedule order: priority desc, item_id asc (the
  // advance15/16/17 rule).
  std::vector<const ImportBatchItem*> order;
  for (const ImportBatchItem& item : items)
    order.push_back(&item);
  std::sort(order.begin(), order.end(),
            [](const ImportBatchItem* a,
               const ImportBatchItem* b) {
              if (a->input.priority != b->input.priority)
                return a->input.priority > b->input.priority;
              return a->item_id < b->item_id;
            });
  std::map<std::string, int> schedule_index;
  std::vector<std::string> schedule_order;
  for (std::size_t i = 0; i < order.size(); ++i) {
    schedule_index[order[i]->item_id] =
        static_cast<int>(i);
    schedule_order.push_back(order[i]->item_id);
  }
  const std::int64_t total =
      static_cast<std::int64_t>(items.size());

  std::mutex event_mutex;
  std::int64_t next_sequence = 1;
  auto emit = [&](const std::string& item_id,
                  ImportBatchProgressKind kind,
                  const std::string& detail,
                  std::int64_t completed) {
    ImportBatchProgressEvent e;
    // One lock across recording + callback: callbacks
    // never run concurrently and observe strict
    // sequence order. A callback must not re-enter the
    // batch (documented on the config).
    std::lock_guard<std::mutex> lock(event_mutex);
    e.sequence = next_sequence++;
    e.item_id = item_id;
    e.kind = kind;
    e.schedule_index = schedule_index[item_id];
    e.completed = completed;
    e.total = total;
    e.fraction =
        completed >= 0
            ? static_cast<double>(completed) /
                  static_cast<double>(total)
            : -1.0;
    e.detail = detail;
    out.events.push_back(e);
    ++out.event_kind_counts
          [import_batch_progress_kind_name(kind)];
    if (cfg.on_event) {
      try {
        cfg.on_event(e);
      } catch (const std::exception& ex) {
        out.event_callback_errors.push_back(
            std::string(
                "IMPORT_BATCH_EVENT_CALLBACK_THREW:") +
            ex.what());
      } catch (...) {
        out.event_callback_errors.push_back(
            "IMPORT_BATCH_EVENT_CALLBACK_THREW:unknown");
      }
    }
  };

  for (const ImportBatchItem* item : order)
    emit(item->item_id, ImportBatchProgressKind::Queued,
         "priority=" +
             std::to_string(item->input.priority),
         -1);

  ImportBatchCancellableConfig pool_cfg = cfg.batch;
  const auto user_start = cfg.batch.job_start_observer;
  const auto user_checkpoint =
      cfg.batch.checkpoint_observer;
  pool_cfg.job_start_observer =
      [&](const std::string& item_id) {
        emit(item_id, ImportBatchProgressKind::Started,
             "started", -1);
        if (user_start) user_start(item_id);
      };
  pool_cfg.checkpoint_observer =
      [&](const std::string& item_id, const char* phase) {
        emit(item_id, ImportBatchProgressKind::Progress,
             phase != nullptr ? phase : "", -1);
        if (user_checkpoint)
          user_checkpoint(item_id, phase);
      };

  out.batch = run_import_batch_cancellable(
      items, pool_cfg, std::move(requirements));
  out.formal_assets_present =
      out.batch.formal_assets_present;

  // Terminal flush in schedule order (deterministic
  // summary under concurrency). On a pool-level
  // refusal after QUEUED, every item fails by that
  // named error and the stream stays valid.
  std::map<std::string,
           const ImportBatchCancellableItemResult*>
      by_id;
  for (const ImportBatchCancellableItemResult& r :
       out.batch.items)
    by_id[r.base.item_id] = &r;
  std::int64_t completed = 0;
  for (const std::string& id : schedule_order) {
    ++completed;
    ImportBatchProgressKind kind =
        ImportBatchProgressKind::Failed;
    std::string detail;
    if (!out.batch.ok()) {
      kind = ImportBatchProgressKind::Failed;
      detail = out.batch.error;
    } else {
      const ImportBatchCancellableItemResult& r =
          *by_id[id];
      switch (r.outcome) {
        case ImportBatchJobOutcome::Cancelled:
          kind = ImportBatchProgressKind::Cancelled;
          detail = r.outcome_error;
          break;
        case ImportBatchJobOutcome::TimedOut:
          kind = ImportBatchProgressKind::Timeout;
          detail = r.outcome_error;
          break;
        case ImportBatchJobOutcome::Completed:
          if (!r.exception_error.empty()) {
            kind = ImportBatchProgressKind::Failed;
            detail = r.exception_error;
          } else if (r.base.result.ok()) {
            kind = ImportBatchProgressKind::Done;
            detail = "ok";
          } else {
            kind = ImportBatchProgressKind::Failed;
            detail = r.base.result.error;
          }
          break;
      }
    }
    out.terminal_by_item.emplace_back(
        id, import_batch_progress_kind_name(kind));
    emit(id, kind, detail, completed);
  }
  if (!out.batch.ok()) out.error = out.batch.error;

  out.stream_validation_error =
      validate_import_batch_progress_events(
          out.events, schedule_order);

  std::uint64_t h = kHashSeed;
  for (const auto& [id, kind] : out.terminal_by_item) {
    h = hash_str(h, id);
    h = hash_str(h, kind);
  }
  // Terminal details in schedule order (from events).
  for (const std::string& id : schedule_order)
    for (const ImportBatchProgressEvent& e : out.events)
      if (e.item_id == id &&
          import_batch_progress_is_terminal(e.kind))
        h = hash_str(h, e.detail);
  for (const auto& [kind, count] :
       out.event_kind_counts) {
    // Live kinds (STARTED/PROGRESS) counts are
    // deterministic per outcome path; QUEUED/terminal
    // counts are schedule-fixed. All are hashed.
    h = hash_str(h, kind);
    h = hash_mix(h, static_cast<std::uint64_t>(count));
  }
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.formal_assets_present));
  out.summary_hash = h;
  return out;
}

}  // namespace wf::milestone
