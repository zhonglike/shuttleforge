// Shuttleforge M8-M11 advance, seventeenth cut
// (2026-12-26, based on advance16). Data-layer pieces
// only:
//
//  M9+: encode-profile auto-recommendation -- frame-
//      diff content-complexity statistics (mean/peak of
//      mean|frame diff|+0.01, the unit the capture
//      chain measured) plus a sliding-1s window cap go
//      in, one of the advance15 named profiles
//      (default_2m / tight_2p5m) comes out with an
//      expected-PSNR interval anchored to the measured
//      table below (static camera complexity ~1.0 ->
//      43.41dB @default_2m; beach pan/crop -> 43.02dB
//      @default_2m; camera motion complexity
//      3.35..6.79 -> 33.79dB @default_2m, 35.10dB
//      @tight_2p5m with observed worst window
//      2.830Mbps). The tight profile's VBV bound is
//      3.36Mbps > the 3.0Mbps cap: guarantees_window_
//      cap=false is spelled out on every tight
//      recommendation, the observed 2.830Mbps window
//      is labelled measured-on-that-content, never a
//      guarantee for other content. Callers that
//      require the window guarantee get default_2m
//      (bound 3.0M) or a named refusal when the cap is
//      below every bound. Intervals are estimates
//      anchored to the table, widened and flagged when
//      interpolating between measured bands or
//      extrapolating past them -- never guarantees.
//      Illegal statistics/caps are named refusals.
//      No hardware encode; real GPU NOT_VERIFIED.
//
//  M10+: full-film SVG report demo --
//      tools/m10_svg_fullfilm_demo.cpp drives the
//      advance14 full-film simulation, the advance15
//      offset series + peak-preserving downsample and
//      the advance16 SVG export end to end and writes
//      docs/reports/m8-m11-advance17-20261225/
//      m10_fullfilm_offset.svg. No real vsync / GPU /
//      audio device (NOT_VERIFIED beyond the model).
//
//  AICL+: editor GUI prototype data-binding layer --
//      advance12 AiclPanelRow rows (the same rows the
//      advance13 poll differ diffs and the advance14
//      console snapshot renders) bound to a pure-data
//      widget tree model: list/label/button nodes with
//      stable ids, text, status colour level,
//      selection, enabled state and named actions
//      (select row, jump to error file:line[:col]).
//      No window, no GUI toolkit, nothing executed:
//      an action is a named string a future GUI would
//      dispatch. Duplicate/empty row ids, unknown
//      selection, invalid jump targets and a failed
//      poll diff are named refusals; an empty panel
//      binds to an explicit empty-state label.
//      Deterministic hash over the tree. A3 online
//      channel still needs owner authorization, not
//      done; nothing here widens AiPolicy.
//
//  M11+: thread-pool batch cancellation + per-job
//      timeout -- the advance16 real bounded pool
//      (per-job pipeline instances, deterministic
//      schedule/summary order, sink replay after join)
//      plus a shareable cancellation token and a
//      per-job timeout. A job claimed after
//      cancellation is outcome CANCELLED and never
//      runs (observer and import both skipped); a
//      running job meets cooperative checkpoints
//      (JOB_START / PRE_IMPORT / POST_IMPORT) where
//      cancellation or an elapsed timeout stops it by
//      name before the import stage. Timeout and
//      cancellation are cooperative only, disclosed:
//      a job already inside the import call cannot be
//      preempted (std::thread has no safe kill), so a
//      post-import overrun is outcome TIMEOUT with the
//      produced result retained for diagnosis, and a
//      post-import cancellation leaves the completed
//      result standing, flagged. Cancelled/timed-out
//      jobs never count as succeeded or gate-passed.
//      Summary order and hash stay deterministic
//      (timing excluded). Toy-fixture batches report
//      formal_assets_present == 0 always.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance16.h"

namespace wf::milestone {

namespace advance17_detail {
inline std::uint64_t hash_mix(std::uint64_t h,
                              std::uint64_t v) {
  h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  return h;
}
inline std::uint64_t hash_str(std::uint64_t h,
                              const std::string& s) {
  for (unsigned char c : s) h = hash_mix(h, c);
  return hash_mix(h, 0xffu);
}
inline std::uint64_t hash_double_milli(std::uint64_t h,
                                       double v) {
  return hash_mix(h, static_cast<std::uint64_t>(
                         std::llround(v * 1000.0)));
}
inline constexpr std::uint64_t kHashSeed =
    1469598103934665603ull;
}  // namespace advance17_detail

// ============================ M9+ ===========================
// Encode-profile recommendation from measured data.
// Complexity unit: per-frame mean|pixel diff| + 0.01
// (the capture-chain measure; this layer consumes the
// statistics, it does not diff pixels itself).
inline constexpr const char* kVbvMeasuredTableSource =
    "docs/reports/M8_M11_ADVANCE_20261225.md M9 measured "
    "capture-chain runs (240f 640x360 libx264, PSNR vs "
    "source frames): advance11 beach pan/crop, advance12 "
    "static-camera rerender, advance13 camera-motion "
    "rerender, advance16 tight_2p5m same-frames chain; "
    "evidence dirs m8-m11-advance{11,12,13,16}-20261225/";

struct VbvMeasuredPoint {
  std::string scene;         // named measured content
  std::string profile_name;  // advance15 profile name
  double complexity_lo = 0.0;
  double complexity_hi = 0.0;
  // False when the reported complexity is a per-frame
  // range with no mean (beach pan): corroboration only,
  // never used as a complexity anchor.
  bool complexity_anchor_usable = true;
  double psnr_avg_db = 0.0;
  std::int64_t observed_worst_window_bps = 0;
  std::string source;  // named provenance of the row
};

// The measured table, exactly as reported; no row is
// synthesised and no value is interpolated into it.
inline std::vector<VbvMeasuredPoint> vbv_measured_table() {
  return {
      {"static_camera_rerender", kVbvProfileDefaultName,
       0.917, 1.042, true, 43.41, 2'324'000,
       "advance12 static-camera shader rerender, "
       "complexity 0.917..1.042, PSNR avg 43.41dB, worst "
       "sliding-1s window 2.324Mbps @default_2m"},
      {"beach_pan_crop", kVbvProfileDefaultName, 0.01,
       27.68, false, 43.02, 2'532'000,
       "advance11 single-image pan/scale crop (not "
       "per-frame rerender), per-frame complexity "
       "0.01..27.68 with no reported mean, PSNR avg "
       "43.02dB, worst window 2.532Mbps @default_2m"},
      {"camera_motion_rerender", kVbvProfileDefaultName,
       3.3466, 6.7906, true, 33.79, 2'281'000,
       "advance13 camera-motion shader rerender, "
       "complexity 3.35..6.79, PSNR avg 33.79dB, worst "
       "window 2.281Mbps @default_2m (advance16 "
       "same-frames rerun: 33.88dB, window 2.291Mbps)"},
      {"camera_motion_rerender", kVbvProfileTightName,
       3.3466, 6.7906, true, 35.10, 2'830'000,
       "advance16 tight_2p5m same-frames chain, PSNR "
       "avg 35.10dB, worst window 2.830Mbps observed on "
       "this content; VBV bound 3.36Mbps > 3.0Mbps cap, "
       "window <= cap NOT guaranteed"},
  };
}

struct FrameDiffComplexityStats {
  std::string error;  // "" when the statistics are valid
  double mean = 0.0;
  double peak = 0.0;
  std::int64_t frame_pairs = 0;
  bool ok() const { return error.empty(); }
};

// Reduce per-frame complexity samples to mean/peak.
// Named refusals: empty sample set, non-finite sample,
// negative sample (complexity is mean|diff|+0.01 >= 0).
inline FrameDiffComplexityStats
frame_diff_complexity_stats(
    const std::vector<double>& samples) {
  FrameDiffComplexityStats out;
  if (samples.empty()) {
    out.error = "VBV_COMPLEXITY_SAMPLES_EMPTY";
    return out;
  }
  double sum = 0.0;
  double peak = 0.0;
  for (std::size_t i = 0; i < samples.size(); ++i) {
    const double v = samples[i];
    if (!std::isfinite(v)) {
      out.error = "VBV_COMPLEXITY_SAMPLE_NONFINITE:" +
                  std::to_string(i);
      return out;
    }
    if (v < 0.0) {
      out.error = "VBV_COMPLEXITY_SAMPLE_NEGATIVE:" +
                  std::to_string(i);
      return out;
    }
    sum += v;
    peak = std::max(peak, v);
  }
  out.mean = sum / static_cast<double>(samples.size());
  out.peak = peak;
  out.frame_pairs = static_cast<std::int64_t>(samples.size());
  return out;
}

struct VbvProfileRecommendInput {
  FrameDiffComplexityStats complexity;
  // Sliding-1s window cap the encode must respect.
  std::int64_t window_cap_bps = 3'000'000;
  // True: only a profile whose VBV bound fits the cap
  // may be recommended (named refusal when none does).
  bool require_window_guarantee = false;
};

struct VbvProfileRecommendation {
  std::string error;  // "" when a profile is recommended
  std::string profile_name;   // default_2m / tight_2p5m
  VbvProfileEntry entry;      // advance15 registry entry
  double complexity_mean = 0.0;
  double complexity_peak = 0.0;
  std::int64_t window_cap_bps = 0;
  // LOW_MEASURED / TRANSITION_INTERPOLATED /
  // HIGH_MEASURED / HIGH_EXTRAPOLATED.
  std::string complexity_band;
  // Which measured rows anchor the estimate, by name.
  std::string basis;
  // Expected PSNR: estimate anchored to the measured
  // table, explicitly not a guarantee.
  double expected_psnr_anchor_db = 0.0;
  double expected_psnr_low_db = 0.0;
  double expected_psnr_high_db = 0.0;
  bool extrapolated = false;  // past the measured bands
  // VBV bound (maxrate+bufsize) of the chosen profile
  // and whether it fits the caller's cap. For
  // tight_2p5m under a 3.0Mbps cap this is 3.36Mbps
  // and false, spelled out in guarantee_note.
  std::int64_t window_bound_bps = 0;
  bool guarantees_window_cap = false;
  // Worst sliding-1s window observed for this profile
  // on the anchoring measured content. Observation,
  // not a bound for other content.
  std::int64_t observed_worst_window_bps = 0;
  std::string guarantee_note;
  std::string estimate_note;
  std::string table_source = kVbvMeasuredTableSource;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Recommend a named encode profile. Rule (disclosed,
// deterministic): mean complexity < 2.0 -> default_2m
// (static-camera/beach anchors ~43dB); mean >= 2.0 ->
// tight_2p5m for the measured +1.31dB on camera-motion
// content, unless the caller requires the window
// guarantee, which only default_2m's 3.0Mbps bound
// provides under a 3.0Mbps cap. Named refusals:
// invalid statistics, cap outside 2.0M..100M, and
// require_window_guarantee with a cap below every
// profile bound.
inline VbvProfileRecommendation recommend_vbv_profile(
    const VbvProfileRecommendInput& in) {
  using namespace advance17_detail;
  VbvProfileRecommendation out;
  out.complexity_mean = in.complexity.mean;
  out.complexity_peak = in.complexity.peak;
  out.window_cap_bps = in.window_cap_bps;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.profile_name.clear();
    return out;
  };
  if (!in.complexity.ok())
    return refuse("VBV_RECOMMEND_COMPLEXITY_INVALID:" +
                  in.complexity.error);
  if (!std::isfinite(in.complexity.mean) ||
      !std::isfinite(in.complexity.peak))
    return refuse("VBV_RECOMMEND_COMPLEXITY_NONFINITE");
  if (in.complexity.frame_pairs <= 0)
    return refuse("VBV_RECOMMEND_FRAME_PAIRS_INVALID:" +
                  std::to_string(in.complexity.frame_pairs));
  if (in.complexity.mean < 0.0 || in.complexity.peak < 0.0)
    return refuse("VBV_RECOMMEND_COMPLEXITY_NEGATIVE");
  if (in.complexity.peak < in.complexity.mean)
    return refuse("VBV_RECOMMEND_PEAK_BELOW_MEAN");
  if (in.complexity.mean > 1000.0)
    return refuse("VBV_RECOMMEND_COMPLEXITY_OUT_OF_RANGE");
  if (in.window_cap_bps < 2'000'000 ||
      in.window_cap_bps > 100'000'000)
    return refuse("VBV_RECOMMEND_CAP_INVALID:" +
                  std::to_string(in.window_cap_bps) +
                  ":valid=2000000..100000000");

  const double mean = in.complexity.mean;
  const bool low = mean < 2.0;
  const bool high_measured = mean >= 3.3466 && mean <= 6.7906;
  out.extrapolated = mean > 6.7906;
  out.complexity_band =
      low ? "LOW_MEASURED"
          : (mean < 3.3466 ? "TRANSITION_INTERPOLATED"
                           : (out.extrapolated
                                  ? "HIGH_EXTRAPOLATED"
                                  : "HIGH_MEASURED"));
  (void)high_measured;

  const char* chosen = kVbvProfileDefaultName;
  // Tight also under a guarantee requirement when the
  // cap actually covers its 3.36Mbps bound.
  if (!low && (!in.require_window_guarantee ||
               in.window_cap_bps >= 3'360'000))
    chosen = kVbvProfileTightName;
  const VbvProfileLookup lookup = vbv_profile_lookup(chosen);
  if (!lookup.ok())  // builtin registry: cannot happen
    return refuse("VBV_RECOMMEND_PROFILE_LOOKUP_FAILED:" +
                  lookup.error);
  out.entry = lookup.entry;
  out.profile_name = lookup.entry.name;
  out.window_bound_bps = lookup.entry.window_bound_bps;
  out.guarantees_window_cap =
      out.window_bound_bps <= in.window_cap_bps;
  if (in.require_window_guarantee &&
      !out.guarantees_window_cap)
    return refuse(
        "VBV_RECOMMEND_NO_GUARANTEED_PROFILE_UNDER_CAP:" +
        std::to_string(in.window_cap_bps) +
        ":smallest_bound=3000000");

  // Expected-PSNR interval per band/profile, anchored
  // to the measured rows; wider where interpolated or
  // extrapolated, never presented as a guarantee.
  const bool tight = out.profile_name == kVbvProfileTightName;
  if (low) {
    out.basis =
        "static_camera_rerender@default_2m 43.41dB + "
        "beach_pan_crop@default_2m 43.02dB";
    out.expected_psnr_anchor_db = 43.41;
    out.expected_psnr_low_db = 42.4;
    out.expected_psnr_high_db = 44.0;
    out.observed_worst_window_bps = 2'324'000;
  } else if (mean < 3.3466) {
    out.basis =
        "interpolated between static_camera_rerender "
        "(complexity ~1.0) and camera_motion_rerender "
        "(complexity 3.35..6.79); no measured row in "
        "this band";
    if (tight) {
      out.expected_psnr_anchor_db = 38.0;
      out.expected_psnr_low_db = 34.5;
      out.expected_psnr_high_db = 42.0;
      out.observed_worst_window_bps = 2'830'000;
    } else {
      out.expected_psnr_anchor_db = 37.0;
      out.expected_psnr_low_db = 33.5;
      out.expected_psnr_high_db = 41.0;
      out.observed_worst_window_bps = 2'281'000;
    }
  } else if (tight) {
    out.basis =
        "camera_motion_rerender@tight_2p5m 35.10dB "
        "(complexity 3.35..6.79)";
    out.expected_psnr_anchor_db = 35.10;
    out.expected_psnr_low_db = out.extrapolated ? 31.1 : 34.1;
    out.expected_psnr_high_db = 36.1;
    out.observed_worst_window_bps = 2'830'000;
  } else {
    out.basis =
        "camera_motion_rerender@default_2m 33.79dB "
        "(complexity 3.35..6.79)";
    out.expected_psnr_anchor_db = 33.79;
    out.expected_psnr_low_db = out.extrapolated ? 29.8 : 32.8;
    out.expected_psnr_high_db = 34.8;
    out.observed_worst_window_bps = 2'281'000;
  }
  if (out.extrapolated)
    out.basis +=
        "; EXTRAPOLATED past measured complexity 6.7906, "
        "interval widened downward";

  if (out.guarantees_window_cap) {
    out.guarantee_note =
        "VBV bound " +
        std::to_string(out.window_bound_bps) +
        "bps <= window cap " +
        std::to_string(in.window_cap_bps) +
        "bps; sliding 1s window guaranteed <= cap by "
        "bucket bound";
  } else if (tight) {
    out.guarantee_note =
        "VBV bound 3360000bps > window cap " +
        std::to_string(in.window_cap_bps) +
        "bps; sliding 1s window <= cap NOT guaranteed "
        "(observed worst window 2830000bps on measured "
        "camera-motion content only, not a guarantee "
        "for other content; higher average spend bought "
        "with the window guarantee given up)";
  } else {
    out.guarantee_note =
        "VBV bound " +
        std::to_string(out.window_bound_bps) +
        "bps > window cap " +
        std::to_string(in.window_cap_bps) +
        "bps; sliding 1s window <= cap NOT guaranteed "
        "under this cap";
  }
  out.estimate_note =
      "expected PSNR interval is an estimate anchored "
      "to the measured table (" +
      out.basis +
      "), not a guarantee; hardware encode NOT_VERIFIED";

  std::uint64_t h = kHashSeed;
  h = hash_str(h, out.profile_name);
  h = hash_double_milli(h, out.complexity_mean);
  h = hash_double_milli(h, out.complexity_peak);
  h = hash_mix(h, static_cast<std::uint64_t>(
                      in.complexity.frame_pairs));
  h = hash_mix(h, static_cast<std::uint64_t>(
                      out.window_cap_bps));
  h = hash_mix(h, in.require_window_guarantee ? 1u : 2u);
  h = hash_str(h, out.complexity_band);
  h = hash_double_milli(h, out.expected_psnr_anchor_db);
  h = hash_double_milli(h, out.expected_psnr_low_db);
  h = hash_double_milli(h, out.expected_psnr_high_db);
  h = hash_mix(h, out.guarantees_window_cap ? 3u : 4u);
  h = hash_mix(h, out.extrapolated ? 5u : 6u);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Editor GUI prototype data-binding layer: panel rows
// -> pure-data widget tree (no window, no toolkit).
enum class AiclWidgetKind { List, Label, Button };
inline const char* aicl_widget_kind_name(AiclWidgetKind k) {
  switch (k) {
    case AiclWidgetKind::List: return "list";
    case AiclWidgetKind::Label: return "label";
    case AiclWidgetKind::Button: return "button";
  }
  return "?";
}
// Status colour level a GUI would map to its palette;
// the binding carries the level, never a colour value.
enum class AiclWidgetColorLevel { Neutral, Ok, Warn, Error };
inline const char* aicl_widget_color_level_name(
    AiclWidgetColorLevel c) {
  switch (c) {
    case AiclWidgetColorLevel::Neutral: return "NEUTRAL";
    case AiclWidgetColorLevel::Ok: return "OK";
    case AiclWidgetColorLevel::Warn: return "WARN";
    case AiclWidgetColorLevel::Error: return "ERROR";
  }
  return "?";
}

struct AiclWidgetNode {
  std::string id;  // stable, unique within the tree
  AiclWidgetKind kind = AiclWidgetKind::Label;
  std::string text;
  AiclWidgetColorLevel color = AiclWidgetColorLevel::Neutral;
  bool selected = false;
  bool enabled = true;
  // Named action a GUI would dispatch on activation;
  // "" = inert node. Nothing is executed here.
  std::string action;
  // Error-jump target when action is a jump (mirrors
  // the row's AiclErrorJump; line 0 = no jump).
  std::string jump_file;
  std::int64_t jump_line = 0;
  std::int64_t jump_column = 0;
  // Poll-diff marker vs the previous snapshot:
  // "+" added, "*" changed, "-" removed, "" otherwise.
  std::string change_marker;
  std::vector<AiclWidgetNode> children;
};

struct AiclWidgetTree {
  std::string error;  // "" when root is a bound tree
  AiclWidgetNode root;  // list node, id "aicl_panel"
  std::string selected_id;  // row id, "" = no selection
  std::int64_t row_count = 0;
  std::int64_t node_count = 0;    // whole tree
  std::int64_t button_count = 0;  // jump buttons bound
  std::int64_t jumpable_rows = 0;
  bool empty = false;  // explicit empty-state label bound
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

namespace advance17_detail {
inline AiclWidgetColorLevel color_of(
    AiclPanelStatusClass c) {
  switch (c) {
    case AiclPanelStatusClass::Ok:
      return AiclWidgetColorLevel::Ok;
    case AiclPanelStatusClass::Warn:
      return AiclWidgetColorLevel::Warn;
    case AiclPanelStatusClass::Error:
      return AiclWidgetColorLevel::Error;
  }
  return AiclWidgetColorLevel::Neutral;
}
inline bool status_class_valid(AiclPanelStatusClass c) {
  return c == AiclPanelStatusClass::Ok ||
         c == AiclPanelStatusClass::Warn ||
         c == AiclPanelStatusClass::Error;
}
inline std::uint64_t hash_widget_node(
    std::uint64_t h, const AiclWidgetNode& n) {
  h = hash_str(h, n.id);
  h = hash_mix(h, static_cast<std::uint64_t>(n.kind) + 1);
  h = hash_str(h, n.text);
  h = hash_mix(h, static_cast<std::uint64_t>(n.color) + 1);
  h = hash_mix(h, n.selected ? 1u : 2u);
  h = hash_mix(h, n.enabled ? 3u : 4u);
  h = hash_str(h, n.action);
  h = hash_str(h, n.jump_file);
  h = hash_mix(h, static_cast<std::uint64_t>(n.jump_line));
  h = hash_mix(h, static_cast<std::uint64_t>(n.jump_column));
  h = hash_str(h, n.change_marker);
  h = hash_mix(h, n.children.size());
  for (const AiclWidgetNode& c : n.children)
    h = hash_widget_node(h, c);
  return h;
}
inline void count_widget_nodes(const AiclWidgetNode& n,
                               std::int64_t& nodes,
                               std::int64_t& buttons) {
  ++nodes;
  if (n.kind == AiclWidgetKind::Button) ++buttons;
  for (const AiclWidgetNode& c : n.children)
    count_widget_nodes(c, nodes, buttons);
}
}  // namespace advance17_detail

// Bind panel rows to a widget tree. Layout: root list
// "aicl_panel" -> summary label, then one list node per
// row ("row:<row id>", selectable, action
// AICL_WIDGET_ACTION_SELECT:<row id>) holding title /
// status / detail labels, an error label when the row
// carries an error, and a jump button when the error
// has a parsed location (action
// AICL_WIDGET_ACTION_JUMP_TO_ERROR:<file>:<line>[:<col>]);
// an error without a location binds a disabled jump
// button named AICL_WIDGET_ACTION_JUMP_UNAVAILABLE.
// `diff` (advance13, optional) marks added/changed rows
// and appends removed rows as disabled "-" nodes, the
// same annotation the advance14 console snapshot uses.
// Named refusals: failed diff, empty/duplicate row id,
// empty title/status, invalid status class, invalid
// jump target, selection naming no row. An empty row
// set is not an error: it binds the empty-state label.
inline AiclWidgetTree bind_aicl_panel_widgets(
    const std::vector<AiclPanelRow>& rows,
    const std::string& selected_id = "",
    const AiclPanelPollDiff* diff = nullptr) {
  using namespace advance17_detail;
  AiclWidgetTree out;
  out.selected_id = selected_id;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.root = AiclWidgetNode{};
    return out;
  };
  if (diff != nullptr && !diff->ok())
    return refuse("AICL_WIDGET_DIFF_ERROR:" + diff->error);
  std::set<std::string> ids;
  bool selection_found = selected_id.empty();
  for (const AiclPanelRow& r : rows) {
    if (r.id.empty())
      return refuse("AICL_WIDGET_ROW_ID_EMPTY");
    if (!ids.insert(r.id).second)
      return refuse("AICL_WIDGET_DUPLICATE_ROW:" + r.id);
    if (r.title.empty())
      return refuse("AICL_WIDGET_ROW_TITLE_EMPTY:" + r.id);
    if (r.status.empty())
      return refuse("AICL_WIDGET_ROW_STATUS_EMPTY:" + r.id);
    if (!status_class_valid(r.status_class))
      return refuse("AICL_WIDGET_STATUS_CLASS_INVALID:" +
                    r.id);
    if (r.jump.valid &&
        (r.jump.file.empty() || r.jump.line <= 0 ||
         r.jump.column < 0))
      return refuse("AICL_WIDGET_JUMP_TARGET_INVALID:" +
                    r.id);
    if (r.id == selected_id) selection_found = true;
  }
  if (!selection_found)
    return refuse("AICL_WIDGET_UNKNOWN_SELECTION:" +
                  selected_id);

  std::map<std::string, std::string> markers;
  if (diff != nullptr) {
    for (const AiclPanelRow& r : diff->added)
      markers[r.id] = "+";
    for (const AiclPanelRowChange& c : diff->changed)
      markers[c.id] = "*";
  }

  std::int64_t packages = 0, scripts = 0, ok = 0, warn = 0,
               error = 0;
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
  summary.color = error > 0 ? AiclWidgetColorLevel::Error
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

  for (const AiclPanelRow& r : rows) {
    const AiclWidgetColorLevel color = color_of(r.status_class);
    AiclWidgetNode row;
    row.id = "row:" + r.id;
    row.kind = AiclWidgetKind::List;
    row.text = r.title;
    row.color = color;
    row.selected = !selected_id.empty() && r.id == selected_id;
    row.action = "AICL_WIDGET_ACTION_SELECT:" + r.id;
    const auto marker = markers.find(r.id);
    if (marker != markers.end())
      row.change_marker = marker->second;
    auto label = [&row, color](const std::string& suffix,
                               const std::string& text) {
      AiclWidgetNode n;
      n.id = row.id + ":" + suffix;
      n.kind = AiclWidgetKind::Label;
      n.text = text;
      n.color = color;
      row.children.push_back(std::move(n));
    };
    label("title",
          (r.kind == AiclPanelRowKind::Package ? "[pkg] "
                                               : "[script] ") +
              r.title);
    label("status", std::string(aicl_panel_status_class_name(
                        r.status_class)) +
                        " " + r.status);
    if (!r.detail.empty()) label("detail", r.detail);
    if (!r.error.empty()) label("error", r.error);
    if (r.jump.valid) {
      AiclWidgetNode jump;
      jump.id = row.id + ":jump";
      jump.kind = AiclWidgetKind::Button;
      jump.text = "Jump to " + r.jump.file + ":" +
                  std::to_string(r.jump.line) +
                  (r.jump.column > 0
                       ? ":" + std::to_string(r.jump.column)
                       : "");
      jump.color = AiclWidgetColorLevel::Error;
      jump.action = "AICL_WIDGET_ACTION_JUMP_TO_ERROR:" +
                    r.jump.file + ":" +
                    std::to_string(r.jump.line) +
                    (r.jump.column > 0
                         ? ":" + std::to_string(r.jump.column)
                         : "");
      jump.jump_file = r.jump.file;
      jump.jump_line = r.jump.line;
      jump.jump_column = r.jump.column;
      row.children.push_back(std::move(jump));
    } else if (!r.error.empty()) {
      AiclWidgetNode jump;
      jump.id = row.id + ":jump";
      jump.kind = AiclWidgetKind::Button;
      jump.text = "Jump unavailable";
      jump.color = AiclWidgetColorLevel::Neutral;
      jump.enabled = false;
      jump.action =
          "AICL_WIDGET_ACTION_JUMP_UNAVAILABLE:" + r.id;
      row.children.push_back(std::move(jump));
    }
    root.children.push_back(std::move(row));
  }

  if (diff != nullptr) {
    for (const std::string& removed_id : diff->removed) {
      if (ids.count(removed_id) != 0) continue;
      AiclWidgetNode gone;
      gone.id = "row:" + removed_id;
      gone.kind = AiclWidgetKind::List;
      gone.text = removed_id + " (removed)";
      gone.enabled = false;
      gone.change_marker = "-";
      root.children.push_back(std::move(gone));
    }
  }

  out.root = std::move(root);
  count_widget_nodes(out.root, out.node_count,
                     out.button_count);
  out.hash = hash_widget_node(kHashSeed, out.root);
  return out;
}

// Depth-first lookup by node id; nullptr when absent.
inline const AiclWidgetNode* find_aicl_widget(
    const AiclWidgetNode& node, const std::string& id) {
  if (node.id == id) return &node;
  for (const AiclWidgetNode& c : node.children) {
    if (const AiclWidgetNode* found =
            find_aicl_widget(c, id))
      return found;
  }
  return nullptr;
}

// ============================ M11+ ==========================
// Advance16 real thread pool + cancellation + timeout.
inline constexpr const char* kImportBatchCancellableModel =
    "REAL_THREAD_POOL_PER_JOB_PIPELINE_COOPERATIVE_CANCEL_"
    "TIMEOUT";

// Shareable cancellation token: copies share one flag,
// so any thread may cancel a batch another thread is
// running. Cancellation is cooperative (checkpoints),
// never preemptive.
class ImportBatchCancelToken {
 public:
  ImportBatchCancelToken()
      : flag_(std::make_shared<std::atomic<bool>>(false)) {}
  void cancel() const {
    flag_->store(true, std::memory_order_release);
  }
  bool cancelled() const {
    return flag_->load(std::memory_order_acquire);
  }

 private:
  std::shared_ptr<std::atomic<bool>> flag_;
};

enum class ImportBatchJobOutcome {
  Completed,  // import ran (success or named failure)
  Cancelled,  // CANCELLED: never ran, or stopped at a
              // checkpoint before the import stage
  TimedOut,   // TIMEOUT: per-job deadline elapsed at a
              // checkpoint (pre-import: import not run;
              // post-import: result retained, not
              // counted as succeeded/gate-passed)
};
inline const char* import_batch_job_outcome_name(
    ImportBatchJobOutcome o) {
  switch (o) {
    case ImportBatchJobOutcome::Completed:
      return "COMPLETED";
    case ImportBatchJobOutcome::Cancelled:
      return "CANCELLED";
    case ImportBatchJobOutcome::TimedOut:
      return "TIMEOUT";
  }
  return "?";
}

struct ImportBatchCancellableConfig {
  int workers = 1;  // 1..kImportBatchThreadedMaxWorkers
  // Per-job deadline from job start; 0 = no timeout.
  // Valid 0..3600000, named refusal outside. Checked
  // cooperatively at checkpoints only (disclosed: a
  // job inside the import call cannot be preempted).
  std::int64_t per_job_timeout_ms = 0;
  ImportBatchCancelToken cancel_token;
  // Called on the worker at each job start (jobs
  // claimed after cancellation never reach it). Must
  // be thread-safe; throwing fails that one job by
  // name. Excluded from the report hash.
  std::function<void(const std::string& item_id)>
      job_start_observer;
  // Called on the worker at cooperative checkpoints
  // ("JOB_START" after the start observer, "PRE_IMPORT"
  // before the import stage, "POST_IMPORT" after it).
  // It may cancel the token; the checkpoint then stops
  // the job by name. Throwing fails that one job.
  std::function<void(const std::string& item_id,
                     const char* phase)>
      checkpoint_observer;
};

struct ImportBatchCancellableItemResult {
  ImportBatchItemResult base;  // item_id/schedule/result
  int worker_slot = 0;
  ImportBatchJobOutcome outcome =
      ImportBatchJobOutcome::Completed;
  // "" for Completed; the named CANCELLED / TIMEOUT
  // reason otherwise (also mirrored into
  // base.result.error when the import never ran).
  std::string outcome_error;
  bool started = false;     // observer/checkpoints ran
  bool import_ran = false;  // import stage was entered
  // Cancellation arrived only after the import had
  // completed: the completed result stands, flagged.
  bool cancel_observed_after_completion = false;
  std::string exception_error;  // "" unless a job threw
};

struct ImportBatchCancellableReport {
  std::string error;  // batch-level refusal only
  std::string schedule_model = kImportBatchCancellableModel;
  int workers_requested = 0;
  int workers_effective = 0;
  std::int64_t per_job_timeout_ms = 0;
  bool cancel_requested = false;  // token state at return
  int max_concurrent_observed = 0;  // timing, not hashed
  std::vector<std::string> schedule_order;
  // Per-item results sorted by item_id (deterministic
  // report order, independent of completion order).
  std::vector<ImportBatchCancellableItemResult> items;
  std::int64_t total = 0;
  std::int64_t succeeded = 0;   // Completed + ok only
  std::int64_t failed = 0;      // Completed failures +
                                // exception jobs
  std::int64_t cancelled = 0;   // outcome CANCELLED
  std::int64_t timed_out = 0;   // outcome TIMEOUT
  std::map<std::string, std::int64_t> failure_reason_counts;
  std::map<std::string, std::int64_t> outcome_counts;
  std::map<std::string, std::int64_t> stage_counts;
  std::vector<std::string> sink_replay_errors;
  bool toy_fixture_not_formal = false;
  int pipeline_present_count = 0;
  // Toy batches always 0; cancelled/timed-out jobs
  // never contribute (their gate never counted).
  int formal_assets_present = 0;
  // Deterministic hash over schedule order + per-item
  // outcome/stage/error/events/flags; worker count,
  // completion order and all timing excluded.
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
  bool all_succeeded() const {
    return ok() && failed == 0 && cancelled == 0 &&
           timed_out == 0 && total > 0 &&
           sink_replay_errors.empty();
  }
};

// Run a batch on the advance16 pool shape with
// cancellation + per-job timeout. Shape errors refuse
// the whole batch by name before any thread spawns
// (advance15/16 names, plus
// IMPORT_BATCH_TIMEOUT_INVALID); per-asset failures,
// job exceptions, cancellations and timeouts are
// isolated into their item result.
inline ImportBatchCancellableReport
run_import_batch_cancellable(
    const std::vector<ImportBatchItem>& items,
    const ImportBatchCancellableConfig& cfg = {},
    std::vector<FormalAssetRequirement> requirements =
        diamond_beach_formal_requirements()) {
  using namespace advance17_detail;
  ImportBatchCancellableReport out;
  out.workers_requested = cfg.workers;
  out.per_job_timeout_ms = cfg.per_job_timeout_ms;
  out.total = static_cast<std::int64_t>(items.size());
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    return out;
  };
  if (items.empty()) return refuse("IMPORT_BATCH_EMPTY");
  if (cfg.workers < 1 ||
      cfg.workers > kImportBatchThreadedMaxWorkers)
    return refuse(
        "IMPORT_BATCH_THREADED_WORKERS_INVALID:" +
        std::to_string(cfg.workers) + ":max=" +
        std::to_string(kImportBatchThreadedMaxWorkers));
  if (cfg.per_job_timeout_ms < 0 ||
      cfg.per_job_timeout_ms > 3'600'000)
    return refuse("IMPORT_BATCH_TIMEOUT_INVALID:" +
                  std::to_string(cfg.per_job_timeout_ms) +
                  ":valid=0..3600000");
  {
    AssetImportPipeline probe(requirements);
    if (!probe.ok())
      return refuse(
          "IMPORT_BATCH_THREADED_REQUIREMENTS_INVALID:" +
          probe.error());
  }
  std::set<std::string> item_ids;
  std::set<std::string> requirement_ids;
  bool any_toy = false;
  bool any_non_toy = false;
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
  out.toy_fixture_not_formal = any_toy;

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
  for (const ImportBatchItem* item : order)
    out.schedule_order.push_back(item->item_id);
  const int eff = std::min(cfg.workers,
                           static_cast<int>(items.size()));
  out.workers_effective = eff;

  struct JobSlot {
    ImportBatchCancellableItemResult result;
    bool sink_captured = false;
    LodGenerationJob sink_job;
    std::vector<LodLevelStats> sink_levels;
  };
  std::vector<JobSlot> slots(order.size());
  std::atomic<std::size_t> next{0};
  std::atomic<int> in_flight{0};
  std::atomic<int> max_observed{0};

  auto worker = [&]() {
    for (;;) {
      const std::size_t i =
          next.fetch_add(1, std::memory_order_relaxed);
      if (i >= order.size()) return;
      const std::string& item_id = order[i]->item_id;
      JobSlot& slot = slots[i];
      ImportBatchCancellableItemResult& r = slot.result;
      r.base.item_id = item_id;
      r.base.schedule_index = static_cast<int>(i);
      r.base.wave = static_cast<int>(i) / eff;
      r.base.slot = static_cast<int>(i) % eff;
      r.worker_slot = r.base.slot;
      // Not-yet-started job after cancellation: named
      // CANCELLED, observer and import never run.
      if (cfg.cancel_token.cancelled()) {
        r.outcome = ImportBatchJobOutcome::Cancelled;
        r.outcome_error =
            "IMPORT_BATCH_JOB_CANCELLED:" + item_id +
            ":NOT_STARTED";
        r.base.result.error = r.outcome_error;
        continue;
      }
      const int now =
          in_flight.fetch_add(1, std::memory_order_relaxed) +
          1;
      int prev_max = max_observed.load(
          std::memory_order_relaxed);
      while (now > prev_max &&
             !max_observed.compare_exchange_weak(
                 prev_max, now, std::memory_order_relaxed)) {
      }
      r.started = true;
      const auto t0 = std::chrono::steady_clock::now();
      auto elapsed_ms = [&t0]() {
        return std::chrono::duration_cast<
                   std::chrono::milliseconds>(
                   std::chrono::steady_clock::now() - t0)
            .count();
      };
      // Cooperative checkpoint: observer first (it may
      // cancel), then cancellation, then the deadline.
      // Returns false when the job must stop here.
      auto checkpoint = [&](const char* phase) {
        if (cfg.checkpoint_observer)
          cfg.checkpoint_observer(item_id, phase);
        if (cfg.cancel_token.cancelled()) {
          r.outcome = ImportBatchJobOutcome::Cancelled;
          r.outcome_error =
              "IMPORT_BATCH_JOB_CANCELLED:" + item_id +
              ":CHECKPOINT_" + phase;
          return false;
        }
        if (cfg.per_job_timeout_ms > 0 &&
            elapsed_ms() > cfg.per_job_timeout_ms) {
          r.outcome = ImportBatchJobOutcome::TimedOut;
          r.outcome_error =
              "IMPORT_BATCH_JOB_TIMEOUT:" + item_id +
              ":CHECKPOINT_" + phase + ":limit_ms=" +
              std::to_string(cfg.per_job_timeout_ms);
          return false;
        }
        return true;
      };
      try {
        if (cfg.job_start_observer)
          cfg.job_start_observer(item_id);
        if (checkpoint("JOB_START") &&
            checkpoint("PRE_IMPORT")) {
          AssetImportPipeline pipe(requirements);
          WmfprojImportInput input = order[i]->input;
          if (input.qem_stats_sink) {
            input.qem_stats_sink =
                [&slot](const LodGenerationJob& job,
                        const std::vector<LodLevelStats>&
                            levels) {
                  slot.sink_captured = true;
                  slot.sink_job = job;
                  slot.sink_levels = levels;
                };
          }
          r.import_ran = true;
          r.base.result =
              import_wmfproj_to_pipeline(pipe, input);
          // Post-import checkpoint: an overrun is
          // TIMEOUT with the result retained; a late
          // cancellation does not rewrite a completed
          // job, it is flagged on it.
          if (cfg.checkpoint_observer)
            cfg.checkpoint_observer(item_id, "POST_IMPORT");
          if (cfg.per_job_timeout_ms > 0 &&
              elapsed_ms() > cfg.per_job_timeout_ms) {
            r.outcome = ImportBatchJobOutcome::TimedOut;
            r.outcome_error =
                "IMPORT_BATCH_JOB_TIMEOUT:" + item_id +
                ":CHECKPOINT_POST_IMPORT:limit_ms=" +
                std::to_string(cfg.per_job_timeout_ms);
          } else if (cfg.cancel_token.cancelled()) {
            r.cancel_observed_after_completion = true;
          }
        } else {
          // Stopped before the import stage: the named
          // outcome is the item's error, import not run.
          r.base.result.error = r.outcome_error;
        }
      } catch (const std::exception& e) {
        r.exception_error =
            "IMPORT_BATCH_THREADED_JOB_EXCEPTION:" + item_id +
            ":" + e.what();
        r.base.result.error = r.exception_error;
        r.outcome = ImportBatchJobOutcome::Completed;
        r.outcome_error.clear();
      } catch (...) {
        r.exception_error =
            "IMPORT_BATCH_THREADED_JOB_EXCEPTION:" + item_id +
            ":unknown";
        r.base.result.error = r.exception_error;
        r.outcome = ImportBatchJobOutcome::Completed;
        r.outcome_error.clear();
      }
      in_flight.fetch_sub(1, std::memory_order_relaxed);
    }
  };

  if (eff == 1) {
    worker();
  } else {
    std::vector<std::thread> pool;
    pool.reserve(static_cast<std::size_t>(eff));
    for (int w = 0; w < eff; ++w) pool.emplace_back(worker);
    for (std::thread& t : pool) t.join();
  }
  out.max_concurrent_observed =
      max_observed.load(std::memory_order_relaxed);
  out.cancel_requested = cfg.cancel_token.cancelled();

  // Sink replay after the join, schedule order, as in
  // advance16 (only jobs whose import produced stats).
  for (std::size_t i = 0; i < order.size(); ++i) {
    JobSlot& slot = slots[i];
    if (!slot.sink_captured) continue;
    const LodStatsSink& sink = order[i]->input.qem_stats_sink;
    if (!sink) continue;
    try {
      sink(slot.sink_job, slot.sink_levels);
    } catch (const std::exception& e) {
      out.sink_replay_errors.push_back(
          "IMPORT_BATCH_THREADED_SINK_REPLAY_FAILED:" +
          order[i]->item_id + ":" + e.what());
    } catch (...) {
      out.sink_replay_errors.push_back(
          "IMPORT_BATCH_THREADED_SINK_REPLAY_FAILED:" +
          order[i]->item_id + ":unknown");
    }
  }

  std::set<std::string> gate_passed_requirements;
  for (std::size_t i = 0; i < order.size(); ++i) {
    ImportBatchCancellableItemResult& r = slots[i].result;
    ++out.outcome_counts[import_batch_job_outcome_name(
        r.outcome)];
    ++out.stage_counts[wmfproj_import_stage_name(
        r.base.result.stage)];
    switch (r.outcome) {
      case ImportBatchJobOutcome::Cancelled:
        ++out.cancelled;
        ++out.failure_reason_counts[r.outcome_error];
        break;
      case ImportBatchJobOutcome::TimedOut:
        ++out.timed_out;
        ++out.failure_reason_counts[r.outcome_error];
        break;
      case ImportBatchJobOutcome::Completed:
        if (r.base.result.ok() && r.exception_error.empty()) {
          ++out.succeeded;
          if (r.base.result.gate_passed)
            gate_passed_requirements.insert(
                order[i]->input.task.candidate
                    .requirement_id);
        } else {
          ++out.failed;
          ++out.failure_reason_counts[r.base.result.error];
          // A completed-but-failed import may still have
          // passed the gate before failing later; keep
          // advance16's present-count semantics.
          if (r.base.result.gate_passed)
            gate_passed_requirements.insert(
                order[i]->input.task.candidate
                    .requirement_id);
        }
        break;
    }
    out.items.push_back(std::move(r));
  }
  std::sort(out.items.begin(), out.items.end(),
            [](const ImportBatchCancellableItemResult& a,
               const ImportBatchCancellableItemResult& b) {
              return a.base.item_id < b.base.item_id;
            });
  out.pipeline_present_count =
      static_cast<int>(gate_passed_requirements.size());
  out.formal_assets_present =
      out.toy_fixture_not_formal
          ? 0
          : out.pipeline_present_count;

  std::uint64_t h = kHashSeed;
  for (const std::string& id : out.schedule_order)
    h = hash_str(h, id);
  for (const ImportBatchCancellableItemResult& r : out.items) {
    h = hash_str(h, r.base.item_id);
    h = hash_mix(h, static_cast<std::uint64_t>(
                        r.base.schedule_index));
    h = hash_mix(h, static_cast<std::uint64_t>(r.outcome) + 1);
    h = hash_str(h, r.outcome_error);
    h = hash_mix(h, static_cast<std::uint64_t>(
                        r.base.result.stage) +
                        1);
    h = hash_str(h, r.base.result.error);
    for (const std::string& e : r.base.result.events)
      h = hash_str(h, e);
    h = hash_mix(h, r.base.result.gate_passed ? 1u : 2u);
    h = hash_mix(h, r.base.result.lod_done ? 3u : 4u);
    h = hash_mix(h, r.started ? 5u : 6u);
    h = hash_mix(h, r.import_ran ? 7u : 8u);
    h = hash_str(h, r.exception_error);
  }
  h = hash_mix(h, static_cast<std::uint64_t>(out.succeeded));
  h = hash_mix(h, static_cast<std::uint64_t>(out.failed));
  h = hash_mix(h, static_cast<std::uint64_t>(out.cancelled));
  h = hash_mix(h, static_cast<std::uint64_t>(out.timed_out));
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
