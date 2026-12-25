// Shuttleforge M8-M11 advance, fifteenth cut
// (2026-12-26, based on advance14). Data-layer pieces
// only:
//
//  M9+: VbvProfile registry -- named strict-VBV encode
//      profiles over the advance10 VbvProfile. Builtin
//      (sealed/immutable) registry carries exactly two
//      entries: "default_2m" (avg 2.0M, maxrate 2.4M,
//      bufsize 600k; VBV bucket bound maxrate+bufsize =
//      3.0Mbps == the 3.0Mbps sliding-1s window cap, so
//      the window is guaranteed <= cap by the bucket
//      derivation; the default) and "tight_2p5m" (avg
//      2.5M, maxrate 2.8M, bufsize 560k; bound 3.36Mbps
//      > the 3.0Mbps cap, explicitly annotated NOT
//      guaranteed to keep any sliding 1s window
//      <= 3.0Mbps -- higher average spend bought with
//      the window guarantee given up, never hidden).
//      Lookup by name; unknown names are named-refused
//      (VBV_PROFILE_UNKNOWN:<name>, known names listed).
//      A custom (unsealed) registry refuses duplicate
//      names, a second default, empty names and
//      structurally invalid profiles by name; a profile
//      whose bound exceeds its cap is accepted only
//      with guarantees_window_cap=false disclosed on
//      the entry. The builtin registry is sealed:
//      registration into it is named-refused
//      (VBV_PROFILE_REGISTRY_IMMUTABLE). Deterministic
//      hash over the entries. tools/m9_capture_chain.sh
//      mirrors the two names via M9_PROFILE (explicit
//      M9_BITRATE/M9_MAXRATE/M9_BUFSIZE/
//      M9_WINDOW_CAP_BPS env override the profile field
//      by field; unknown profile named-refused there
//      too). No hardware encode; real GPU NOT_VERIFIED.
//
//  M10+: full-film offset time-series visualisation
//      data -- the advance14 FullFilmAlignReport does
//      not retain per-tick offsets, so
//      build_full_film_offset_series re-runs the same
//      document/config through simulate_dissolve_align
//      and proves it is the same simulation the report
//      summarised (source_hash equality, named refusal
//      on mismatch), yielding (t_s, offset_ms,
//      dissolving) samples on the vsync grid.
//      downsample_av_offset_series reduces a series to
//      a target point count with the named
//      MIN_MAX_MEAN_PEAK_PRESERVING strategy: contiguous
//      buckets, each carrying t range, count, min, max,
//      mean, the signed peak (largest |offset|, first
//      on ties -- peaks survive downsampling, they are
//      never averaged away) and dissolving-tick count.
//      Target >= sample count is disclosed
//      (downsampled=false, one bucket per sample), not
//      padded. Empty series, non-positive target,
//      non-finite sample and non-monotonic time are
//      named refusals. JSON export is stable (fixed key
//      order, advance13 number formatting); the
//      full-film variant embeds the report summary
//      (duration/drift/cuts/cut p95/report hash) beside
//      the points. Deterministic hash. No real vsync /
//      GPU / audio device (NOT_VERIFIED beyond model).
//
//  M11+: import-pipeline batch queue -- many
//      WmfprojImportInput items run through the
//      advance14 import_wmfproj_to_pipeline on one
//      AssetImportPipeline under a concurrency-limit
//      parameter. Scheduling model is named and honest:
//      SIMULATED_WAVES_NO_THREADS -- items are ordered
//      deterministically (priority desc, item_id asc,
//      independent of submission order), grouped into
//      waves of at most concurrency_limit in-flight
//      slots, and executed sequentially in schedule
//      order; no threads are spawned and no parallel
//      speedup is claimed (the pipeline itself is not
//      thread-safe, so real parallelism would need
//      per-asset pipelines -- not done, not faked).
//      Single-asset failure is isolated: its named
//      stage/reason is recorded and the remaining items
//      still run. Batch-level shape errors (empty
//      batch, duplicate item/task id, item/task id
//      mismatch, mixed toy and non-toy items, invalid
//      concurrency, busy pipeline) are named-refused
//      before anything runs. The summary report sorts
//      items by item_id, counts successes/failures,
//      failure reasons and stages (deterministic map
//      order), and carries a deterministic hash.
//      Toy-fixture batches report formal_assets_present
//      == 0 always (toy passes count only in
//      pipeline_present_count, disclosed separately);
//      a non-toy batch reports the pipeline's real
//      formal count, which stays 0 until a real
//      licensed asset passes the gate.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
// A3 online channel still needs owner authorization,
// not done; nothing here widens AiPolicy.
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

#include "weftforge/render/m8_m11_advance14.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Named VbvProfile registry (advance10 profile + bound).
inline std::int64_t vbv_window_bound_bps(
    const VbvProfile& p) {
  return p.maxrate_bps + p.bufsize_bits;
}

inline constexpr const char* kVbvProfileDefaultName =
    "default_2m";
inline constexpr const char* kVbvProfileTightName =
    "tight_2p5m";

struct VbvProfileEntry {
  std::string name;
  VbvProfile profile;
  bool is_default = false;
  std::int64_t window_bound_bps = 0;  // maxrate + bufsize
  // True only when bound <= window cap: the bucket
  // derivation then guarantees every sliding 1s window
  // fits the cap. False is disclosed, never repaired.
  bool guarantees_window_cap = false;
  std::string guarantee_note;
};

struct VbvProfileLookup {
  std::string error;  // "" when found
  VbvProfileEntry entry;
  bool found = false;
  bool ok() const { return error.empty() && found; }
};

class VbvProfileRegistry {
 public:
  // Register one named profile. Named refusals: sealed
  // registry, empty/duplicate name, second default, and
  // structurally invalid profile (advance10 validation;
  // bound-exceeds-cap alone is accepted with
  // guarantees_window_cap=false on the entry).
  std::string register_profile(const std::string& name,
                               const VbvProfile& profile,
                               std::string guarantee_note,
                               bool is_default = false) {
    if (sealed_)
      return "VBV_PROFILE_REGISTRY_IMMUTABLE:" + name;
    if (name.empty()) return "VBV_PROFILE_NAME_EMPTY";
    if (find_entry(name) != nullptr)
      return "VBV_PROFILE_DUPLICATE:" + name;
    if (is_default && default_name_.empty() == false)
      return "VBV_PROFILE_DEFAULT_DUPLICATE:" + name;
    const VbvValidation v = validate_vbv_profile(profile);
    if (!v.ok() &&
        v.error.rfind("VBV_WINDOW_BOUND_EXCEEDS_CAP", 0) != 0)
      return "VBV_PROFILE_INVALID:" + name + ":" + v.error;
    VbvProfileEntry e;
    e.name = name;
    e.profile = profile;
    e.is_default = is_default;
    e.window_bound_bps = vbv_window_bound_bps(profile);
    e.guarantees_window_cap =
        e.window_bound_bps <= v.window_cap_bps;
    e.guarantee_note = std::move(guarantee_note);
    if (is_default) default_name_ = name;
    entries_.push_back(std::move(e));
    return "";
  }
  void seal() { sealed_ = true; }
  bool sealed() const { return sealed_; }
  std::size_t size() const { return entries_.size(); }
  // Deterministic (sorted) name list.
  std::vector<std::string> names() const {
    std::vector<std::string> out;
    for (const VbvProfileEntry& e : entries_)
      out.push_back(e.name);
    std::sort(out.begin(), out.end());
    return out;
  }
  VbvProfileLookup find(const std::string& name) const {
    VbvProfileLookup out;
    const VbvProfileEntry* e = find_entry(name);
    if (e == nullptr) {
      out.error = "VBV_PROFILE_UNKNOWN:" + name + ":known=";
      const std::vector<std::string> known = names();
      for (std::size_t i = 0; i < known.size(); ++i) {
        if (i) out.error += ",";
        out.error += known[i];
      }
      return out;
    }
    out.entry = *e;
    out.found = true;
    return out;
  }
  VbvProfileLookup default_entry() const {
    if (default_name_.empty()) {
      VbvProfileLookup out;
      out.error = "VBV_PROFILE_NO_DEFAULT";
      return out;
    }
    return find(default_name_);
  }
  std::uint64_t hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
    };
    std::vector<const VbvProfileEntry*> sorted;
    for (const VbvProfileEntry& e : entries_)
      sorted.push_back(&e);
    std::sort(sorted.begin(), sorted.end(),
              [](const VbvProfileEntry* a,
                 const VbvProfileEntry* b) {
                return a->name < b->name;
              });
    for (const VbvProfileEntry* e : sorted) {
      for (unsigned char c : e->name) mix(c);
      mix(0xffu);
      mix(static_cast<std::uint64_t>(e->profile.bitrate_bps));
      mix(static_cast<std::uint64_t>(e->profile.maxrate_bps));
      mix(static_cast<std::uint64_t>(e->profile.bufsize_bits));
      mix(static_cast<std::uint64_t>(
          e->profile.window_cap_bps));
      mix(static_cast<std::uint64_t>(
          std::llround(e->profile.fps * 1000.0)));
      mix(e->is_default ? 1u : 2u);
      mix(e->guarantees_window_cap ? 3u : 4u);
    }
    return h;
  }

 private:
  const VbvProfileEntry* find_entry(
      const std::string& name) const {
    for (const VbvProfileEntry& e : entries_)
      if (e.name == name) return &e;
    return nullptr;
  }
  std::vector<VbvProfileEntry> entries_;
  std::string default_name_;
  bool sealed_ = false;
};

// The builtin registry: exactly the two named capture
// profiles, sealed immutable. default_2m is the
// advance10 default (bound 3.0M == cap, guaranteed);
// tight_2p5m spends a 2.5M average under a 2.8M/560k
// bucket whose 3.36M bound does NOT guarantee the
// 3.0M sliding-window cap.
inline VbvProfileRegistry vbv_profile_registry_builtin() {
  VbvProfileRegistry reg;
  VbvProfile def;  // 2.0M / 2.4M / 600k, cap 3.0M, 24fps
  reg.register_profile(
      kVbvProfileDefaultName, def,
      "VBV bound 3.0Mbps == window cap 3.0Mbps; sliding "
      "1s window guaranteed <= 3.0Mbps by bucket bound",
      /*is_default=*/true);
  VbvProfile tight;
  tight.bitrate_bps = 2'500'000;
  tight.maxrate_bps = 2'800'000;
  tight.bufsize_bits = 560'000;
  tight.fps = 24.0;
  tight.window_cap_bps = 3'000'000;
  reg.register_profile(
      kVbvProfileTightName, tight,
      "VBV bound 3.36Mbps > window cap 3.0Mbps; sliding "
      "1s window <= 3.0Mbps NOT guaranteed (higher "
      "average spend, window guarantee given up)",
      /*is_default=*/false);
  reg.seal();
  return reg;
}

inline VbvProfileLookup vbv_profile_lookup(
    const std::string& name) {
  return vbv_profile_registry_builtin().find(name);
}

// ============================ M10+ ==========================
// Full-film offset series + peak-preserving downsample.
struct AvOffsetSample {
  double t_s = 0.0;        // vsync-grid time
  double offset_ms = 0.0;  // signed presentation offset
  bool dissolving = false;
};

enum class AvSeriesDownsampleStrategy {
  MinMaxMeanPeak,  // contiguous buckets, peak preserved
};
inline const char* av_series_downsample_strategy_name(
    AvSeriesDownsampleStrategy s) {
  switch (s) {
    case AvSeriesDownsampleStrategy::MinMaxMeanPeak:
      return "MIN_MAX_MEAN_PEAK_PRESERVING";
  }
  return "?";
}

struct AvOffsetBucket {
  double t_start_s = 0.0;
  double t_end_s = 0.0;
  std::int64_t count = 0;
  double min_ms = 0.0;
  double max_ms = 0.0;
  double mean_ms = 0.0;  // signed
  // Signed offset of largest |offset| in the bucket
  // (first on ties): the peak a plot must not lose.
  double peak_ms = 0.0;
  std::int64_t dissolving_count = 0;
};

struct AvOffsetSeriesViz {
  std::string error;
  AvSeriesDownsampleStrategy strategy =
      AvSeriesDownsampleStrategy::MinMaxMeanPeak;
  std::int64_t source_samples = 0;
  std::int64_t target_points = 0;
  bool downsampled = false;  // false when target >= source
  std::vector<AvOffsetBucket> points;
  double source_min_ms = 0.0;
  double source_max_ms = 0.0;
  double source_mean_ms = 0.0;
  double source_peak_ms = 0.0;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline AvOffsetSeriesViz downsample_av_offset_series(
    const std::vector<AvOffsetSample>& samples,
    std::int64_t target_points,
    AvSeriesDownsampleStrategy strategy =
        AvSeriesDownsampleStrategy::MinMaxMeanPeak) {
  AvOffsetSeriesViz out;
  out.strategy = strategy;
  out.source_samples =
      static_cast<std::int64_t>(samples.size());
  out.target_points = target_points;
  if (samples.empty()) {
    out.error = "AV_SERIES_EMPTY";
    return out;
  }
  if (target_points <= 0) {
    out.error = "AV_SERIES_TARGET_POINTS_INVALID:" +
                std::to_string(target_points);
    return out;
  }
  for (std::size_t i = 0; i < samples.size(); ++i) {
    const AvOffsetSample& s = samples[i];
    if (!std::isfinite(s.t_s) ||
        !std::isfinite(s.offset_ms)) {
      out.error = "AV_SERIES_SAMPLE_NONFINITE:" +
                  std::to_string(i);
      return out;
    }
    if (i > 0 && s.t_s < samples[i - 1].t_s) {
      out.error = "AV_SERIES_TIME_NOT_MONOTONIC:" +
                  std::to_string(i);
      return out;
    }
  }
  const std::int64_t n = out.source_samples;
  const std::int64_t buckets = std::min(target_points, n);
  out.downsampled = buckets < n;
  double total = 0.0;
  out.source_min_ms = samples[0].offset_ms;
  out.source_max_ms = samples[0].offset_ms;
  out.source_peak_ms = samples[0].offset_ms;
  for (const AvOffsetSample& s : samples) {
    total += s.offset_ms;
    out.source_min_ms =
        std::min(out.source_min_ms, s.offset_ms);
    out.source_max_ms =
        std::max(out.source_max_ms, s.offset_ms);
    if (std::abs(s.offset_ms) >
        std::abs(out.source_peak_ms))
      out.source_peak_ms = s.offset_ms;
  }
  out.source_mean_ms = total / static_cast<double>(n);
  for (std::int64_t b = 0; b < buckets; ++b) {
    const std::int64_t begin = b * n / buckets;
    const std::int64_t end = (b + 1) * n / buckets;
    AvOffsetBucket bucket;
    bucket.t_start_s =
        samples[static_cast<std::size_t>(begin)].t_s;
    bucket.t_end_s =
        samples[static_cast<std::size_t>(end - 1)].t_s;
    bucket.count = end - begin;
    bucket.min_ms =
        samples[static_cast<std::size_t>(begin)].offset_ms;
    bucket.max_ms = bucket.min_ms;
    bucket.peak_ms = bucket.min_ms;
    double sum = 0.0;
    for (std::int64_t i = begin; i < end; ++i) {
      const AvOffsetSample& s =
          samples[static_cast<std::size_t>(i)];
      sum += s.offset_ms;
      bucket.min_ms = std::min(bucket.min_ms, s.offset_ms);
      bucket.max_ms = std::max(bucket.max_ms, s.offset_ms);
      if (std::abs(s.offset_ms) > std::abs(bucket.peak_ms))
        bucket.peak_ms = s.offset_ms;
      if (s.dissolving) ++bucket.dissolving_count;
    }
    bucket.mean_ms = sum / static_cast<double>(bucket.count);
    out.points.push_back(bucket);
  }
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(static_cast<std::uint64_t>(strategy) + 1);
  mix(static_cast<std::uint64_t>(n));
  mix(static_cast<std::uint64_t>(target_points));
  for (const AvOffsetBucket& p : out.points) {
    mix(static_cast<std::uint64_t>(
        std::llround(p.t_start_s * 1000000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(p.t_end_s * 1000000.0)));
    mix(static_cast<std::uint64_t>(p.count));
    mix(static_cast<std::uint64_t>(
        std::llround(p.min_ms * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(p.max_ms * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(p.mean_ms * 1000.0)));
    mix(static_cast<std::uint64_t>(
        std::llround(p.peak_ms * 1000.0)));
    mix(static_cast<std::uint64_t>(p.dissolving_count));
  }
  out.hash = h;
  return out;
}

namespace advance15_detail {
inline std::string hash_hex(std::uint64_t h) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(h));
  return buf;
}
inline std::string viz_points_json(
    const AvOffsetSeriesViz& v) {
  using advance13_detail::json_num;
  std::string s = "\"strategy\":\"";
  s += av_series_downsample_strategy_name(v.strategy);
  s += "\",\"source_samples\":" +
       std::to_string(v.source_samples) +
       ",\"target_points\":" +
       std::to_string(v.target_points) +
       ",\"downsampled\":" +
       std::string(v.downsampled ? "true" : "false") +
       ",\"source_min_ms\":" + json_num(v.source_min_ms) +
       ",\"source_max_ms\":" + json_num(v.source_max_ms) +
       ",\"source_mean_ms\":" + json_num(v.source_mean_ms) +
       ",\"source_peak_ms\":" + json_num(v.source_peak_ms) +
       ",\"points\":[";
  for (std::size_t i = 0; i < v.points.size(); ++i) {
    const AvOffsetBucket& p = v.points[i];
    if (i) s += ",";
    s += "{\"t_start_s\":" + json_num(p.t_start_s) +
         ",\"t_end_s\":" + json_num(p.t_end_s) +
         ",\"count\":" + std::to_string(p.count) +
         ",\"min_ms\":" + json_num(p.min_ms) +
         ",\"max_ms\":" + json_num(p.max_ms) +
         ",\"mean_ms\":" + json_num(p.mean_ms) +
         ",\"peak_ms\":" + json_num(p.peak_ms) +
         ",\"dissolving\":" +
         std::to_string(p.dissolving_count) + "}";
  }
  s += "],\"hash\":\"" + hash_hex(v.hash) + "\"";
  return s;
}
}  // namespace advance15_detail

// Stable JSON (fixed key order). A failed viz exports
// its named error only, never partial points.
inline std::string av_offset_series_viz_json(
    const AvOffsetSeriesViz& v,
    const std::string& label = "") {
  using advance13_detail::json_escape;
  if (!v.ok())
    return "{\"format\":\"wf-av-offset-series\","
           "\"version\":1,\"error\":\"" +
           json_escape(v.error) + "\"}";
  std::string s =
      "{\"format\":\"wf-av-offset-series\",\"version\":1";
  if (!label.empty())
    s += ",\"label\":\"" + json_escape(label) + "\"";
  s += "," + advance15_detail::viz_points_json(v) + "}";
  return s;
}

// Advance14 full-film report + its per-tick offset
// series, proven to be the same simulation.
struct FullFilmOffsetSeries {
  std::string error;
  FullFilmAlignReport report;
  std::vector<AvOffsetSample> samples;
  std::uint64_t hash = 0;  // report hash + sample count
  bool ok() const { return error.empty(); }
};

inline FullFilmOffsetSeries build_full_film_offset_series(
    const DissolveDocument& doc,
    const FullFilmAlignConfig& cfg) {
  FullFilmOffsetSeries out;
  out.report = simulate_full_film_align(doc, cfg);
  if (!out.report.ok()) {
    out.error = out.report.error;  // named, propagated
    return out;
  }
  const DissolveAlignResult sim =
      simulate_dissolve_align(doc, cfg.dissolve);
  if (!sim.ok()) {
    out.error = sim.error;
    return out;
  }
  if (sim.hash != out.report.presentation.source_hash) {
    out.error = "FULL_FILM_SERIES_SOURCE_MISMATCH";
    return out;
  }
  const double refresh = cfg.dissolve.align.refresh_hz;
  out.samples.reserve(sim.ticks.size());
  for (const DissolveAlignTick& t : sim.ticks) {
    AvOffsetSample s;
    s.t_s = static_cast<double>(t.vsync_index) / refresh;
    s.offset_ms = t.offset_ms;
    s.dissolving = t.dissolving;
    out.samples.push_back(s);
  }
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  mix(out.report.hash);
  mix(sim.hash);
  mix(static_cast<std::uint64_t>(out.samples.size()));
  out.hash = h;
  return out;
}

// Full-film viz JSON: report summary beside the
// downsampled points, one stable document for a plot.
inline std::string full_film_offset_series_viz_json(
    const FullFilmOffsetSeries& series,
    const AvOffsetSeriesViz& viz,
    const std::string& label = "") {
  using advance13_detail::json_escape;
  using advance13_detail::json_num;
  const std::string error =
      !series.ok() ? series.error : viz.error;
  if (!error.empty())
    return "{\"format\":\"wf-av-offset-series\","
           "\"version\":1,\"error\":\"" +
           json_escape(error) + "\"}";
  const FullFilmAlignReport& r = series.report;
  std::string s =
      "{\"format\":\"wf-av-offset-series\",\"version\":1";
  if (!label.empty())
    s += ",\"label\":\"" + json_escape(label) + "\"";
  s += ",\"full_film\":{\"duration_s\":" +
       json_num(r.duration_s) +
       ",\"drift_ppm\":" + json_num(r.drift_ppm) +
       ",\"hard_cuts\":" + std::to_string(r.hard_cuts) +
       ",\"dissolve_transitions\":" +
       std::to_string(r.dissolve_transitions) +
       ",\"overall_p95_abs_ms\":" +
       json_num(r.presentation.overall.p95_abs_ms) +
       ",\"dissolve_p95_abs_ms\":" +
       json_num(r.presentation.dissolve.p95_abs_ms) +
       ",\"cut_p95_abs_ms\":" + json_num(r.cut.p95_abs_ms) +
       ",\"frames_skipped\":" +
       std::to_string(r.frames_skipped) +
       ",\"frames_repeated\":" +
       std::to_string(r.frames_repeated) +
       ",\"report_hash\":\"" +
       advance15_detail::hash_hex(r.hash) +
       "\",\"series_hash\":\"" +
       advance15_detail::hash_hex(series.hash) + "\"}," +
       advance15_detail::viz_points_json(viz) + "}";
  return s;
}

// ============================ M11+ ==========================
// Batch import queue over advance14 single-asset import.
inline constexpr const char* kImportBatchScheduleModel =
    "SIMULATED_WAVES_NO_THREADS";

struct ImportBatchItem {
  std::string item_id;  // must equal input.task.task_id
  WmfprojImportInput input;
};

struct ImportBatchConfig {
  // Max in-flight slots per simulated wave. Execution
  // is sequential in schedule order (see header note);
  // the limit shapes the schedule/report, not threads.
  int concurrency_limit = 1;
};

struct ImportBatchItemResult {
  std::string item_id;
  int schedule_index = 0;  // position in schedule order
  int wave = 0;            // schedule_index / concurrency
  int slot = 0;            // schedule_index % concurrency
  WmfprojImportResult result;
};

struct ImportBatchReport {
  std::string error;  // batch-level refusal only
  std::string schedule_model = kImportBatchScheduleModel;
  int concurrency_limit = 0;
  int effective_concurrency = 0;  // min(limit, total)
  int waves = 0;
  int max_in_flight_simulated = 0;
  std::vector<std::string> schedule_order;  // item ids
  // Per-item results sorted by item_id (deterministic
  // report order, independent of schedule/submission).
  std::vector<ImportBatchItemResult> items;
  std::int64_t total = 0;
  std::int64_t succeeded = 0;
  std::int64_t failed = 0;
  // Named failure reason -> count, and stage name ->
  // count; std::map order is the deterministic order.
  std::map<std::string, std::int64_t> failure_reason_counts;
  std::map<std::string, std::int64_t> stage_counts;
  bool toy_fixture_not_formal = false;
  // Pipeline present count after the batch (toy passes
  // count here on a toy-requirement pipeline).
  int pipeline_present_count = 0;
  // Formal assets present after the batch. Toy batches
  // always report 0: a toy pass is never formal.
  int formal_assets_present = 0;
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
  bool all_succeeded() const {
    return ok() && failed == 0 && total > 0;
  }
};

// Run a batch. Shape errors refuse the whole batch by
// name before anything runs; per-asset failures are
// isolated into their item result and never stop the
// remaining items.
inline ImportBatchReport run_import_batch(
    AssetImportPipeline& pipe,
    const std::vector<ImportBatchItem>& items,
    const ImportBatchConfig& cfg = {}) {
  ImportBatchReport out;
  out.concurrency_limit = cfg.concurrency_limit;
  out.total = static_cast<std::int64_t>(items.size());
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    return out;
  };
  if (items.empty()) return refuse("IMPORT_BATCH_EMPTY");
  if (cfg.concurrency_limit <= 0)
    return refuse("IMPORT_BATCH_CONCURRENCY_INVALID:" +
                  std::to_string(cfg.concurrency_limit));
  std::set<std::string> item_ids;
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
    if (item.input.toy_fixture_not_formal)
      any_toy = true;
    else
      any_non_toy = true;
  }
  if (any_toy && any_non_toy)
    return refuse("IMPORT_BATCH_MIXED_TOY_AND_FORMAL");
  out.toy_fixture_not_formal = any_toy;
  if (!pipe.queued_import_order().empty() ||
      !pipe.queued_lod_order().empty())
    return refuse("IMPORT_BATCH_PIPELINE_NOT_IDLE");

  // Deterministic schedule: priority desc, item_id asc.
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
  const int eff = std::min(
      cfg.concurrency_limit, static_cast<int>(items.size()));
  out.effective_concurrency = eff;
  out.waves =
      (static_cast<int>(items.size()) + eff - 1) / eff;
  out.max_in_flight_simulated =
      std::min(eff, static_cast<int>(items.size()));
  for (const ImportBatchItem* item : order)
    out.schedule_order.push_back(item->item_id);

  // Sequential execution in schedule order; each item's
  // failure is recorded and the batch continues.
  for (std::size_t i = 0; i < order.size(); ++i) {
    ImportBatchItemResult r;
    r.item_id = order[i]->item_id;
    r.schedule_index = static_cast<int>(i);
    r.wave = static_cast<int>(i) / eff;
    r.slot = static_cast<int>(i) % eff;
    r.result =
        import_wmfproj_to_pipeline(pipe, order[i]->input);
    if (r.result.ok()) {
      ++out.succeeded;
    } else {
      ++out.failed;
      ++out.failure_reason_counts[r.result.error];
    }
    ++out.stage_counts[wmfproj_import_stage_name(
        r.result.stage)];
    out.items.push_back(std::move(r));
  }
  std::sort(out.items.begin(), out.items.end(),
            [](const ImportBatchItemResult& a,
               const ImportBatchItemResult& b) {
              return a.item_id < b.item_id;
            });
  out.pipeline_present_count = pipe.formal_assets_present();
  out.formal_assets_present =
      out.toy_fixture_not_formal
          ? 0
          : pipe.formal_assets_present();

  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    h ^= v + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
  };
  auto mix_str = [&mix](const std::string& s) {
    for (unsigned char c : s) mix(c);
    mix(0xffu);
  };
  mix(static_cast<std::uint64_t>(cfg.concurrency_limit));
  for (const std::string& id : out.schedule_order)
    mix_str(id);
  for (const ImportBatchItemResult& r : out.items) {
    mix_str(r.item_id);
    mix(static_cast<std::uint64_t>(r.wave));
    mix(static_cast<std::uint64_t>(r.slot));
    mix(r.result.hash);
    mix_str(r.result.error);
  }
  mix(static_cast<std::uint64_t>(out.succeeded));
  mix(static_cast<std::uint64_t>(out.failed));
  for (const auto& [reason, count] :
       out.failure_reason_counts) {
    mix_str(reason);
    mix(static_cast<std::uint64_t>(count));
  }
  mix(static_cast<std::uint64_t>(out.formal_assets_present));
  mix(static_cast<std::uint64_t>(out.pipeline_present_count));
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
