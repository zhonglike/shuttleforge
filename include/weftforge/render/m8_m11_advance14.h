// Shuttleforge M8-M11 advance, fourteenth cut
// (2026-12-25 late, based on advance13). Data-layer
// pieces only:
//
//  M10+: full-film Sequencer document simulation -- a
//      >= 60 s DissolveDocument carrying BOTH dissolve
//      transitions and hard cuts, run through the
//      advance12 dissolve alignment (AvAlignSim audio
//      master clock with drift_ppm x vsync grid) and the
//      advance13 presentation report, extended with a
//      hard-cut group: ticks presenting the first
//      cut_window_frames content frames after each hard
//      cut (at_s > 0; the t=0 establishing cut is not a
//      cut point). Overall / dissolve / cut groups each
//      get |offset| p50/p95/max (full distribution type
//      reused), decision counts, skipped frames (never
//      presented) and held frames (presented beyond
//      normal pulldown cadence, the advance12 rule:
//      > ceil(refresh/fps)+1 ticks), cut-target first-
//      presentation offset stats, deterministic hash,
//      and a JSON export that reuses the advance13
//      wf-av-presentation-report format verbatim and
//      appends a "full_film" object carrying the cut
//      group. Illegal configuration is named-refused
//      (below 60 s, no hard cut, no dissolve, cut or
//      dissolve beyond duration, bad cut window, bad
//      drift; underlying document/align errors propagate
//      by name). Groups are statistical windows, not a
//      partition: a dissolve starting inside a cut window
//      would count in both, disclosed here. No real
//      vsync / GPU / audio device (NOT_VERIFIED beyond
//      this model).
//
//  AICL+: panel diff -> console line rendering text
//      model -- render_aicl_panel_console takes the
//      current panel rows plus the advance13
//      AiclPanelPollDiff and renders a deterministic
//      terminal-style snapshot: header line, one fixed-
//      column line per row (change marker + / * / blank,
//      [OK]/[WARN]/[ERROR] status-class tag, kind, title,
//      status, detail at fixed widths), removed-row
//      lines, and a SUMMARY line. Changed rows annotate
//      WHICH fields moved (*changed=status,error,...);
//      error and jump target ride as suffixes. Named
//      rules: AICL_PANEL_EMPTY_SNAPSHOT_LINE (empty panel
//      renders an explicit "(empty panel)" line, never a
//      blank snapshot), AICL_PANEL_TRUNCATE_TAIL_ELLIPSIS
//      (title/status/error overflow keeps the head),
//      AICL_PANEL_TRUNCATE_HEAD_ELLIPSIS_KEEP_TAIL
//      (path-like detail/jump overflow keeps the tail,
//      so the file name survives), and one-row-one-line
//      sanitising (control whitespace becomes a space).
//      Inconsistent diffs (changed/added id not in rows,
//      removed id still present, duplicate/empty row id,
//      failed diff, invalid column widths) are named
//      refusals. Pure function: loads nothing, cannot
//      widen AiPolicy (A3 online channel still needs
//      owner authorization, not done), no GUI/terminal.
//
//  M11+: .wmfproj validation wired into the import
//      pipeline -- import_wmfproj_to_pipeline runs the
//      advance13 validate_wmfproj first; only a passing
//      pack is enqueued into AssetImportPipeline, whose
//      FormalAssetGate licence gate then decides; only a
//      gate pass creates the LOD job, which runs through
//      the advance11 QEM executor (make_qem_lod_executor)
//      over a caller-supplied source mesh. Validation
//      failure is named-refused and never enters the
//      gate (nothing enqueued); gate refusal (e.g.
//      synthetic) never enters the LOD queue. The
//      candidate declaration (requirement, asset/licence
//      paths, declared sha, budgets) is caller-supplied:
//      the wmfproj content_sha256 covers project.json and
//      is NOT the asset-file digest the gate checks, and
//      no mesh is extracted from the pack (real pack mesh
//      extraction NOT_VERIFIED). Toy fixtures must say so
//      (toy_fixture_not_formal): a toy requirement passing
//      its toy gate increments only that toy pipeline's
//      present count; validation registers nothing and
//      the formal (Diamond Beach) pipeline's
//      formal_assets_present stays 0.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance13.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Full-film (>= 60 s) dissolve + hard-cut + drift report.
struct FullFilmAlignConfig {
  DissolveAlignConfig dissolve;  // align + initial_shot
  // Content frames after each hard cut that form the cut
  // group (12 = 0.5 s at 24 fps).
  int cut_window_frames = 12;
};

struct FullFilmAlignReport {
  std::string error;
  double duration_s = 0.0;
  double drift_ppm = 0.0;
  std::int64_t frame_count = 0;
  std::int64_t hard_cuts = 0;             // at_s > 0 only
  std::int64_t dissolve_transitions = 0;  // tracks
  int cut_window_frames = 0;
  // Advance13 report: overall + dissolve distributions,
  // dissolve decision counts, dissolve skipped/held.
  AvPresentationReport presentation;
  // Hard-cut group (window ticks after each hard cut).
  AvOffsetDistribution cut;
  std::int64_t cut_frames = 0;  // distinct window frames
  std::int64_t cut_present = 0;
  std::int64_t cut_drop = 0;
  std::int64_t cut_repeat = 0;
  std::int64_t cut_trim = 0;
  std::int64_t cut_frames_skipped = 0;   // window, never shown
  std::int64_t cut_frames_repeated = 0;  // window, held over
  // Offset at the first tick each hard-cut target frame
  // is presented (the moment the cut lands on screen).
  std::int64_t cut_targets_presented = 0;
  std::int64_t cut_targets_skipped = 0;
  double cut_first_offset_mean_ms = 0.0;      // signed
  double cut_first_offset_max_abs_ms = 0.0;
  // Whole film frame accounting.
  std::int64_t frames_skipped = 0;   // never presented
  std::int64_t frames_repeated = 0;  // held beyond pulldown
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline FullFilmAlignReport simulate_full_film_align(
    const DissolveDocument& doc,
    const FullFilmAlignConfig& cfg) {
  FullFilmAlignReport out;
  const AvAlignConfig& align = cfg.dissolve.align;
  out.duration_s = align.duration_s;
  out.drift_ppm = align.drift_ppm;
  out.cut_window_frames = cfg.cut_window_frames;
  if (!std::isfinite(align.duration_s) ||
      align.duration_s <= 0.0) {
    out.error = "FULL_FILM_DURATION_INVALID";
    return out;
  }
  if (align.duration_s < 60.0) {
    char buf[96];
    std::snprintf(buf, sizeof(buf),
                  "FULL_FILM_DURATION_BELOW_60S:%.3f",
                  align.duration_s);
    out.error = buf;
    return out;
  }
  if (!std::isfinite(align.drift_ppm) ||
      std::abs(align.drift_ppm) >= 1.0e6) {
    out.error = "FULL_FILM_DRIFT_INVALID";
    return out;
  }
  if (!std::isfinite(align.fps) || align.fps <= 0.0) {
    out.error = "FULL_FILM_FPS_INVALID";
    return out;
  }
  if (!std::isfinite(align.refresh_hz) ||
      align.refresh_hz <= 0.0) {
    out.error = "FULL_FILM_REFRESH_INVALID";
    return out;
  }
  const std::int64_t frame_count = static_cast<std::int64_t>(
      std::llround(align.duration_s * align.fps));
  if (frame_count <= 0) {
    out.error = "FULL_FILM_FRAME_COUNT_INVALID";
    return out;
  }
  out.frame_count = frame_count;
  if (cfg.cut_window_frames <= 0 ||
      cfg.cut_window_frames > frame_count) {
    out.error = "FULL_FILM_CUT_WINDOW_INVALID:" +
                std::to_string(cfg.cut_window_frames);
    return out;
  }
  // Document shape: both transition kinds must exist and
  // land inside the film, else a group would be empty
  // and its statistics fabricated.
  std::vector<std::int64_t> cut_target_frames;
  for (const CameraCut& c : doc.cuts) {
    if (c.transition != CutTransition::Hard) continue;
    if (c.at_s > align.duration_s) {
      out.error = "FULL_FILM_CUT_BEYOND_DURATION:" + c.shot;
      return out;
    }
    if (c.at_s > 0.0)
      cut_target_frames.push_back(static_cast<std::int64_t>(
          std::llround(c.at_s * align.fps)));
  }
  if (cut_target_frames.empty()) {
    out.error = "FULL_FILM_NO_HARD_CUT";
    return out;
  }
  if (doc.tracks.empty()) {
    out.error = "FULL_FILM_NO_DISSOLVE";
    return out;
  }
  for (const DissolveTrack& t : doc.tracks) {
    if (t.window_end() > align.duration_s) {
      out.error =
          "FULL_FILM_DISSOLVE_BEYOND_DURATION:" + t.to_shot;
      return out;
    }
  }
  out.hard_cuts =
      static_cast<std::int64_t>(cut_target_frames.size());
  out.dissolve_transitions =
      static_cast<std::int64_t>(doc.tracks.size());

  const DissolveAlignResult sim =
      simulate_dissolve_align(doc, cfg.dissolve);
  if (!sim.ok()) {
    out.error = sim.error;  // named, propagated
    return out;
  }
  out.presentation = av_presentation_report(sim);
  if (!out.presentation.ok()) {
    out.error = out.presentation.error;
    return out;
  }
  if (out.presentation.dissolve.count == 0) {
    out.error = "FULL_FILM_DISSOLVE_GROUP_EMPTY";
    return out;
  }

  // Cut-window frame set + per-frame presentation counts.
  std::set<std::int64_t> cut_window;
  for (std::int64_t cf : cut_target_frames)
    for (int i = 0; i < cfg.cut_window_frames; ++i) {
      const std::int64_t f = cf + i;
      if (f >= 0 && f < frame_count) cut_window.insert(f);
    }
  out.cut_frames =
      static_cast<std::int64_t>(cut_window.size());
  std::vector<std::int64_t> shown(
      static_cast<std::size_t>(frame_count), 0);
  std::vector<double> cut_offsets;
  std::map<std::int64_t, double> cut_first_offset;
  const std::set<std::int64_t> cut_targets(
      cut_target_frames.begin(), cut_target_frames.end());
  for (const DissolveAlignTick& t : sim.ticks) {
    if (t.frame < 0 || t.frame >= frame_count) continue;
    shown[static_cast<std::size_t>(t.frame)] += 1;
    if (cut_targets.count(t.frame) != 0 &&
        cut_first_offset.count(t.frame) == 0)
      cut_first_offset[t.frame] = t.offset_ms;
    if (cut_window.count(t.frame) == 0) continue;
    cut_offsets.push_back(t.offset_ms);
    switch (t.decision) {
      case AudioSyncDecision::Present: ++out.cut_present; break;
      case AudioSyncDecision::DropFrame: ++out.cut_drop; break;
      case AudioSyncDecision::RepeatFrame:
        ++out.cut_repeat;
        break;
      case AudioSyncDecision::RateTrim: ++out.cut_trim; break;
    }
  }
  if (cut_offsets.empty()) {
    out.error = "FULL_FILM_CUT_GROUP_EMPTY";
    return out;
  }
  out.cut = advance13_detail::offset_distribution(cut_offsets);
  // Held = shown beyond normal pulldown cadence
  // (advance12 rule, +1 slack).
  const std::int64_t expected_max =
      static_cast<std::int64_t>(std::ceil(
          align.refresh_hz / align.fps)) + 1;
  for (std::int64_t f = 0; f < frame_count; ++f) {
    const std::int64_t n = shown[static_cast<std::size_t>(f)];
    if (n == 0) ++out.frames_skipped;
    if (n > expected_max) ++out.frames_repeated;
    if (cut_window.count(f) != 0) {
      if (n == 0) ++out.cut_frames_skipped;
      if (n > expected_max) ++out.cut_frames_repeated;
    }
  }
  double first_sum = 0.0;
  for (const auto& [frame, offset] : cut_first_offset) {
    (void)frame;
    first_sum += offset;
    out.cut_first_offset_max_abs_ms = std::max(
        out.cut_first_offset_max_abs_ms, std::abs(offset));
  }
  out.cut_targets_presented =
      static_cast<std::int64_t>(cut_first_offset.size());
  out.cut_targets_skipped =
      out.hard_cuts - out.cut_targets_presented;
  if (out.cut_targets_presented > 0)
    out.cut_first_offset_mean_ms =
        first_sum /
        static_cast<double>(out.cut_targets_presented);

  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(out.presentation.hash);
  mix(static_cast<std::uint64_t>(
      std::llround(align.duration_s * 1000.0)));
  mix(static_cast<std::uint64_t>(
      std::llround((align.drift_ppm + 1.0e6) * 1000.0)));
  mix(static_cast<std::uint64_t>(cfg.cut_window_frames));
  mix(static_cast<std::uint64_t>(out.hard_cuts));
  mix(static_cast<std::uint64_t>(out.dissolve_transitions));
  mix(static_cast<std::uint64_t>(out.cut.count));
  mix(static_cast<std::uint64_t>(
      std::llround(out.cut.mean_ms * 1000.0)));
  mix(static_cast<std::uint64_t>(
      std::llround(out.cut.p50_abs_ms * 1000.0)));
  mix(static_cast<std::uint64_t>(
      std::llround(out.cut.p95_abs_ms * 1000.0)));
  mix(static_cast<std::uint64_t>(
      std::llround(out.cut.max_abs_ms * 1000.0)));
  for (std::int64_t n : out.cut.histogram)
    mix(static_cast<std::uint64_t>(n));
  mix(static_cast<std::uint64_t>(out.cut_drop));
  mix(static_cast<std::uint64_t>(out.cut_repeat));
  mix(static_cast<std::uint64_t>(out.cut_trim));
  mix(static_cast<std::uint64_t>(out.frames_skipped));
  mix(static_cast<std::uint64_t>(out.frames_repeated));
  mix(static_cast<std::uint64_t>(out.cut_frames_skipped));
  mix(static_cast<std::uint64_t>(out.cut_frames_repeated));
  mix(static_cast<std::uint64_t>(out.cut_targets_skipped));
  out.hash = h;
  return out;
}

// JSON export: the advance13 report JSON verbatim (same
// format/version/keys) with a "full_film" object appended
// carrying the cut group. A failed report exports its
// named error only, in the same shape as advance13.
inline std::string full_film_align_report_json(
    const FullFilmAlignReport& r,
    const std::string& label = "") {
  using advance13_detail::distribution_json;
  using advance13_detail::json_escape;
  using advance13_detail::json_num;
  if (!r.ok())
    return "{\"format\":\"wf-av-presentation-report\","
           "\"version\":1,\"error\":\"" +
           json_escape(r.error) + "\"}";
  std::string s =
      av_presentation_report_json(r.presentation, label);
  s.pop_back();  // closing brace; appended below
  s += ",\"full_film\":{\"duration_s\":" +
       json_num(r.duration_s) +
       ",\"drift_ppm\":" + json_num(r.drift_ppm) +
       ",\"frame_count\":" + std::to_string(r.frame_count) +
       ",\"hard_cuts\":" + std::to_string(r.hard_cuts) +
       ",\"dissolve_transitions\":" +
       std::to_string(r.dissolve_transitions) +
       ",\"cut_window_frames\":" +
       std::to_string(r.cut_window_frames) +
       ",\"cut\":" + distribution_json(r.cut) +
       ",\"cut_frames\":" + std::to_string(r.cut_frames) +
       ",\"cut_decisions\":{\"present\":" +
       std::to_string(r.cut_present) +
       ",\"drop\":" + std::to_string(r.cut_drop) +
       ",\"repeat\":" + std::to_string(r.cut_repeat) +
       ",\"trim\":" + std::to_string(r.cut_trim) + "}" +
       ",\"cut_frames_skipped\":" +
       std::to_string(r.cut_frames_skipped) +
       ",\"cut_frames_repeated\":" +
       std::to_string(r.cut_frames_repeated) +
       ",\"cut_targets_presented\":" +
       std::to_string(r.cut_targets_presented) +
       ",\"cut_targets_skipped\":" +
       std::to_string(r.cut_targets_skipped) +
       ",\"cut_first_offset_mean_ms\":" +
       json_num(r.cut_first_offset_mean_ms) +
       ",\"cut_first_offset_max_abs_ms\":" +
       json_num(r.cut_first_offset_max_abs_ms) +
       ",\"frames_skipped\":" +
       std::to_string(r.frames_skipped) +
       ",\"frames_repeated\":" +
       std::to_string(r.frames_repeated);
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(r.hash));
  s += ",\"hash\":\"";
  s += buf;
  s += "\"}}";
  return s;
}

// ============================ AICL+ =========================
// Panel rows + poll diff -> terminal-style text snapshot.
inline constexpr const char* kAiclPanelEmptyRule =
    "AICL_PANEL_EMPTY_SNAPSHOT_LINE";
inline constexpr const char* kAiclPanelTruncateTailRule =
    "AICL_PANEL_TRUNCATE_TAIL_ELLIPSIS";
inline constexpr const char* kAiclPanelTruncateHeadRule =
    "AICL_PANEL_TRUNCATE_HEAD_ELLIPSIS_KEEP_TAIL";

struct AiclPanelConsoleRenderConfig {
  std::size_t title_width = 20;
  std::size_t status_width = 16;
  std::size_t detail_width = 36;
  std::size_t error_width = 40;  // suffix cap, tail rule
  std::size_t jump_width = 32;   // suffix cap, head rule
};

struct AiclPanelConsoleSnapshot {
  std::string error;
  std::vector<std::string> lines;  // header, rows, summary
  std::string text;                // lines joined, \n-ended
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

namespace advance14_detail {
// One row, one line: control whitespace becomes a space.
inline std::string panel_sanitise(const std::string& s) {
  std::string out = s;
  for (char& c : out)
    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
  return out;
}
// Fixed width, tail ellipsis: keep head, "..." marks cut.
inline std::string panel_fit_tail(const std::string& s,
                                  std::size_t width) {
  const std::string clean = panel_sanitise(s);
  if (clean.size() <= width)
    return clean + std::string(width - clean.size(), ' ');
  return clean.substr(0, width - 3) + "...";
}
// Fixed width, head ellipsis: keep tail (path file name
// survives), "..." marks cut. Used when the value looks
// path-like (contains '/'); plain values use tail rule.
inline std::string panel_fit_detail(const std::string& s,
                                    std::size_t width) {
  const std::string clean = panel_sanitise(s);
  if (clean.size() <= width)
    return clean + std::string(width - clean.size(), ' ');
  if (clean.find('/') != std::string::npos)
    return "..." + clean.substr(clean.size() - (width - 3));
  return clean.substr(0, width - 3) + "...";
}
inline std::string panel_rtrim(std::string s) {
  while (!s.empty() && s.back() == ' ') s.pop_back();
  return s;
}
}  // namespace advance14_detail

// Render current rows annotated by `diff` (the diff that
// produced this snapshot from the previous poll). Added
// rows carry '+', changed rows '*' plus a
// *changed=<fields> suffix, removed ids render as '-'
// lines after the current rows. Deterministic pure
// function of (rows, diff, config).
inline AiclPanelConsoleSnapshot render_aicl_panel_console(
    const std::vector<AiclPanelRow>& rows,
    const AiclPanelPollDiff& diff,
    const AiclPanelConsoleRenderConfig& cfg = {}) {
  using namespace advance14_detail;
  AiclPanelConsoleSnapshot out;
  if (cfg.title_width < 8 || cfg.status_width < 8 ||
      cfg.detail_width < 12 || cfg.error_width < 8 ||
      cfg.jump_width < 8) {
    out.error = "AICL_PANEL_RENDER_WIDTH_INVALID";
    return out;
  }
  if (!diff.ok()) {
    out.error = "AICL_PANEL_RENDER_DIFF_FAILED:" + diff.error;
    return out;
  }
  std::set<std::string> row_ids;
  for (const AiclPanelRow& r : rows) {
    if (r.id.empty()) {
      out.error = "AICL_PANEL_RENDER_EMPTY_ROW_ID";
      return out;
    }
    if (!row_ids.insert(r.id).second) {
      out.error = "AICL_PANEL_RENDER_DUPLICATE_ROW:" + r.id;
      return out;
    }
  }
  std::set<std::string> added_ids;
  for (const AiclPanelRow& r : diff.added) {
    if (row_ids.count(r.id) == 0) {
      out.error = "AICL_PANEL_RENDER_DIFF_ROW_MISSING:" + r.id;
      return out;
    }
    added_ids.insert(r.id);
  }
  std::map<std::string, const AiclPanelRowChange*> changed;
  for (const AiclPanelRowChange& c : diff.changed) {
    if (row_ids.count(c.id) == 0) {
      out.error = "AICL_PANEL_RENDER_DIFF_ROW_MISSING:" + c.id;
      return out;
    }
    changed[c.id] = &c;
  }
  for (const std::string& id : diff.removed) {
    if (row_ids.count(id) != 0) {
      out.error =
          "AICL_PANEL_RENDER_REMOVED_ROW_PRESENT:" + id;
      return out;
    }
  }

  std::int64_t n_ok = 0, n_warn = 0, n_error = 0;
  out.lines.push_back("AICL PANEL seq=" +
                      std::to_string(diff.sequence) +
                      " rows=" + std::to_string(rows.size()));
  if (rows.empty())
    out.lines.push_back("(empty panel)");  // empty rule
  for (const AiclPanelRow& r : rows) {
    switch (r.status_class) {
      case AiclPanelStatusClass::Ok: ++n_ok; break;
      case AiclPanelStatusClass::Warn: ++n_warn; break;
      case AiclPanelStatusClass::Error: ++n_error; break;
    }
    const bool is_added = added_ids.count(r.id) != 0;
    const auto ch = changed.find(r.id);
    std::string line = is_added ? "+ " : ch != changed.end()
                                             ? "* "
                                             : "  ";
    line += "[" +
            panel_fit_tail(
                aicl_panel_status_class_name(r.status_class),
                5) +
            "] ";
    line += panel_fit_tail(
                r.kind == AiclPanelRowKind::Package ? "PKG"
                                                    : "SCRIPT",
                6) +
            " ";
    line += panel_fit_tail(r.title, cfg.title_width) + " ";
    line += panel_fit_tail(r.status, cfg.status_width) + " ";
    line += panel_fit_detail(r.detail, cfg.detail_width);
    std::string suffix;
    if (ch != changed.end()) {
      suffix += " *changed=";
      for (std::size_t i = 0; i < ch->second->fields.size();
           ++i) {
        if (i) suffix += ",";
        suffix += ch->second->fields[i];
      }
    }
    if (!r.error.empty())
      suffix += " error=" + panel_rtrim(panel_fit_tail(
                                r.error, cfg.error_width));
    if (r.jump.valid) {
      suffix += " jump=" +
                panel_rtrim(panel_fit_detail(r.jump.file,
                                             cfg.jump_width)) +
                ":" + std::to_string(r.jump.line);
      if (r.jump.column > 0)
        suffix += ":" + std::to_string(r.jump.column);
    }
    out.lines.push_back(panel_rtrim(line) + suffix);
  }
  for (const std::string& id : diff.removed) {
    std::string line = "- [-----] ";
    line += panel_fit_tail("------", 6) + " ";
    line += panel_fit_tail(id, cfg.title_width) + " ";
    line += panel_fit_tail("REMOVED", cfg.status_width);
    out.lines.push_back(panel_rtrim(line));
  }
  out.lines.push_back(
      "SUMMARY ok=" + std::to_string(n_ok) +
      " warn=" + std::to_string(n_warn) +
      " error=" + std::to_string(n_error) +
      " added=" + std::to_string(diff.added.size()) +
      " removed=" + std::to_string(diff.removed.size()) +
      " changed=" + std::to_string(diff.changed.size()) +
      " unchanged=" + std::to_string(diff.unchanged));
  for (const std::string& l : out.lines) out.text += l + "\n";
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : out.text) {
    h ^= c;
    h *= 1099511628211ull;
  }
  out.hash = h;
  return out;
}

// ============================ M11+ ==========================
// .wmfproj validation -> licence gate -> QEM LOD queue.
enum class WmfprojImportStage {
  Validation,  // pack refused, gate never entered
  Enqueue,     // structural refusal, gate never entered
  Gate,        // licence gate refused, LOD never entered
  Lod,         // gate passed, LOD job failed/refused
  Complete,    // gate passed, QEM LOD job done
};
inline const char* wmfproj_import_stage_name(
    WmfprojImportStage s) {
  switch (s) {
    case WmfprojImportStage::Validation: return "VALIDATION";
    case WmfprojImportStage::Enqueue: return "ENQUEUE";
    case WmfprojImportStage::Gate: return "GATE";
    case WmfprojImportStage::Lod: return "LOD";
    case WmfprojImportStage::Complete: return "COMPLETE";
  }
  return "?";
}

struct WmfprojImportInput {
  std::vector<std::uint8_t> wmfproj_bytes;
  // Gate candidate declaration (caller-supplied; see
  // header note on the two different sha256 digests).
  AssetImportTaskInput task;
  // Caller-supplied LOD source mesh + stats sink for the
  // QEM executor. The mesh is NOT extracted from the
  // pack; toy/synthetic meshes must be declared via
  // toy_fixture_not_formal.
  LodMesh qem_source_mesh;
  LodStatsSink qem_stats_sink;
  bool toy_fixture_not_formal = false;
  int priority = 0;
};

struct WmfprojImportResult {
  std::string error;
  WmfprojImportStage stage = WmfprojImportStage::Validation;
  std::string task_id;
  WmfprojValidation validation;
  bool validation_passed = false;
  bool gate_entered = false;
  bool gate_passed = false;
  bool lod_entered = false;
  bool lod_done = false;
  std::string lod_job_id;
  bool toy_fixture_not_formal = false;
  // Present count of the pipeline actually used. For a
  // toy-requirement pipeline a toy pass makes this 1
  // (toy requirement only, not a formal asset); for the
  // formal Diamond Beach pipeline it is
  // formal_assets_present and stays 0 in every refusal
  // path and until a real licensed asset passes.
  int pipeline_present_count = 0;
  std::vector<std::string> events;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// End-to-end: validate pack, enqueue, licence gate, QEM
// LOD job. The pipeline must be idle (no queued import
// or LOD jobs) so the steps below provably act on THIS
// task; a busy pipeline is named-refused before anything
// is enqueued. Every refusal names its stage in `error`
// and leaves the later stages unentered (assertable via
// the *_entered flags and the pipeline's own queues).
inline WmfprojImportResult import_wmfproj_to_pipeline(
    AssetImportPipeline& pipe,
    const WmfprojImportInput& input) {
  WmfprojImportResult out;
  out.task_id = input.task.task_id;
  out.toy_fixture_not_formal = input.toy_fixture_not_formal;
  auto finish = [&]() {
    out.pipeline_present_count = pipe.formal_assets_present();
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    };
    mix(static_cast<std::uint64_t>(out.stage) + 1);
    for (const std::string& e : out.events)
      for (unsigned char c : e) mix(c);
    for (unsigned char c : out.error) mix(c);
    mix(static_cast<std::uint64_t>(out.pipeline_present_count));
    out.hash = h;
    return out;
  };
  if (input.toy_fixture_not_formal)
    out.events.push_back(
        "WMFPROJ_TOY_FIXTURE_NOT_FORMAL:" + out.task_id);
  // 1. Pack validation. Failure: gate never entered,
  //    nothing enqueued.
  out.validation = validate_wmfproj(input.wmfproj_bytes);
  if (!out.validation.ok()) {
    out.stage = WmfprojImportStage::Validation;
    out.error = "WMFPROJ_IMPORT_VALIDATION_FAILED:" +
                out.validation.error;
    out.events.push_back("WMFPROJ_VALIDATION_FAILED:" +
                         out.task_id + ":" +
                         out.validation.error);
    return finish();
  }
  out.validation_passed = true;
  out.events.push_back("WMFPROJ_VALIDATED:" + out.task_id +
                       ":" + out.validation.project_name);
  if (!pipe.queued_import_order().empty() ||
      !pipe.queued_lod_order().empty()) {
    out.stage = WmfprojImportStage::Enqueue;
    out.error = "WMFPROJ_IMPORT_PIPELINE_NOT_IDLE";
    out.events.push_back("WMFPROJ_IMPORT_REFUSED:" +
                         out.task_id + ":" + out.error);
    return finish();
  }
  // 2. Enqueue (structural refusals: duplicate id,
  //    non-glTF format). Gate still not entered.
  AssetImportTaskInput task = input.task;
  task.priority = input.priority;
  const std::string enqueue_error = pipe.enqueue(task);
  if (!enqueue_error.empty()) {
    out.stage = WmfprojImportStage::Enqueue;
    out.error =
        "WMFPROJ_IMPORT_ENQUEUE_FAILED:" + enqueue_error;
    out.events.push_back("WMFPROJ_IMPORT_REFUSED:" +
                         out.task_id + ":" + enqueue_error);
    return finish();
  }
  // 3. Licence gate (FormalAssetGate via the pipeline).
  //    Refusal: task FAILED by name, no LOD job created.
  out.gate_entered = true;
  const ImportStepResult gate_step = pipe.process_next_import();
  if (!gate_step.ok() || gate_step.task_id != out.task_id) {
    out.stage = WmfprojImportStage::Gate;
    out.error = "WMFPROJ_IMPORT_GATE_STEP_FAILED:" +
                (gate_step.error.empty()
                     ? std::string("WRONG_TASK:") +
                           gate_step.task_id
                     : gate_step.error);
    out.events.push_back("WMFPROJ_GATE_REFUSED:" + out.task_id +
                         ":" + out.error);
    return finish();
  }
  const AssetImportTask* record = pipe.find_task(out.task_id);
  if (record == nullptr ||
      record->state == ImportTaskState::Failed) {
    out.stage = WmfprojImportStage::Gate;
    const std::string reason =
        record == nullptr ? "TASK_RECORD_MISSING"
                          : record->failure_reason;
    out.error = "WMFPROJ_IMPORT_GATE_REFUSED:" + reason;
    out.events.push_back("WMFPROJ_GATE_REFUSED:" + out.task_id +
                         ":" + reason);
    return finish();
  }
  out.gate_passed = true;
  out.lod_job_id = record->lod_job_id;
  out.events.push_back("WMFPROJ_GATE_PASSED:" + out.task_id +
                       ":" + out.lod_job_id);
  // 4. QEM LOD queue: advance11 executor over the
  //    caller-supplied mesh, stats to the caller sink.
  out.lod_entered = true;
  const LodMesh mesh = input.qem_source_mesh;
  LodExecutor executor = make_qem_lod_executor(
      [mesh](const LodGenerationJob&, LodMesh& dst) {
        dst = mesh;
        return std::string("");
      },
      input.qem_stats_sink);
  const ImportStepResult lod_step =
      pipe.process_next_lod(executor);
  record = pipe.find_task(out.task_id);
  if (!lod_step.ok() || record == nullptr ||
      record->state != ImportTaskState::Done) {
    out.stage = WmfprojImportStage::Lod;
    const std::string reason =
        !lod_step.ok() ? lod_step.error
                       : record == nullptr
                             ? "TASK_RECORD_MISSING"
                             : record->failure_reason;
    out.error = "WMFPROJ_IMPORT_LOD_FAILED:" + reason;
    out.events.push_back("WMFPROJ_LOD_FAILED:" + out.task_id +
                         ":" + reason);
    return finish();
  }
  out.stage = WmfprojImportStage::Complete;
  out.lod_done = true;
  out.events.push_back("WMFPROJ_LOD_DONE:" + out.task_id +
                       ":" + out.lod_job_id);
  return finish();
}

}  // namespace wf::milestone
