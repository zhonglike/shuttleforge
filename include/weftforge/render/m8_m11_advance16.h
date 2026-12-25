// Shuttleforge M8-M11 advance, sixteenth cut
// (2026-12-26, based on advance15). Data-layer pieces
// only:
//
//  M10+: AV offset series SVG export -- the advance15
//      downsampled AvOffsetSeriesViz rendered to a
//      standalone SVG document string (a plain file
//      artifact: no script, no external references, no
//      web runtime; opening it needs nothing but an SVG
//      viewer). Mean polyline, min/max band polygon
//      (peaks survive inside the band, never averaged
//      away), one peak point per bucket, the zero line,
//      axis tick labels (t in s, offset in ms) and a
//      legend. The caller title is XML-escaped
//      (& < > " ') and control characters are folded to
//      spaces, so a hostile title cannot break out of
//      the <title>/<text> elements. Empty/failed viz,
//      structurally invalid buckets (non-finite, count
//      <= 0, min > mean/peak > max, backwards time) and
//      out-of-range canvas sizes are named refusals; a
//      refusal exports no partial SVG. Output is
//      deterministic (fixed layout, fixed 2-decimal
//      coordinates, FNV hash over the document bytes).
//      No real vsync / GPU / audio device (NOT_VERIFIED
//      beyond the advance15 model).
//
//  M11+: import batch, real thread pool -- the
//      advance15 batch job model (ImportBatchItem)
//      executed by a bounded pool of real std::thread
//      workers (1..kImportBatchThreadedMaxWorkers,
//      named refusal outside), replacing advance15's
//      honest SIMULATED_WAVES_NO_THREADS with actual
//      concurrency. Each job runs
//      import_wmfproj_to_pipeline on its OWN
//      AssetImportPipeline instance built from a copy
//      of the caller's requirement list: no pipeline,
//      gate or queue state is shared between threads,
//      so there is no shared mutable state to race on.
//      The caller's qem_stats_sink is likewise never
//      invoked from a worker: when present it is
//      swapped for a per-job capture sink, and the
//      original sinks are replayed on the calling
//      thread after the join, in deterministic schedule
//      order (a missing sink stays missing, preserving
//      the LOD_STATS_SINK_MISSING failure). Results are
//      collected into pre-sized per-schedule slots and
//      summarised sorted by item_id, exactly like
//      advance15; the report hash is a canonical hash
//      over schedule order + per-item stage/error/
//      events/flags that deliberately excludes worker
//      count, wave/slot shape and the accumulating
//      pipeline_present_count, so the same batch hashes
//      identically at workers=1, workers=N, and under
//      the advance15 serial executor (proven in tests
//      via import_batch_canonical_hash on both report
//      types). Single-asset failure -- including a C++
//      exception escaping a job -- is isolated into its
//      item result; the pool never dies with a job.
//      Two jobs naming the same requirement_id are
//      named-refused before anything runs: per-job
//      pipelines cannot arbitrate a shared requirement
//      (serially the second would meet
//      FORMAL_GATE_ALREADY_PRESENT), and silently
//      diverging from serial semantics would be worse
//      than refusing. Toy-fixture batches report
//      formal_assets_present == 0 always;
//      pipeline_present_count is the count of distinct
//      gate-passed requirements (toy passes disclosed
//      there, never as formal). max_concurrent_observed
//      is measured with an atomic in-flight counter and
//      excluded from the hash (it is timing, not data).
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
// A3 online channel still needs owner authorization,
// not done; nothing here widens AiPolicy.
#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance15.h"

namespace wf::milestone {

// ============================ M10+ ==========================
// Standalone SVG export of the advance15 offset viz.
struct AvOffsetSvgConfig {
  int width = 960;
  int height = 420;
  // Empty = default title (disclosed in the result).
  std::string title;
};

struct AvOffsetSvg {
  std::string error;  // "" when svg is a full document
  std::string svg;    // empty on refusal, never partial
  std::string title;  // title actually rendered (raw)
  int width = 0;
  int height = 0;
  std::int64_t point_count = 0;  // buckets plotted
  double t_min_s = 0.0;          // x domain actually used
  double t_max_s = 0.0;
  double y_min_ms = 0.0;  // y domain actually used
  double y_max_ms = 0.0;  // (zero always inside)
  double zero_y_px = 0.0;
  // Largest-|peak| bucket's peak point, in pixels.
  double peak_x_px = 0.0;
  double peak_y_px = 0.0;
  double peak_ms = 0.0;
  std::uint64_t hash = 0;  // FNV-1a over svg bytes
  bool ok() const { return error.empty(); }
};

namespace advance16_detail {
// XML-escape text content / attribute values. Control
// characters (except tab) fold to a space first, so the
// document stays well-formed for any caller title.
inline std::string xml_escape(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&apos;"; break;
      default:
        out += (c < 0x20 && c != '\t')
                   ? ' '
                   : static_cast<char>(c);
    }
  }
  return out;
}
// Fixed 2-decimal coordinate; -0.00 normalises to 0.00
// so equal geometry always serialises identically.
inline std::string px(double v) {
  if (std::abs(v) < 0.005) v = 0.0;
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.2f", v);
  return buf;
}
// Compact axis label (4 significant digits).
inline std::string label_num(double v) {
  if (v == 0.0) v = 0.0;  // fold -0
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.4g", v);
  return buf;
}
}  // namespace advance16_detail

// Render `viz` to a standalone SVG document. Named
// refusals (no partial document): failed viz
// (AV_OFFSET_SVG_SOURCE_ERROR:<viz error>), no points
// (AV_OFFSET_SVG_EMPTY), invalid bucket
// (AV_OFFSET_SVG_BUCKET_INVALID:<i>:<reason>), canvas
// outside 200..4000 x 120..4000
// (AV_OFFSET_SVG_SIZE_INVALID:<w>x<h>).
inline AvOffsetSvg av_offset_series_svg(
    const AvOffsetSeriesViz& viz,
    const AvOffsetSvgConfig& cfg = {}) {
  using advance16_detail::label_num;
  using advance16_detail::px;
  using advance16_detail::xml_escape;
  AvOffsetSvg out;
  out.width = cfg.width;
  out.height = cfg.height;
  out.title = cfg.title.empty()
                  ? "AV offset (ms) vs t (s)"
                  : cfg.title;
  if (cfg.width < 200 || cfg.width > 4000 ||
      cfg.height < 120 || cfg.height > 4000) {
    out.error = "AV_OFFSET_SVG_SIZE_INVALID:" +
                std::to_string(cfg.width) + "x" +
                std::to_string(cfg.height);
    return out;
  }
  if (!viz.ok()) {
    out.error = "AV_OFFSET_SVG_SOURCE_ERROR:" + viz.error;
    return out;
  }
  if (viz.points.empty()) {
    out.error = "AV_OFFSET_SVG_EMPTY";
    return out;
  }
  for (std::size_t i = 0; i < viz.points.size(); ++i) {
    const AvOffsetBucket& p = viz.points[i];
    const char* bad = nullptr;
    if (!std::isfinite(p.t_start_s) ||
        !std::isfinite(p.t_end_s) ||
        !std::isfinite(p.min_ms) ||
        !std::isfinite(p.max_ms) ||
        !std::isfinite(p.mean_ms) ||
        !std::isfinite(p.peak_ms))
      bad = "NONFINITE";
    else if (p.count <= 0)
      bad = "COUNT_NOT_POSITIVE";
    else if (p.t_end_s < p.t_start_s)
      bad = "TIME_BACKWARDS";
    else if (i > 0 &&
             p.t_start_s < viz.points[i - 1].t_start_s)
      bad = "TIME_NOT_MONOTONIC";
    else if (p.min_ms > p.max_ms)
      bad = "MIN_ABOVE_MAX";
    else if (p.mean_ms < p.min_ms - 1e-9 ||
             p.mean_ms > p.max_ms + 1e-9)
      bad = "MEAN_OUTSIDE_MIN_MAX";
    else if (p.peak_ms < p.min_ms - 1e-9 ||
             p.peak_ms > p.max_ms + 1e-9)
      bad = "PEAK_OUTSIDE_MIN_MAX";
    if (bad != nullptr) {
      out.error = "AV_OFFSET_SVG_BUCKET_INVALID:" +
                  std::to_string(i) + ":" + bad;
      return out;
    }
  }

  // Domains. Zero is always inside the y domain (the
  // zero line is the reference the offsets read
  // against); a flat series still gets a finite span.
  double y_lo = std::min(0.0, viz.source_min_ms);
  double y_hi = std::max(0.0, viz.source_max_ms);
  for (const AvOffsetBucket& p : viz.points) {
    y_lo = std::min(y_lo, p.min_ms);
    y_hi = std::max(y_hi, p.max_ms);
  }
  if (y_hi - y_lo < 1e-9) {
    y_lo -= 0.5;
    y_hi += 0.5;
  }
  const double y_pad = 0.05 * (y_hi - y_lo);
  y_lo -= y_pad;
  y_hi += y_pad;
  double t_lo = viz.points.front().t_start_s;
  double t_hi = viz.points.back().t_end_s;
  if (t_hi - t_lo < 1e-9) {
    t_lo -= 0.5;
    t_hi += 0.5;
  }
  out.t_min_s = t_lo;
  out.t_max_s = t_hi;
  out.y_min_ms = y_lo;
  out.y_max_ms = y_hi;
  out.point_count =
      static_cast<std::int64_t>(viz.points.size());

  // Fixed layout: left axis labels, title on top, x
  // labels + legend at the bottom.
  const double ml = 64.0, mr = 16.0, mt = 36.0, mb = 44.0;
  const double plot_w = cfg.width - ml - mr;
  const double plot_h = cfg.height - mt - mb;
  auto x_px = [&](double t) {
    return ml + (t - t_lo) / (t_hi - t_lo) * plot_w;
  };
  auto y_px = [&](double ms) {
    return mt + (y_hi - ms) / (y_hi - y_lo) * plot_h;
  };
  out.zero_y_px = y_px(0.0);

  std::vector<double> xs, mean_ys, min_ys, max_ys, peak_ys;
  std::size_t peak_idx = 0;
  for (std::size_t i = 0; i < viz.points.size(); ++i) {
    const AvOffsetBucket& p = viz.points[i];
    xs.push_back(x_px(0.5 * (p.t_start_s + p.t_end_s)));
    mean_ys.push_back(y_px(p.mean_ms));
    min_ys.push_back(y_px(p.min_ms));
    max_ys.push_back(y_px(p.max_ms));
    peak_ys.push_back(y_px(p.peak_ms));
    if (std::abs(p.peak_ms) >
        std::abs(viz.points[peak_idx].peak_ms))
      peak_idx = i;
  }
  out.peak_ms = viz.points[peak_idx].peak_ms;
  out.peak_x_px = xs[peak_idx];
  out.peak_y_px = peak_ys[peak_idx];

  const std::string title_esc = xml_escape(out.title);
  std::string s;
  s += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
  s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" +
       std::to_string(cfg.width) + "\" height=\"" +
       std::to_string(cfg.height) + "\" viewBox=\"0 0 " +
       std::to_string(cfg.width) + " " +
       std::to_string(cfg.height) + "\">\n";
  s += "<title>" + title_esc + "</title>\n";
  s += "<desc>wf-av-offset-svg version=1 strategy=" +
       std::string(av_series_downsample_strategy_name(
           viz.strategy)) +
       " source_samples=" +
       std::to_string(viz.source_samples) +
       " points=" + std::to_string(out.point_count) +
       " source_peak_ms=" + label_num(viz.source_peak_ms) +
       "</desc>\n";
  s += "<rect x=\"0\" y=\"0\" width=\"" +
       std::to_string(cfg.width) + "\" height=\"" +
       std::to_string(cfg.height) +
       "\" fill=\"#ffffff\"/>\n";
  s += "<text x=\"" + px(cfg.width / 2.0) +
       "\" y=\"22\" text-anchor=\"middle\" "
       "font-family=\"sans-serif\" font-size=\"14\" "
       "fill=\"#111111\">" +
       title_esc + "</text>\n";
  // Plot frame.
  s += "<rect x=\"" + px(ml) + "\" y=\"" + px(mt) +
       "\" width=\"" + px(plot_w) + "\" height=\"" +
       px(plot_h) +
       "\" fill=\"none\" stroke=\"#999999\" "
       "stroke-width=\"1\"/>\n";
  // Min/max band: max edge forward, min edge back.
  s += "<polygon id=\"min-max-band\" fill=\"#7fb3d5\" "
       "fill-opacity=\"0.35\" stroke=\"none\" points=\"";
  for (std::size_t i = 0; i < xs.size(); ++i) {
    if (i) s += " ";
    s += px(xs[i]) + "," + px(max_ys[i]);
  }
  for (std::size_t i = xs.size(); i-- > 0;) {
    s += " " + px(xs[i]) + "," + px(min_ys[i]);
  }
  s += "\"/>\n";
  // Zero line (the sync reference).
  s += "<line id=\"zero-line\" x1=\"" + px(ml) +
       "\" y1=\"" + px(out.zero_y_px) + "\" x2=\"" +
       px(ml + plot_w) + "\" y2=\"" + px(out.zero_y_px) +
       "\" stroke=\"#555555\" stroke-width=\"1\" "
       "stroke-dasharray=\"4 3\"/>\n";
  // Mean polyline.
  s += "<polyline id=\"mean-line\" fill=\"none\" "
       "stroke=\"#1a5276\" stroke-width=\"1.5\" points=\"";
  for (std::size_t i = 0; i < xs.size(); ++i) {
    if (i) s += " ";
    s += px(xs[i]) + "," + px(mean_ys[i]);
  }
  s += "\"/>\n";
  // One peak point per bucket: the signed extreme the
  // downsample preserved, plotted where it happened.
  for (std::size_t i = 0; i < xs.size(); ++i) {
    s += "<circle class=\"peak-point\" cx=\"" + px(xs[i]) +
         "\" cy=\"" + px(peak_ys[i]) +
         "\" r=\"2.5\" fill=\"#c0392b\"/>\n";
  }
  // Axis tick labels: y hi / 0 / lo, x start / end.
  auto y_label = [&](double ms) {
    s += "<text x=\"" + px(ml - 6) + "\" y=\"" +
         px(y_px(ms) + 4) +
         "\" text-anchor=\"end\" "
         "font-family=\"sans-serif\" font-size=\"11\" "
         "fill=\"#333333\">" +
         label_num(ms) + "</text>\n";
  };
  y_label(y_hi);
  y_label(0.0);
  y_label(y_lo);
  s += "<text x=\"" + px(ml) + "\" y=\"" +
       px(mt + plot_h + 16) +
       "\" text-anchor=\"middle\" "
       "font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#333333\">" +
       label_num(t_lo) + "</text>\n";
  s += "<text x=\"" + px(ml + plot_w) + "\" y=\"" +
       px(mt + plot_h + 16) +
       "\" text-anchor=\"middle\" "
       "font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#333333\">" +
       label_num(t_hi) + "</text>\n";
  // Axis titles + legend.
  s += "<text x=\"" + px(ml + plot_w / 2) + "\" y=\"" +
       px(cfg.height - 6) +
       "\" text-anchor=\"middle\" "
       "font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#333333\">t (s)</text>\n";
  s += "<text x=\"14\" y=\"" + px(mt + plot_h / 2) +
       "\" text-anchor=\"middle\" "
       "font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#333333\" transform=\"rotate(-90 14 " +
       px(mt + plot_h / 2) + ")\">offset (ms)</text>\n";
  s += "<text x=\"" + px(ml + 8) + "\" y=\"" +
       px(mt + 14) +
       "\" font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#1a5276\">mean</text>\n";
  s += "<text x=\"" + px(ml + 52) + "\" y=\"" +
       px(mt + 14) +
       "\" font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#7fb3d5\">min/max band</text>\n";
  s += "<text x=\"" + px(ml + 132) + "\" y=\"" +
       px(mt + 14) +
       "\" font-family=\"sans-serif\" font-size=\"11\" "
       "fill=\"#c0392b\">peak</text>\n";
  s += "</svg>\n";

  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) {
    h ^= c;
    h *= 1099511628211ull;
  }
  out.hash = h;
  out.svg = std::move(s);
  return out;
}

// ============================ M11+ ==========================
// Real bounded thread pool over the advance15 job model.
inline constexpr const char* kImportBatchThreadedModel =
    "REAL_THREAD_POOL_PER_JOB_PIPELINE";
inline constexpr int kImportBatchThreadedMaxWorkers = 32;

struct ImportBatchThreadedConfig {
  // Real worker threads. Valid range
  // 1..kImportBatchThreadedMaxWorkers; anything else is
  // named-refused before any thread spawns. Effective
  // workers clamp to the batch size (disclosed).
  int workers = 1;
  // Optional instrumentation, called on the worker
  // thread at each job start with the item_id. It must
  // be thread-safe; throwing fails that one job by name
  // (IMPORT_BATCH_THREADED_JOB_EXCEPTION) and never
  // kills the pool. Excluded from the report hash.
  std::function<void(const std::string& item_id)>
      job_start_observer;
};

struct ImportBatchThreadedItemResult {
  ImportBatchItemResult base;  // item_id/schedule/result
  // Deterministic slot the schedule assigns
  // (schedule_index % effective workers). The thread
  // that actually ran the job may differ under dynamic
  // work claiming; that timing fact is not reported as
  // data.
  int worker_slot = 0;
  // "" unless a C++ exception escaped the job.
  std::string exception_error;
};

struct ImportBatchThreadedReport {
  std::string error;  // batch-level refusal only
  std::string schedule_model = kImportBatchThreadedModel;
  int workers_requested = 0;
  int workers_effective = 0;  // min(workers, total)
  // Measured peak in-flight jobs (atomic counter).
  // Timing, not data: excluded from the hash.
  int max_concurrent_observed = 0;
  std::vector<std::string> schedule_order;  // item ids
  // Per-item results sorted by item_id (deterministic
  // report order, independent of completion order).
  std::vector<ImportBatchThreadedItemResult> items;
  std::int64_t total = 0;
  std::int64_t succeeded = 0;
  std::int64_t failed = 0;  // includes exception jobs
  std::map<std::string, std::int64_t> failure_reason_counts;
  std::map<std::string, std::int64_t> stage_counts;
  // Original stats sinks replayed after the join; a
  // throwing sink is recorded here by item, never
  // propagated into the pool or lost silently.
  std::vector<std::string> sink_replay_errors;
  bool toy_fixture_not_formal = false;
  // Distinct gate-passed requirements across the batch.
  int pipeline_present_count = 0;
  // Toy batches always 0; a non-toy batch reports the
  // gate-passed count, which stays 0 until a real
  // licensed asset passes.
  int formal_assets_present = 0;
  // Canonical hash (see import_batch_canonical_hash):
  // identical for workers=1..N and for the advance15
  // serial executor on the same accepted batch.
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
  bool all_succeeded() const {
    return ok() && failed == 0 && total > 0 &&
           sink_replay_errors.empty();
  }
};

namespace advance16_detail {
struct CanonicalBatchItem {
  std::string item_id;
  int schedule_index = 0;
  WmfprojImportStage stage = WmfprojImportStage::Validation;
  std::string error;
  std::vector<std::string> events;
  bool gate_passed = false;
  bool lod_done = false;
  std::string exception_error;
};
// Canonical batch hash: schedule order + per-item
// outcome data only. Worker count, wave/slot shape,
// completion order and the accumulating
// pipeline_present_count are excluded by design, which
// is what makes serial and threaded runs comparable.
inline std::uint64_t canonical_batch_hash(
    const std::vector<std::string>& schedule_order,
    std::vector<CanonicalBatchItem> items,
    std::int64_t succeeded, std::int64_t failed) {
  std::sort(items.begin(), items.end(),
            [](const CanonicalBatchItem& a,
               const CanonicalBatchItem& b) {
              return a.item_id < b.item_id;
            });
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  auto mix_str = [&mix](const std::string& s) {
    for (unsigned char c : s) mix(c);
    mix(0xffu);
  };
  for (const std::string& id : schedule_order) mix_str(id);
  for (const CanonicalBatchItem& r : items) {
    mix_str(r.item_id);
    mix(static_cast<std::uint64_t>(r.schedule_index));
    mix(static_cast<std::uint64_t>(r.stage) + 1);
    mix_str(r.error);
    for (const std::string& e : r.events) mix_str(e);
    mix(r.gate_passed ? 1u : 2u);
    mix(r.lod_done ? 3u : 4u);
    mix_str(r.exception_error);
  }
  mix(static_cast<std::uint64_t>(succeeded));
  mix(static_cast<std::uint64_t>(failed));
  return h;
}
}  // namespace advance16_detail

// Canonical hash of an advance15 serial report, in the
// same form the threaded report carries: equal hashes
// mean the threaded run reproduced the serial outcomes
// item for item (stage, error, events, gate/LOD flags).
inline std::uint64_t import_batch_canonical_hash(
    const ImportBatchReport& r) {
  std::vector<advance16_detail::CanonicalBatchItem> items;
  for (const ImportBatchItemResult& item : r.items) {
    advance16_detail::CanonicalBatchItem c;
    c.item_id = item.item_id;
    c.schedule_index = item.schedule_index;
    c.stage = item.result.stage;
    c.error = item.result.error;
    c.events = item.result.events;
    c.gate_passed = item.result.gate_passed;
    c.lod_done = item.result.lod_done;
    items.push_back(std::move(c));
  }
  return advance16_detail::canonical_batch_hash(
      r.schedule_order, std::move(items), r.succeeded,
      r.failed);
}
inline std::uint64_t import_batch_canonical_hash(
    const ImportBatchThreadedReport& r) {
  std::vector<advance16_detail::CanonicalBatchItem> items;
  for (const ImportBatchThreadedItemResult& item : r.items) {
    advance16_detail::CanonicalBatchItem c;
    c.item_id = item.base.item_id;
    c.schedule_index = item.base.schedule_index;
    c.stage = item.base.result.stage;
    c.error = item.base.result.error;
    c.events = item.base.result.events;
    c.gate_passed = item.base.result.gate_passed;
    c.lod_done = item.base.result.lod_done;
    c.exception_error = item.exception_error;
    items.push_back(std::move(c));
  }
  return advance16_detail::canonical_batch_hash(
      r.schedule_order, std::move(items), r.succeeded,
      r.failed);
}

// Run a batch on a real bounded thread pool. Shape
// errors refuse the whole batch by name before any
// thread spawns (advance15 shape rules, same names,
// plus IMPORT_BATCH_THREADED_WORKERS_INVALID,
// IMPORT_BATCH_THREADED_DUPLICATE_REQUIREMENT and
// IMPORT_BATCH_THREADED_REQUIREMENTS_INVALID);
// per-asset failures and job exceptions are isolated
// into their item result. `requirements` is copied per
// job into that job's own pipeline (default: the
// Diamond Beach formal requirements); the gate file
// reader is the default filesystem reader.
inline ImportBatchThreadedReport run_import_batch_threaded(
    const std::vector<ImportBatchItem>& items,
    const ImportBatchThreadedConfig& cfg = {},
    std::vector<FormalAssetRequirement> requirements =
        diamond_beach_formal_requirements()) {
  ImportBatchThreadedReport out;
  out.workers_requested = cfg.workers;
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
    // Per-job pipelines cannot arbitrate one shared
    // requirement; refuse instead of diverging from
    // serial FORMAL_GATE_ALREADY_PRESENT semantics.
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

  // Deterministic schedule, same rule as advance15:
  // priority desc, item_id asc, submission-order free.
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

  // Pre-sized result slots, one per schedule position:
  // each worker writes only the slot it claimed, the
  // vector never resizes under the pool.
  struct JobSlot {
    ImportBatchThreadedItemResult result;
    // Captured LOD stats for post-join sink replay.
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
      const int now =
          in_flight.fetch_add(1, std::memory_order_relaxed) +
          1;
      int prev_max = max_observed.load(
          std::memory_order_relaxed);
      while (now > prev_max &&
             !max_observed.compare_exchange_weak(
                 prev_max, now, std::memory_order_relaxed)) {
      }
      JobSlot& slot = slots[i];
      ImportBatchThreadedItemResult& r = slot.result;
      r.base.item_id = order[i]->item_id;
      r.base.schedule_index = static_cast<int>(i);
      r.base.wave = static_cast<int>(i) / eff;
      r.base.slot = static_cast<int>(i) % eff;
      r.worker_slot = r.base.slot;
      try {
        if (cfg.job_start_observer)
          cfg.job_start_observer(order[i]->item_id);
        // Own pipeline, own input copy: nothing mutable
        // is shared with other jobs or the caller. The
        // caller's stats sink is swapped for a capture
        // sink (replayed after the join); a missing sink
        // stays missing so its named failure survives.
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
        r.base.result =
            import_wmfproj_to_pipeline(pipe, input);
      } catch (const std::exception& e) {
        r.exception_error =
            "IMPORT_BATCH_THREADED_JOB_EXCEPTION:" +
            order[i]->item_id + ":" + e.what();
        r.base.result.error = r.exception_error;
      } catch (...) {
        r.exception_error =
            "IMPORT_BATCH_THREADED_JOB_EXCEPTION:" +
            order[i]->item_id + ":unknown";
        r.base.result.error = r.exception_error;
      }
      in_flight.fetch_sub(1, std::memory_order_relaxed);
    }
  };

  if (eff == 1) {
    worker();  // serial path: same code, calling thread
  } else {
    std::vector<std::thread> pool;
    pool.reserve(static_cast<std::size_t>(eff));
    for (int w = 0; w < eff; ++w) pool.emplace_back(worker);
    for (std::thread& t : pool) t.join();
  }
  out.max_concurrent_observed =
      max_observed.load(std::memory_order_relaxed);

  // Replay original stats sinks on this thread, in
  // schedule order: caller sinks never run concurrently
  // and observe a deterministic sequence.
  for (std::size_t i = 0; i < order.size(); ++i) {
    JobSlot& slot = slots[i];
    if (!slot.sink_captured) continue;
    const LodStatsSink& sink = order[i]->input.qem_stats_sink;
    if (!sink) continue;  // capture implies it existed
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
    ImportBatchThreadedItemResult& r = slots[i].result;
    if (r.base.result.ok() && r.exception_error.empty()) {
      ++out.succeeded;
    } else {
      ++out.failed;
      ++out.failure_reason_counts[r.base.result.error];
    }
    ++out.stage_counts[wmfproj_import_stage_name(
        r.base.result.stage)];
    if (r.base.result.gate_passed)
      gate_passed_requirements.insert(
          order[i]->input.task.candidate.requirement_id);
    out.items.push_back(std::move(r));
  }
  std::sort(out.items.begin(), out.items.end(),
            [](const ImportBatchThreadedItemResult& a,
               const ImportBatchThreadedItemResult& b) {
              return a.base.item_id < b.base.item_id;
            });
  out.pipeline_present_count =
      static_cast<int>(gate_passed_requirements.size());
  out.formal_assets_present =
      out.toy_fixture_not_formal
          ? 0
          : out.pipeline_present_count;
  out.hash = import_batch_canonical_hash(out);
  return out;
}

}  // namespace wf::milestone
