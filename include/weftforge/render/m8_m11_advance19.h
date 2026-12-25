// Shuttleforge M8-M11 advance, nineteenth cut
// (2026-12-26, based on advance18). Data-layer pieces
// only:
//
//  M9+: auto-profile real-encode verification --
//      verify_auto_encode_observation() checks one
//      measured encode (worst sliding-1s window, PSNR
//      vs source, average bitrate) against the
//      advance18 auto resolution that selected its
//      profile. Window verdict is measured-only:
//      MEASURED_WITHIN_CAP never upgrades
//      guarantees_window_cap (tight_2p5m bound
//      3360000 > 3000000 cap stays false even when
//      this content measures under the cap), and
//      MEASURED_OVER_CAP is reported, not repaired.
//      PSNR is classified against the recommender's
//      expected interval as BELOW / WITHIN / ABOVE
//      (above is better than the anchor content, not
//      a failure; the interval is an estimate, never
//      a guarantee). Default profile unchanged; no
//      hardware encode, real GPU NOT_VERIFIED. The
//      real run feeding this lives in
//      tools/m9_auto_encode_verify_demo.cpp +
//      tools/m9_capture_chain.sh (M9_PROFILE=auto).
//
//  M10+: full-film multi-track SVG --
//      build_full_film_multitrack_svg() wires the
//      advance14/15 full-film offset series into the
//      advance18 multi-track document: dissolve-span
//      bands come from the document's own dissolve
//      tracks (exact authored windows, labelled
//      from->to) and cut-point markers from its hard
//      cuts (at_s > 0, labelled with the incoming
//      shot). Document validation, series, downsample
//      and multi-track refusals propagate by name with
//      no partial document. Pure file output, not a
//      web runtime; real vsync/GPU/audio NOT_VERIFIED.
//
//  AICL+: selection/focus state model over the
//      advance18 incremental widget tree --
//      AiclWidgetSelectionFocus owns selected/focused
//      row ids on top of AiclWidgetTreeIncremental.
//      On apply(): a selected row that survives the
//      diff (changed/reordered included) keeps the
//      selection; a removed selected row clears it
//      (named event, never silently re-targeted). A
//      removed focused row moves focus to the next
//      surviving row in the old order, else the
//      previous, else none (named event). Focus
//      movement is bounded, no wrap: moving past
//      either end, a zero delta, an overshooting
//      delta, moving in an empty panel, and selecting
//      or focusing an unknown/empty id are named
//      refusals leaving state intact. Every state
//      carries a consistency hash over tree hash +
//      selection + focus + row order, and the tree
//      must hash-match a full bind_aicl_panel_widgets
//      rebuild of the same rows+selection+last diff.
//      Pure data, no GUI window, nothing executed;
//      A3 online channel still needs owner
//      authorization, not done; nothing here widens
//      AiPolicy.
//
//  M11+: progress event stream console text snapshot
//      -- render_import_batch_progress_text() renders
//      an advance18 ImportBatchProgressReport as
//      fixed-width terminal text: header, separator,
//      one line per event in sequence order (seq /
//      item / named kind / progress bar+count /
//      detail), and a footer with kind counts and
//      formal_assets_present. Every line is exactly
//      the configured byte width: short fields are
//      space-padded, overlong item/detail/footer text
//      is truncated to fit with a trailing "...",
//      control bytes fold to '.' so an event can
//      never break the one-line-per-event shape.
//      Live events show "--/total --%"; terminal
//      events show completed/total and percent. The
//      stream is validated first (advance18
//      validator); an invalid stream or an out-of-
//      range width is a named refusal with no partial
//      text. Deterministic for a given report.
//      formal_assets_present == 0 assertion retained
//      for toy batches (footer + optional named
//      refusal when expect_formal_assets_zero).
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance18.h"

namespace wf::milestone {

namespace advance19_detail {
inline std::string fmt_fixed(double v, int decimals) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", decimals, v);
  return buf;
}
inline const char* bool_name(bool b) {
  return b ? "true" : "false";
}
// Fold control bytes so rendered text stays one line
// per record; other bytes (incl. UTF-8) pass through.
inline std::string fold_controls(const std::string& s) {
  std::string out = s;
  for (char& c : out) {
    const unsigned char u = static_cast<unsigned char>(c);
    if (u < 0x20 || u == 0x7f) c = '.';
  }
  return out;
}
// Fit to exactly `width` bytes: truncate with a
// trailing "..." when overlong (width >= 4), else
// space-pad on the right.
inline std::string fit_width(const std::string& s,
                             std::size_t width) {
  const std::string folded = fold_controls(s);
  if (folded.size() > width) {
    if (width <= 3) return folded.substr(0, width);
    return folded.substr(0, width - 3) + "...";
  }
  return folded + std::string(width - folded.size(), ' ');
}
}  // namespace advance19_detail

// ============================ M9+ ===========================
// Verify one measured auto-profile encode against the
// resolution that selected its profile.
struct AutoEncodeObservation {
  std::int64_t measured_worst_window_bps = 0;
  double measured_psnr_db = 0.0;  // vs source frames
  std::int64_t measured_avg_bps = 0;
  std::int64_t frames = 0;
  int width = 0;
  int height = 0;
};

struct AutoEncodeVerification {
  std::string error;  // "" when inputs were verifiable
  std::string profile_name;
  std::string complexity_band;
  std::int64_t window_cap_bps = 0;
  std::int64_t window_bound_bps = 0;
  // Copied from the resolution, never upgraded by a
  // measured pass (tight bound 3.36M > 3.0M cap: false).
  bool guarantees_window_cap = false;
  std::int64_t measured_worst_window_bps = 0;
  bool window_within_cap = false;  // measured, this run
  double measured_psnr_db = 0.0;
  double expected_psnr_low_db = 0.0;
  double expected_psnr_high_db = 0.0;
  // "BELOW_EXPECTED_INTERVAL" / "WITHIN_EXPECTED_
  // INTERVAL" / "ABOVE_EXPECTED_INTERVAL".
  std::string psnr_verdict;
  std::int64_t measured_avg_bps = 0;
  std::int64_t target_bitrate_bps = 0;
  // Window within cap AND PSNR not below the expected
  // interval. A measured verdict for this content
  // only; not a guarantee for other content.
  bool recommendation_held = false;
  std::vector<std::string> lines;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline AutoEncodeVerification
verify_auto_encode_observation(
    const CaptureProfileModeResult& resolved,
    const AutoEncodeObservation& obs) {
  using namespace advance17_detail;
  using advance19_detail::bool_name;
  using advance19_detail::fmt_fixed;
  AutoEncodeVerification out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    return out;
  };
  if (!resolved.ok())
    return refuse("M9_AUTO_VERIFY_RESOLUTION_FAILED:" +
                  resolved.error);
  if (resolved.mode_effective != "auto" ||
      !resolved.has_recommendation)
    return refuse(
        "M9_AUTO_VERIFY_NOT_AUTO:mode_effective=" +
        resolved.mode_effective +
        " (verification is for auto-selected profiles; "
        "explicit/default encodes keep the chain's own "
        "window gate)");
  if (obs.measured_worst_window_bps <= 0)
    return refuse("M9_AUTO_VERIFY_WINDOW_INVALID:" +
                  std::to_string(
                      obs.measured_worst_window_bps));
  if (!std::isfinite(obs.measured_psnr_db) ||
      obs.measured_psnr_db <= 0.0)
    return refuse("M9_AUTO_VERIFY_PSNR_INVALID:" +
                  fmt_fixed(obs.measured_psnr_db, 4));
  if (obs.measured_avg_bps <= 0)
    return refuse("M9_AUTO_VERIFY_AVG_INVALID:" +
                  std::to_string(obs.measured_avg_bps));
  if (obs.frames <= 0 || obs.width <= 0 || obs.height <= 0)
    return refuse(
        "M9_AUTO_VERIFY_SHAPE_INVALID:frames=" +
        std::to_string(obs.frames) + ":size=" +
        std::to_string(obs.width) + "x" +
        std::to_string(obs.height));

  const VbvProfileRecommendation& r = resolved.recommendation;
  out.profile_name = resolved.profile_name;
  out.complexity_band = r.complexity_band;
  out.window_cap_bps = resolved.window_cap_bps;
  out.window_bound_bps = resolved.window_bound_bps;
  out.guarantees_window_cap = resolved.guarantees_window_cap;
  out.measured_worst_window_bps =
      obs.measured_worst_window_bps;
  out.window_within_cap =
      obs.measured_worst_window_bps <= out.window_cap_bps;
  out.measured_psnr_db = obs.measured_psnr_db;
  out.expected_psnr_low_db = r.expected_psnr_low_db;
  out.expected_psnr_high_db = r.expected_psnr_high_db;
  out.psnr_verdict =
      obs.measured_psnr_db < r.expected_psnr_low_db
          ? "BELOW_EXPECTED_INTERVAL"
          : (obs.measured_psnr_db > r.expected_psnr_high_db
                 ? "ABOVE_EXPECTED_INTERVAL"
                 : "WITHIN_EXPECTED_INTERVAL");
  out.measured_avg_bps = obs.measured_avg_bps;
  out.target_bitrate_bps = resolved.entry.profile.bitrate_bps;
  out.recommendation_held =
      out.window_within_cap &&
      out.psnr_verdict != "BELOW_EXPECTED_INTERVAL";

  out.lines.push_back(
      "M9_AUTO_VERIFY profile=" + out.profile_name +
      " band=" + out.complexity_band + " frames=" +
      std::to_string(obs.frames) + " size=" +
      std::to_string(obs.width) + "x" +
      std::to_string(obs.height) +
      " measured_worst_window_bps=" +
      std::to_string(out.measured_worst_window_bps) +
      " window_cap_bps=" +
      std::to_string(out.window_cap_bps) +
      " window_bound_bps=" +
      std::to_string(out.window_bound_bps) +
      " window_verdict=" +
      (out.window_within_cap ? "MEASURED_WITHIN_CAP"
                             : "MEASURED_OVER_CAP") +
      " guarantees_window_cap=" +
      bool_name(out.guarantees_window_cap));
  out.lines.push_back(
      "M9_AUTO_VERIFY_PSNR profile=" + out.profile_name +
      " measured_psnr_db=" +
      fmt_fixed(out.measured_psnr_db, 2) +
      " expected_low_db=" +
      fmt_fixed(out.expected_psnr_low_db, 2) +
      " expected_high_db=" +
      fmt_fixed(out.expected_psnr_high_db, 2) +
      " psnr_verdict=" + out.psnr_verdict +
      " measured_avg_bps=" +
      std::to_string(out.measured_avg_bps) +
      " target_bitrate_bps=" +
      std::to_string(out.target_bitrate_bps) +
      " recommendation_held=" +
      bool_name(out.recommendation_held));
  out.lines.push_back(
      std::string("M9_AUTO_VERIFY_NOTE profile=") +
      out.profile_name +
      (out.guarantees_window_cap
           ? " note=\"VBV bound fits the cap; window "
             "guaranteed by bucket bound, measured "
             "window confirms this run\""
           : " note=\"VBV bound exceeds the cap; "
             "guarantees_window_cap=false stands -- a "
             "measured window within cap on this "
             "content is not a guarantee for other "
             "content\""));

  std::uint64_t h = kHashSeed;
  h = hash_mix(h, resolved.hash);
  h = hash_str(h, out.psnr_verdict);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.measured_worst_window_bps));
  h = hash_double_milli(h, out.measured_psnr_db);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.measured_avg_bps));
  h = hash_mix(h, out.window_within_cap ? 1u : 2u);
  h = hash_mix(h, out.guarantees_window_cap ? 3u : 4u);
  h = hash_mix(h, out.recommendation_held ? 5u : 6u);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// Full-film document -> multi-track offset SVG.
struct FullFilmMultitrackSvg {
  std::string error;  // "" when svg is a full document
  AvOffsetSvgMultiTrack svg_result;
  std::vector<AvDissolveSpan> dissolve_spans;
  std::vector<AvCutPoint> cut_points;
  double duration_s = 0.0;
  double drift_ppm = 0.0;
  std::int64_t hard_cuts = 0;
  std::int64_t dissolve_transitions = 0;
  std::int64_t sample_count = 0;
  std::int64_t point_count = 0;
  double overall_p95_abs_ms = 0.0;
  double dissolve_p95_abs_ms = 0.0;
  double cut_p95_abs_ms = 0.0;
  std::uint64_t series_hash = 0;
  std::uint64_t hash = 0;  // svg hash + series hash
  bool ok() const { return error.empty(); }
};

// Dissolve bands are the document tracks' exact
// authored windows; cut markers are its hard cuts at
// at_s > 0 (the opening shot at 0 is not a cut).
// Named refusals propagate: document validation,
// full-film series, downsample, and every advance18
// multi-track refusal (overlapping spans, duplicate
// cut times, ...), no partial document. The full-film
// layer itself requires both transition kinds
// (FULL_FILM_NO_HARD_CUT / FULL_FILM_NO_DISSOLVE), so
// an empty-track document cannot reach the renderer
// through this builder.
inline FullFilmMultitrackSvg build_full_film_multitrack_svg(
    const DissolveDocument& doc,
    const FullFilmAlignConfig& cfg, int target_points,
    const AvOffsetSvgConfig& base_cfg) {
  using namespace advance17_detail;
  FullFilmMultitrackSvg out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.svg_result = AvOffsetSvgMultiTrack{};
    out.svg_result.error = error;
    return out;
  };
  const std::string doc_error = doc.validate();
  if (!doc_error.empty())
    return refuse("M10_FULLFILM_MULTITRACK_DOC_INVALID:" +
                  doc_error);
  const FullFilmOffsetSeries series =
      build_full_film_offset_series(doc, cfg);
  if (!series.ok()) return refuse(series.error);
  const AvOffsetSeriesViz viz =
      downsample_av_offset_series(series.samples,
                                  target_points);
  if (!viz.ok()) return refuse(viz.error);

  for (const DissolveTrack& t : doc.tracks) {
    AvDissolveSpan span;
    span.t_start_s = t.window_start();
    span.t_end_s = t.window_end();
    span.label = "dissolve " + t.from_shot + "->" +
                 t.to_shot;
    out.dissolve_spans.push_back(std::move(span));
  }
  std::sort(out.dissolve_spans.begin(),
            out.dissolve_spans.end(),
            [](const AvDissolveSpan& a,
               const AvDissolveSpan& b) {
              return a.t_start_s < b.t_start_s;
            });
  for (const CameraCut& c : doc.cuts) {
    if (c.transition != CutTransition::Hard) continue;
    if (c.at_s <= 0.0) continue;  // opening shot
    AvCutPoint cut;
    cut.t_s = c.at_s;
    cut.label = "cut " + c.shot;
    out.cut_points.push_back(std::move(cut));
  }
  std::sort(out.cut_points.begin(), out.cut_points.end(),
            [](const AvCutPoint& a, const AvCutPoint& b) {
              return a.t_s < b.t_s;
            });

  AvOffsetSvgMultiTrackConfig svg_cfg;
  svg_cfg.base = base_cfg;
  svg_cfg.dissolve_spans = out.dissolve_spans;
  svg_cfg.cut_points = out.cut_points;
  svg_cfg.dissolve_legend = "dissolve span";
  svg_cfg.cut_legend = "hard cut";
  out.svg_result =
      av_offset_series_svg_multitrack(viz, svg_cfg);
  if (!out.svg_result.ok())
    return refuse(out.svg_result.error);

  const FullFilmAlignReport& r = series.report;
  out.duration_s = r.duration_s;
  out.drift_ppm = r.drift_ppm;
  out.hard_cuts = r.hard_cuts;
  out.dissolve_transitions = r.dissolve_transitions;
  out.sample_count =
      static_cast<std::int64_t>(series.samples.size());
  out.point_count =
      static_cast<std::int64_t>(viz.points.size());
  out.overall_p95_abs_ms = r.presentation.overall.p95_abs_ms;
  out.dissolve_p95_abs_ms =
      r.presentation.dissolve.p95_abs_ms;
  out.cut_p95_abs_ms = r.cut.p95_abs_ms;
  out.series_hash = series.hash;
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.svg_result.hash);
  h = hash_mix(h, series.hash);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.dissolve_spans.size()));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.cut_points.size()));
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Selection/focus state over the incremental tree.
struct AiclSelectionFocusResult {
  std::string error;  // "" when the op applied
  std::string op;     // RESET/SELECT/CLEAR_SELECTION/
                      // FOCUS/MOVE_FOCUS/APPLY
  std::string selected_id;  // after the op ("" = none)
  std::string focused_id;   // after the op ("" = none)
  // Named state events, e.g.
  // "SELECTION_KEPT:script:hud",
  // "SELECTION_CLEARED_REMOVED:script:ai",
  // "FOCUS_MOVED_REMOVED:script:ai->script:net",
  // "FOCUS_CLEARED_REMOVED:script:ai",
  // "SELECTED:script:hud", "FOCUSED:script:net".
  std::vector<std::string> events;
  // Apply only: the advance18 incremental result.
  bool has_incremental = false;
  AiclWidgetIncrementalResult incremental;
  // Tree hash-matches a full rebuild of the same
  // rows+selection+last diff (asserted every op).
  bool matches_full_rebuild = false;
  std::uint64_t tree_hash = 0;
  std::uint64_t full_rebuild_hash = 0;
  // Consistency hash: tree + selection + focus + order.
  std::uint64_t state_hash = 0;
  bool ok() const { return error.empty(); }
};

class AiclWidgetSelectionFocus {
 public:
  AiclSelectionFocusResult reset(
      const std::vector<AiclPanelRow>& rows,
      const std::string& selected_id = "",
      const std::string& focused_id = "") {
    AiclSelectionFocusResult out;
    out.op = "RESET";
    auto refuse = [this, &out](const std::string& error) {
      out.error = error;
      out.selected_id = selected_id_;
      out.focused_id = focused_id_;
      return out;
    };
    std::set<std::string> ids;
    for (const AiclPanelRow& r : rows) ids.insert(r.id);
    if (!selected_id.empty() && ids.count(selected_id) == 0)
      return refuse("AICL_SELECTION_UNKNOWN_ROW:" +
                    selected_id);
    if (!focused_id.empty() && ids.count(focused_id) == 0)
      return refuse("AICL_FOCUS_UNKNOWN_ROW:" + focused_id);
    AiclWidgetTreeIncremental fresh;
    AiclWidgetIncrementalResult seeded =
        fresh.reset(rows, selected_id);
    if (!seeded.ok()) return refuse(seeded.error);
    incremental_ = std::move(fresh);
    rows_ = rows;
    order_.clear();
    for (const AiclPanelRow& r : rows)
      order_.push_back(r.id);
    selected_id_ = selected_id;
    focused_id_ = focused_id;
    tree_ = seeded.tree;
    has_last_diff_ = false;
    last_diff_ = AiclPanelPollDiff{};
    seeded_ = true;
    out.has_incremental = true;
    out.incremental = seeded;
    if (!selected_id.empty())
      out.events.push_back("SELECTED:" + selected_id);
    if (!focused_id.empty())
      out.events.push_back("FOCUSED:" + focused_id);
    return finish(out);
  }

  // Consume one poll diff. Selection/focus survival is
  // resolved against next_rows before the incremental
  // apply (which needs the surviving selection); on
  // any refusal nothing commits.
  AiclSelectionFocusResult apply(
      const AiclPanelPollDiff& diff,
      const std::vector<AiclPanelRow>& next_rows) {
    AiclSelectionFocusResult out;
    out.op = "APPLY";
    auto refuse = [this, &out](const std::string& error) {
      out.error = error;
      out.selected_id = selected_id_;
      out.focused_id = focused_id_;
      out.events.clear();
      return out;
    };
    if (!seeded_)
      return refuse(
          "AICL_SELECTION_FOCUS_NOT_SEEDED:"
          "reset() a snapshot before apply()");
    std::set<std::string> next_ids;
    for (const AiclPanelRow& r : next_rows)
      next_ids.insert(r.id);

    std::string next_selected = selected_id_;
    if (!selected_id_.empty()) {
      if (next_ids.count(selected_id_) != 0) {
        out.events.push_back("SELECTION_KEPT:" +
                             selected_id_);
      } else {
        out.events.push_back("SELECTION_CLEARED_REMOVED:" +
                             selected_id_);
        next_selected.clear();
      }
    } else {
      out.events.push_back("SELECTION_NONE");
    }

    std::string next_focused = focused_id_;
    if (!focused_id_.empty()) {
      if (next_ids.count(focused_id_) != 0) {
        out.events.push_back("FOCUS_KEPT:" + focused_id_);
      } else {
        // Next surviving row in the old order, else
        // the previous surviving row, else none.
        std::string moved;
        const auto pos = std::find(order_.begin(),
                                   order_.end(),
                                   focused_id_);
        if (pos != order_.end()) {
          for (auto it = pos + 1; it != order_.end();
               ++it)
            if (next_ids.count(*it) != 0) {
              moved = *it;
              break;
            }
          if (moved.empty())
            for (auto it = pos; it != order_.begin();) {
              --it;
              if (next_ids.count(*it) != 0) {
                moved = *it;
                break;
              }
            }
        }
        if (!moved.empty()) {
          out.events.push_back("FOCUS_MOVED_REMOVED:" +
                               focused_id_ + "->" + moved);
          next_focused = moved;
        } else {
          out.events.push_back("FOCUS_CLEARED_REMOVED:" +
                               focused_id_);
          next_focused.clear();
        }
      }
    } else {
      out.events.push_back("FOCUS_NONE");
    }

    AiclWidgetIncrementalResult applied =
        incremental_.apply(diff, next_rows, next_selected);
    if (!applied.ok()) return refuse(applied.error);
    rows_ = next_rows;
    order_.clear();
    for (const AiclPanelRow& r : next_rows)
      order_.push_back(r.id);
    selected_id_ = next_selected;
    focused_id_ = next_focused;
    tree_ = applied.tree;
    last_diff_ = diff;
    has_last_diff_ = true;
    out.has_incremental = true;
    out.incremental = applied;
    return finish(out);
  }

  AiclSelectionFocusResult select(const std::string& id) {
    AiclSelectionFocusResult out;
    out.op = "SELECT";
    auto refuse = [this, &out](const std::string& error) {
      out.error = error;
      out.selected_id = selected_id_;
      out.focused_id = focused_id_;
      return out;
    };
    if (!seeded_)
      return refuse("AICL_SELECTION_FOCUS_NOT_SEEDED");
    if (id.empty())
      return refuse(
          "AICL_SELECTION_EMPTY_ID:"
          "use clear_selection() to clear");
    if (!known(id))
      return refuse("AICL_SELECTION_UNKNOWN_ROW:" + id);
    const AiclWidgetTree rebuilt = rebuild(id);
    if (!rebuilt.ok()) return refuse(rebuilt.error);
    selected_id_ = id;
    tree_ = rebuilt;
    out.events.push_back("SELECTED:" + id);
    return finish(out);
  }

  AiclSelectionFocusResult clear_selection() {
    AiclSelectionFocusResult out;
    out.op = "CLEAR_SELECTION";
    if (!seeded_) {
      out.error = "AICL_SELECTION_FOCUS_NOT_SEEDED";
      return out;
    }
    const AiclWidgetTree rebuilt = rebuild("");
    if (!rebuilt.ok()) {
      out.error = rebuilt.error;
      out.selected_id = selected_id_;
      out.focused_id = focused_id_;
      return out;
    }
    out.events.push_back(selected_id_.empty()
                             ? "SELECTION_NONE"
                             : "SELECTION_CLEARED:" +
                                   selected_id_);
    selected_id_.clear();
    tree_ = rebuilt;
    return finish(out);
  }

  AiclSelectionFocusResult focus(const std::string& id) {
    AiclSelectionFocusResult out;
    out.op = "FOCUS";
    auto refuse = [this, &out](const std::string& error) {
      out.error = error;
      out.selected_id = selected_id_;
      out.focused_id = focused_id_;
      return out;
    };
    if (!seeded_)
      return refuse("AICL_SELECTION_FOCUS_NOT_SEEDED");
    if (id.empty())
      return refuse("AICL_FOCUS_EMPTY_ID");
    if (!known(id))
      return refuse("AICL_FOCUS_UNKNOWN_ROW:" + id);
    focused_id_ = id;
    out.events.push_back("FOCUSED:" + id);
    return finish(out);
  }

  // Bounded focus movement in row order, no wrap.
  // From no focus, a positive delta focuses the first
  // row and a negative delta the last (the delta
  // magnitude then counts from that entry row only
  // when |delta| == 1; larger magnitudes are refused
  // as overshoot so movement is never guessed).
  AiclSelectionFocusResult move_focus(std::int64_t delta) {
    AiclSelectionFocusResult out;
    out.op = "MOVE_FOCUS";
    auto refuse = [this, &out](const std::string& error) {
      out.error = error;
      out.selected_id = selected_id_;
      out.focused_id = focused_id_;
      return out;
    };
    if (!seeded_)
      return refuse("AICL_SELECTION_FOCUS_NOT_SEEDED");
    if (delta == 0)
      return refuse("AICL_FOCUS_MOVE_ZERO_DELTA");
    if (order_.empty())
      return refuse("AICL_FOCUS_MOVE_EMPTY_PANEL");
    const std::int64_t n =
        static_cast<std::int64_t>(order_.size());
    std::int64_t index = -1;
    if (focused_id_.empty()) {
      if (delta > 1 || delta < -1)
        return refuse(
            "AICL_FOCUS_MOVE_OUT_OF_RANGE:delta=" +
            std::to_string(delta) +
            ":from=none:rows=" + std::to_string(n));
      index = delta > 0 ? 0 : n - 1;
      out.events.push_back("FOCUS_ENTERED:" +
                           order_[static_cast<std::size_t>(
                               index)]);
    } else {
      const auto pos = std::find(order_.begin(),
                                 order_.end(),
                                 focused_id_);
      const std::int64_t cur =
          pos == order_.end()
              ? -1
              : static_cast<std::int64_t>(pos -
                                          order_.begin());
      if (cur < 0)  // cannot happen: focus is tracked
        return refuse("AICL_FOCUS_STATE_INCONSISTENT:" +
                      focused_id_);
      index = cur + delta;
      if (index < 0) {
        if (cur == 0)
          return refuse("AICL_FOCUS_AT_START:" +
                        focused_id_);
        return refuse(
            "AICL_FOCUS_MOVE_OUT_OF_RANGE:delta=" +
            std::to_string(delta) + ":from=" +
            focused_id_ + ":rows=" + std::to_string(n));
      }
      if (index >= n) {
        if (cur == n - 1)
          return refuse("AICL_FOCUS_AT_END:" +
                        focused_id_);
        return refuse(
            "AICL_FOCUS_MOVE_OUT_OF_RANGE:delta=" +
            std::to_string(delta) + ":from=" +
            focused_id_ + ":rows=" + std::to_string(n));
      }
      out.events.push_back(
          "FOCUS_MOVED:" + focused_id_ + "->" +
          order_[static_cast<std::size_t>(index)]);
    }
    focused_id_ =
        order_[static_cast<std::size_t>(index)];
    return finish(out);
  }

  bool seeded() const { return seeded_; }
  const std::string& selected_id() const {
    return selected_id_;
  }
  const std::string& focused_id() const {
    return focused_id_;
  }
  const std::vector<std::string>& order() const {
    return order_;
  }
  const AiclWidgetTree& tree() const { return tree_; }
  std::uint64_t state_hash() const {
    return compute_state_hash();
  }

 private:
  bool known(const std::string& id) const {
    return std::find(order_.begin(), order_.end(), id) !=
           order_.end();
  }
  // Full rebuild of the current rows with the given
  // selection and the last applied diff's markers.
  AiclWidgetTree rebuild(const std::string& selected) const {
    return bind_aicl_panel_widgets(
        rows_, selected,
        has_last_diff_ ? &last_diff_ : nullptr);
  }
  std::uint64_t compute_state_hash() const {
    using namespace advance17_detail;
    std::uint64_t h = kHashSeed;
    h = hash_mix(h, tree_.hash);
    h = hash_str(h, selected_id_);
    h = hash_str(h, focused_id_);
    h = hash_mix(h, order_.size());
    for (const std::string& id : order_) h = hash_str(h, id);
    return h;
  }
  // Fill result identity fields and assert the tree
  // hash-matches a full rebuild; divergence is a
  // named refusal (state already committed by the
  // caller only along paths that rebuilt/applied
  // through the checked binders, so this is a guard).
  AiclSelectionFocusResult finish(
      AiclSelectionFocusResult out) {
    const AiclWidgetTree full = rebuild(selected_id_);
    out.selected_id = selected_id_;
    out.focused_id = focused_id_;
    out.tree_hash = tree_.hash;
    out.full_rebuild_hash = full.hash;
    out.matches_full_rebuild =
        full.ok() && tree_.hash == full.hash &&
        tree_.node_count == full.node_count &&
        tree_.button_count == full.button_count;
    out.state_hash = compute_state_hash();
    if (!out.matches_full_rebuild)
      out.error =
          "AICL_SELECTION_FOCUS_DIVERGED:tree_hash=" +
          std::to_string(tree_.hash) +
          ":full_rebuild_hash=" +
          std::to_string(full.hash);
    return out;
  }

  bool seeded_ = false;
  AiclWidgetTreeIncremental incremental_;
  std::vector<AiclPanelRow> rows_;
  std::vector<std::string> order_;
  std::string selected_id_;
  std::string focused_id_;
  AiclWidgetTree tree_;
  AiclPanelPollDiff last_diff_;
  bool has_last_diff_ = false;
};

// ============================ M11+ ==========================
// Progress event stream -> fixed-width console text.
inline constexpr int kImportBatchProgressTextMinWidth = 64;
inline constexpr int kImportBatchProgressTextMaxWidth = 240;

struct ImportBatchProgressTextConfig {
  int width = 100;  // bytes per line, 64..240
  // Toy-batch assertion: refuse by name when the
  // report carries formal assets.
  bool expect_formal_assets_zero = false;
};

struct ImportBatchProgressText {
  std::string error;  // "" when text is a full snapshot
  std::string text;   // empty on refusal, never partial
  std::int64_t line_count = 0;
  std::int64_t event_count = 0;
  int formal_assets_present = 0;
  std::uint64_t hash = 0;  // FNV-1a over text bytes
  bool ok() const { return error.empty(); }
};

// Layout (byte columns, single-space separators):
//   SEQ(5, right) ITEM(20) KIND(10) PROGRESS(22)
//   DETAIL(rest)
// PROGRESS is "[########] cc/tt ppp%" for terminal
// events and "[--------] --/tt --%" for live ones
// (completed unknown until the schedule-order flush).
// Header, separator and footer follow the same width.
inline ImportBatchProgressText
render_import_batch_progress_text(
    const ImportBatchProgressReport& report,
    const ImportBatchProgressTextConfig& cfg = {}) {
  using advance19_detail::fit_width;
  ImportBatchProgressText out;
  out.formal_assets_present = report.formal_assets_present;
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
  // Schedule order = QUEUED emission order.
  std::vector<std::string> schedule_order;
  for (const ImportBatchProgressEvent& e : report.events)
    if (e.kind == ImportBatchProgressKind::Queued)
      schedule_order.push_back(e.item_id);
  const std::string validation =
      validate_import_batch_progress_events(
          report.events, schedule_order);
  if (!validation.empty())
    return refuse("IMPORT_BATCH_TEXT_STREAM_INVALID:" +
                  validation);

  const std::size_t width =
      static_cast<std::size_t>(cfg.width);
  const std::size_t detail_width = width - (5 + 1 + 20 + 1 +
                                            10 + 1 + 22 + 1);
  std::vector<std::string> lines;
  lines.push_back(fit_width(
      "  SEQ " + fit_width("ITEM", 20) + " " +
          fit_width("KIND", 10) + " " +
          fit_width("PROGRESS", 22) + " DETAIL",
      width));
  lines.push_back(std::string(width, '-'));
  for (const ImportBatchProgressEvent& e : report.events) {
    char seq[32];
    std::snprintf(seq, sizeof(seq), "%5lld",
                  static_cast<long long>(e.sequence));
    std::string progress;
    if (import_batch_progress_is_terminal(e.kind)) {
      const int filled =
          e.total > 0
              ? static_cast<int>(e.completed * 8 / e.total)
              : 0;
      char buf[64];
      std::snprintf(
          buf, sizeof(buf), "[%s%s] %2lld/%2lld %3.0f%%",
          std::string(static_cast<std::size_t>(filled),
                      '#')
              .c_str(),
          std::string(
              static_cast<std::size_t>(8 - filled), '-')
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
    lines.push_back(
        fit_width(std::string(seq) + " " +
                      fit_width(e.item_id, 20) + " " +
                      fit_width(
                          import_batch_progress_kind_name(
                              e.kind),
                          10) +
                      " " + fit_width(progress, 22) + " " +
                      fit_width(detail, detail_width),
                  width));
  }
  std::string footer = "TOTAL " +
                       std::to_string(schedule_order.size());
  for (const auto& [kind, count] :
       report.event_kind_counts)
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
  out.event_count =
      static_cast<std::int64_t>(report.events.size());
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : out.text) {
    h ^= c;
    h *= 1099511628211ull;
  }
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
