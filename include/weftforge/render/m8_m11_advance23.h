// Shuttleforge M8-M11 advance, twenty-third cut
// (2026-12-26, based on advance22). Data-layer pieces
// only:
//
//  M9+: regression-set capture-chain DRY run --
//      run_vbv_regression_capture_chain_dry() takes the
//      advance22 three-category regression table
//      (synthetic_static / camera_motion / beach_v17),
//      builds a deterministic CONSTRUCTED per-frame
//      complexity series per category (range categories:
//      LCG samples inside the measured range with both
//      endpoints pinned; beach: min/peak pinned and the
//      remaining frames set so the series mean equals
//      the reported 6.167257 -- constructed series,
//      never measured frames, labelled series_kind),
//      feeds the computed series mean/peak to the
//      peak-anchored recommender, then runs the capture
//      chain dry: plan_encode at the recommended
//      profile bitrate + strict-VBV GOP reallocation +
//      apply-back, checking plan/applied totals, GOP
//      caps and budget conservation. No encode runs
//      (real_encode=false on every line); measured held
//      is NOT evaluated here. An expectation mismatch
//      (profile / band / high-peak / fallback /
//      guarantees vs the regression table) is a named
//      refusal naming case+field+expected+actual, with
//      no log lines. The legacy red 3031632bps stays
//      legacy_retained=true / legacy_held=false, and
//      tight_2p5m guarantees_window_cap=false is
//      written out (its VBV bound 3.36Mbps > 3.0Mbps
//      cap validation error is recorded, not repaired).
//      tools/m9_regression_dry_demo.cpp runs all three
//      categories end to end. Hardware encode / real
//      GPU NOT_VERIFIED.
//
//  M10+: SVG batch index verification --
//      verify_av_offset_svg_batch() re-reads an
//      advance22 batch directory: strict JSON parse of
//      the index (duplicate keys / trailing garbage /
//      wrong types refuse by name), exact schema key
//      sets, document_count / total_bytes cross-checks,
//      then per document: file presence, byte count,
//      FNV-1a hash of the on-disk SVG bytes, SVG shape
//      (same gate as export), and peak re-check -- the
//      index label's "<peak>ms @ <t>s" numbers must
//      agree with index peak_ms / peak_t_s within
//      label rounding and the escaped label must be
//      present in the SVG. peak_bucket_index is
//      carried and range-checked but NOT re-derived
//      (the SVG alone does not carry the bucket grid;
//      peak_bucket_index_rederived=false on the
//      summary line). Tampered / missing / extra files
//      are named refusals; nothing is written.
//      tools/m10_svg_batch_verify_demo.cpp produces a
//      temp batch, verifies it, tampers one document
//      (hash refusal) and adds an extra file (extra
//      refusal). Pure file input, not a web runtime;
//      real vsync / GPU / audio device NOT_VERIFIED.
//
//  AICL+: panel batch cursor sequence --
//      build_aicl_panel_batch_cursor_sequence() binds
//      advance22 cursor snapshots to the multi-package
//      batch state at each poll / key step (per-package
//      ALL_LOADED / PARTIAL / ... statuses plus batch
//      loaded/failed/skipped counts): unknown status,
//      duplicate package, snapshot row count != package
//      count, or counts inconsistent with the statuses
//      (all ALL_LOADED with failed>0, BATCH_REFUSED
//      with loaded>0) refuse the whole sequence by
//      name, on top of every advance22 sequence gate.
//      tools/aicl_panel_batch_cursor_demo.cpp wires it
//      to real .aicl packages (advance10 batch load,
//      real AiclHotReloader per script, AiPolicy
//      default offline): all good -> one package's
//      script breaks (PARTIAL isolated, focus survives)
//      -> keyboard cursor + NextError -> fixed (all
//      ALL_LOADED) -> NextError named refusal. Pure
//      data, no GUI window; the A3 online channel still
//      needs owner authorization, not done;
//      ai_policy_widened=false on every result.
//
//  M11+: determinism verdict verify+render --
//      verify_and_render_import_batch_determinism()
//      runs the advance21 worker-determinism verifier
//      and the advance22 verdict console renderer as
//      one gated step: a refused verdict, a refused
//      rendering (incl. nonzero formal_assets_present)
//      or a deterministic-flag disagreement between
//      verdict and rendering is a named refusal with
//      no lines and no console text.
//      tools/m11_verdict_thread_batch_demo.cpp feeds it
//      real std::thread-pool toy-fixture batches at
//      workers=1/4 (formal_assets_present=0 asserted
//      per run) and prints the rendered verdict.
//
// Calibers unchanged: carrier 0/4, template 0/7,
// READY NONE, real GPU NOT_VERIFIED, formal_assets=0.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance22.h"

namespace wf::milestone {

// ============================ M9+ ===========================
// Regression-set capture-chain dry run (no encode).
struct VbvRegressionDryConfig {
  double fps = 24.0;
  int gop_frames = 48;
  bool require_three_categories = true;
};

struct VbvRegressionDryCaseResult {
  std::string id;
  std::string category;
  // How the dry series was constructed (never measured
  // frames; see header comment).
  std::string series_kind;
  std::int64_t frames = 0;
  double series_mean = 0.0;
  double series_peak = 0.0;
  VbvPeakAnchoredRecommendation recommendation;
  std::string profile_name;
  bool guarantees_window_cap = false;
  // validate_vbv_profile() outcome for the recommended
  // profile: "" when the bound fits the cap, otherwise
  // the named bound error (tight_2p5m), recorded as-is.
  std::string vbv_validation_error;
  std::int64_t bitrate_bps = 0;
  std::int64_t plan_total_bits = 0;
  std::int64_t applied_total_bits = 0;
  std::int64_t gop_count = 0;
  std::int64_t moved_bits = 0;
  // Largest planned 1s sliding-window frame-budget sum.
  // Planned allocation only, NOT a measured encode
  // window; the guarantee claim rides on
  // guarantees_window_cap, never on this number.
  std::int64_t planned_worst_window_bps = 0;
  std::int64_t window_cap_bps = 0;
  std::vector<std::string> mismatches;  // named, per field
  bool passed() const { return mismatches.empty(); }
};

struct VbvRegressionDryRun {
  std::string error;  // "" when every case passed dry
  // Cases processed up to and including a mismatching
  // case (diagnostic); lines stay empty on refusal.
  std::vector<VbvRegressionDryCaseResult> cases;
  bool passed = false;
  std::int64_t legacy_failure_window_bps =
      kVbvPeakAnchorLegacyFailureWindowBps;
  bool legacy_held = false;  // 3031632 > 3000000 cap
  bool legacy_retained = true;
  // Registry truth for tight_2p5m, written out on the
  // summary line (false: bound 3.36M > cap 3.0M).
  bool tight_guarantees_window_cap = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

namespace advance23_detail {
// Deterministic constructed dry series for one
// regression case. Returns "" or a named refusal.
inline std::string dry_complexity_series(
    const VbvMultiContentRegressionCase& c,
    std::vector<float>& series, std::string& series_kind) {
  const std::int64_t frames = c.frame_pairs + 1;
  if (frames < 24)
    return "M9_REGRESSION_DRY_SERIES_TOO_SHORT:" + c.id +
           ":frames=" + std::to_string(frames);
  if (!std::isfinite(c.measured_complexity_min) ||
      !std::isfinite(c.measured_complexity_max) ||
      !std::isfinite(c.probe_mean) ||
      !std::isfinite(c.probe_peak) ||
      c.measured_complexity_min < 0.0 ||
      c.measured_complexity_max <
          c.measured_complexity_min ||
      c.probe_mean <= 0.0 || c.probe_peak < c.probe_mean ||
      c.window_cap_bps <= 0)
    return "M9_REGRESSION_DRY_CASE_STATS_INVALID:" + c.id;
  series.assign(static_cast<std::size_t>(frames), 0.0f);
  if (c.probe_kind == "reported_mean_peak_exact") {
    // Pin min + peak, solve the flat remainder so the
    // series mean equals the reported mean.
    const double base =
        (static_cast<double>(frames) * c.probe_mean -
         c.probe_peak - c.measured_complexity_min) /
        static_cast<double>(frames - 2);
    if (!(base > 0.0) || base > c.probe_peak)
      return "M9_REGRESSION_DRY_SERIES_CONSTRUCTION_"
             "INVALID:" +
             c.id;
    for (float& v : series) v = static_cast<float>(base);
    series.front() =
        static_cast<float>(c.measured_complexity_min);
    series[static_cast<std::size_t>(frames / 2)] =
        static_cast<float>(c.probe_peak);
    series_kind =
        "constructed_dry_series_reported_mean_peak_min_"
        "pinned_not_measured_frames";
    return "";
  }
  if (c.probe_kind.rfind("measured_range_endpoints", 0) != 0)
    return "M9_REGRESSION_DRY_PROBE_KIND_UNKNOWN:" + c.id +
           ":" + c.probe_kind;
  // LCG samples inside the measured range, both
  // endpoints pinned (frame 0 = min, middle = max).
  std::uint64_t state = advance20_detail::fnv1a(c.id);
  const double lo = c.measured_complexity_min;
  const double span = c.measured_complexity_max - lo;
  for (std::int64_t i = 0; i < frames; ++i) {
    state = state * 6364136223846793005ull +
            1442695040888963407ull;
    const double u =
        static_cast<double>(state >> 11) /
        static_cast<double>(1ull << 53);
    series[static_cast<std::size_t>(i)] =
        static_cast<float>(lo + u * span);
  }
  series.front() = static_cast<float>(lo);
  series[static_cast<std::size_t>(frames / 2)] =
      static_cast<float>(c.measured_complexity_max);
  series_kind =
      "constructed_dry_series_lcg_within_measured_range_"
      "endpoints_pinned_not_measured_frames";
  return "";
}
}  // namespace advance23_detail

inline VbvRegressionDryRun
run_vbv_regression_capture_chain_dry(
    const std::vector<VbvMultiContentRegressionCase>& cases =
        vbv_multi_content_regression_cases(),
    const VbvRegressionDryConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  using advance20_detail::fmt_fixed;
  VbvRegressionDryRun out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.passed = false;
    return out;
  };
  if (!std::isfinite(cfg.fps) || cfg.fps <= 0.0 ||
      cfg.gop_frames <= 0)
    return refuse("M9_REGRESSION_DRY_CONFIG_INVALID:fps=" +
                  fmt_fixed(cfg.fps, 3) + ":gop_frames=" +
                  std::to_string(cfg.gop_frames));
  if (cases.empty())
    return refuse("M9_REGRESSION_DRY_NO_CASES");
  const VbvProfileLookup tight =
      vbv_profile_lookup(kVbvProfileTightName);
  if (!tight.ok())
    return refuse("M9_REGRESSION_DRY_TIGHT_LOOKUP_REFUSED:" +
                  tight.error);
  out.tight_guarantees_window_cap =
      tight.entry.guarantees_window_cap;

  std::set<std::string> ids;
  std::set<std::string> categories;
  for (const VbvMultiContentRegressionCase& c : cases) {
    if (c.id.empty())
      return refuse("M9_REGRESSION_DRY_CASE_ID_EMPTY");
    if (!ids.insert(c.id).second)
      return refuse("M9_REGRESSION_DRY_DUPLICATE_CASE:" +
                    c.id);
    if (c.category.empty() || c.source.empty() ||
        c.probe_kind.empty())
      return refuse(
          "M9_REGRESSION_DRY_CASE_PROVENANCE_MISSING:" +
          c.id);
    if (c.expected_profile != kVbvProfileDefaultName &&
        c.expected_profile != kVbvProfileTightName)
      return refuse(
          "M9_REGRESSION_DRY_EXPECTED_PROFILE_UNKNOWN:" +
          c.id + ":" + c.expected_profile);
    categories.insert(c.category);
  }
  if (cfg.require_three_categories) {
    for (const char* required :
         {"synthetic_static", "camera_motion", "beach_v17"})
      if (categories.count(required) == 0)
        return refuse(
            std::string("M9_REGRESSION_DRY_CATEGORY_"
                        "MISSING:") +
            required);
  }

  std::uint64_t h = kHashSeed;
  for (const VbvMultiContentRegressionCase& c : cases) {
    VbvRegressionDryCaseResult result;
    result.id = c.id;
    result.category = c.category;
    result.window_cap_bps = c.window_cap_bps;
    std::vector<float> series;
    const std::string series_error =
        advance23_detail::dry_complexity_series(
            c, series, result.series_kind);
    if (!series_error.empty()) {
      out.cases.push_back(std::move(result));
      return refuse(series_error);
    }
    result.frames = static_cast<std::int64_t>(series.size());
    double sum = 0.0;
    double peak = 0.0;
    for (const float v : series) {
      sum += v;
      peak = std::max(peak, static_cast<double>(v));
    }
    result.series_mean =
        sum / static_cast<double>(series.size());
    result.series_peak = peak;

    VbvProfileRecommendInput in;
    in.complexity.mean = result.series_mean;
    in.complexity.peak = result.series_peak;
    in.complexity.frame_pairs = c.frame_pairs;
    in.window_cap_bps = c.window_cap_bps;
    in.require_window_guarantee = c.require_window_guarantee;
    result.recommendation =
        recommend_vbv_profile_peak_anchored(in);
    if (!result.recommendation.ok()) {
      out.cases.push_back(std::move(result));
      return refuse("M9_REGRESSION_DRY_CASE_REFUSED:" +
                    c.id + ":" +
                    result.recommendation.error);
    }
    const VbvPeakAnchoredRecommendation& rec =
        result.recommendation;
    const VbvProfileEntry& entry = rec.recommendation.entry;
    result.profile_name = rec.recommendation.profile_name;
    result.guarantees_window_cap =
        rec.recommendation.guarantees_window_cap;
    result.bitrate_bps = entry.profile.bitrate_bps;
    if (cfg.fps != entry.profile.fps) {
      out.cases.push_back(std::move(result));
      return refuse("M9_REGRESSION_DRY_FPS_MISMATCH:" +
                    c.id + ":cfg_fps=" +
                    fmt_fixed(cfg.fps, 3) + ":profile_fps=" +
                    fmt_fixed(entry.profile.fps, 3));
    }
    const VbvValidation validation =
        validate_vbv_profile(entry.profile);
    result.vbv_validation_error = validation.error;
    if (!validation.ok() &&
        validation.error.rfind(
            "VBV_WINDOW_BOUND_EXCEEDS_CAP", 0) != 0) {
      out.cases.push_back(std::move(result));
      return refuse("M9_REGRESSION_DRY_PROFILE_INVALID:" +
                    c.id + ":" + validation.error);
    }
    // Guarantee flag and bucket validation must agree:
    // guaranteed <=> bound fits the cap.
    if (result.guarantees_window_cap != validation.ok()) {
      out.cases.push_back(std::move(result));
      return refuse(
          "M9_REGRESSION_DRY_GUARANTEE_INCONSISTENT:" + c.id +
          ":guarantees_window_cap=" +
          bool_name(result.guarantees_window_cap) +
          ":vbv_validation=" +
          (validation.ok() ? "ok" : validation.error));
    }

    // Capture chain dry: plan + strict-VBV realloc +
    // apply-back at the recommended profile. No encode.
    EncodeRequest req;
    req.frame_count = static_cast<int>(result.frames);
    req.fps = cfg.fps;
    req.gop_frames = cfg.gop_frames;
    req.target_video_bitrate_bps =
        static_cast<double>(entry.profile.bitrate_bps);
    req.complexity = series;
    req.audio_sample_rate = 0;
    const EncodePlan plan = plan_encode(req);
    if (!plan.ok()) {
      out.cases.push_back(std::move(result));
      return refuse("M9_REGRESSION_DRY_PLAN_REFUSED:" + c.id +
                    ":m9_error=" +
                    std::to_string(
                        static_cast<int>(plan.error)));
    }
    result.plan_total_bits = plan.total_video_bits;
    FfmpegVbvProfile ffmpeg_profile;
    ffmpeg_profile.maxrate_factor =
        static_cast<double>(entry.profile.maxrate_bps) /
        static_cast<double>(entry.profile.bitrate_bps);
    ffmpeg_profile.bufsize_bitrate_factor =
        static_cast<double>(entry.profile.bufsize_bits) /
        static_cast<double>(entry.profile.bitrate_bps);
    const GopReallocResult realloc =
        vbv_reallocate_plan(req, plan, ffmpeg_profile);
    if (!realloc.ok() || !realloc.all_within_cap()) {
      out.cases.push_back(std::move(result));
      return refuse("M9_REGRESSION_DRY_REALLOC_REFUSED:" +
                    c.id + ":" +
                    (realloc.ok()
                         ? "VBV_REALLOC_GOP_OVER_CAP"
                         : realloc.error));
    }
    result.gop_count =
        static_cast<std::int64_t>(realloc.rows.size());
    result.moved_bits = realloc.moved_bits;
    EncodePlan applied;
    const std::string apply_error =
        vbv_apply_realloc_to_plan(plan, realloc, applied);
    if (!apply_error.empty()) {
      out.cases.push_back(std::move(result));
      return refuse("M9_REGRESSION_DRY_APPLY_REFUSED:" +
                    c.id + ":" + apply_error);
    }
    result.applied_total_bits = applied.total_video_bits;
    std::int64_t budget_sum = 0;
    for (const PlannedFrame& f : applied.frames)
      budget_sum += f.bits_budget;
    const std::int64_t expect_total = static_cast<std::int64_t>(
        std::llround(req.target_video_bitrate_bps *
                     static_cast<double>(result.frames) /
                     cfg.fps));
    if (result.plan_total_bits != expect_total ||
        result.applied_total_bits != result.plan_total_bits ||
        budget_sum != result.applied_total_bits ||
        realloc.total_after_bits != result.plan_total_bits) {
      out.cases.push_back(std::move(result));
      return refuse(
          "M9_REGRESSION_DRY_TOTAL_NOT_CONSERVED:" + c.id +
          ":plan=" + std::to_string(result.plan_total_bits) +
          ":applied=" +
          std::to_string(result.applied_total_bits) +
          ":budget_sum=" + std::to_string(budget_sum) +
          ":expected=" + std::to_string(expect_total));
    }
    // Planned worst 1s sliding window (allocation only).
    const std::int64_t window_frames = std::clamp(
        static_cast<std::int64_t>(std::llround(cfg.fps)),
        std::int64_t{1}, result.frames);
    std::int64_t window_sum = 0;
    for (std::int64_t i = 0; i < window_frames; ++i)
      window_sum += applied
                        .frames[static_cast<std::size_t>(i)]
                        .bits_budget;
    result.planned_worst_window_bps = window_sum;
    for (std::int64_t i = window_frames; i < result.frames;
         ++i) {
      window_sum +=
          applied.frames[static_cast<std::size_t>(i)]
              .bits_budget -
          applied
              .frames[static_cast<std::size_t>(
                  i - window_frames)]
              .bits_budget;
      result.planned_worst_window_bps =
          std::max(result.planned_worst_window_bps,
                   window_sum);
    }

    auto expect = [&result, &c](const char* field,
                                const std::string& expected,
                                const std::string& actual) {
      if (expected != actual)
        result.mismatches.push_back(
            "M9_REGRESSION_DRY_MISMATCH case=" + c.id +
            " field=" + field + " expected=" + expected +
            " actual=" + actual);
    };
    expect("base_profile", c.expected_base_profile,
           rec.base_profile_name);
    expect("profile", c.expected_profile,
           rec.recommendation.profile_name);
    expect("band", c.expected_band,
           rec.recommendation.complexity_band);
    expect("high_peak", bool_name(c.expected_high_peak),
           bool_name(rec.high_peak));
    expect("peak_fallback",
           bool_name(c.expected_peak_fallback),
           bool_name(rec.peak_fallback_applied));
    expect("guarantees_window_cap",
           bool_name(c.expected_guarantees_window_cap),
           bool_name(result.guarantees_window_cap));

    out.lines.push_back(
        "M9_REGRESSION_DRY_CASE id=" + c.id +
        " category=" + c.category +
        " series_kind=" + result.series_kind +
        " frames=" + std::to_string(result.frames) +
        " series_mean=" + fmt_fixed(result.series_mean, 4) +
        " series_peak=" + fmt_fixed(result.series_peak, 4) +
        " base_profile=" + rec.base_profile_name +
        " profile=" + result.profile_name +
        " band=" + rec.recommendation.complexity_band +
        " high_peak=" + bool_name(rec.high_peak) +
        " peak_fallback=" +
        bool_name(rec.peak_fallback_applied) +
        " guarantees_window_cap=" +
        bool_name(result.guarantees_window_cap) +
        " vbv_validation=" +
        (result.vbv_validation_error.empty()
             ? "ok"
             : result.vbv_validation_error) +
        " bitrate_bps=" + std::to_string(result.bitrate_bps) +
        " maxrate_bps=" +
        std::to_string(entry.profile.maxrate_bps) +
        " bufsize_bits=" +
        std::to_string(entry.profile.bufsize_bits) +
        " plan_total_bits=" +
        std::to_string(result.plan_total_bits) +
        " applied_total_bits=" +
        std::to_string(result.applied_total_bits) +
        " gops=" + std::to_string(result.gop_count) +
        " moved_bits=" + std::to_string(result.moved_bits) +
        " planned_worst_window_bps=" +
        std::to_string(result.planned_worst_window_bps) +
        " window_cap_bps=" +
        std::to_string(result.window_cap_bps) +
        " real_encode=false dry=true");
    h = hash_mix(h, rec.hash);
    h = hash_str(h, c.id);
    h = hash_mix(h, static_cast<std::uint64_t>(
                        result.plan_total_bits));
    h = hash_mix(h, static_cast<std::uint64_t>(
                        result.planned_worst_window_bps));
    const bool case_passed = result.passed();
    const std::string first_mismatch =
        case_passed ? "" : result.mismatches.front();
    out.cases.push_back(std::move(result));
    if (!case_passed) return refuse(first_mismatch);
  }

  out.passed = true;
  out.lines.push_back(
      "M9_REGRESSION_DRY_LEGACY "
      "legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_held=false legacy_retained=true note=\"" +
      std::string(kVbvPeakAnchorLegacyNote) + "\"");
  out.lines.push_back(
      "M9_REGRESSION_DRY cases=" +
      std::to_string(cases.size()) + " categories=" +
      std::to_string(categories.size()) +
      " passed=true legacy_failure_window_bps=" +
      std::to_string(out.legacy_failure_window_bps) +
      " legacy_held=false legacy_retained=true "
      "tight_guarantees_window_cap=" +
      bool_name(out.tight_guarantees_window_cap) +
      " real_encode=false dry=true "
      "measured_held_not_evaluated=true");
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ M10+ ==========================
// SVG batch index verification (read-only).
namespace advance23_detail {
// Minimal strict JSON parser for the batch index:
// objects/arrays/strings/numbers/bool/null, duplicate
// object keys and trailing garbage are named errors,
// depth and input size are capped by the caller.
struct JsonValue {
  enum class Type { Null, Bool, Number, String, Array, Object };
  Type type = Type::Null;
  bool boolean = false;
  double number = 0.0;
  std::string raw_number;
  std::string str;
  std::vector<JsonValue> items;
  std::vector<std::pair<std::string, JsonValue>> members;
  const JsonValue* find(const std::string& key) const {
    if (type != Type::Object) return nullptr;
    for (const auto& [k, v] : members)
      if (k == key) return &v;
    return nullptr;
  }
  bool is_integer(std::int64_t& out) const {
    if (type != Type::Number || raw_number.empty())
      return false;
    std::size_t i = raw_number[0] == '-' ? 1 : 0;
    if (i == raw_number.size()) return false;
    for (; i < raw_number.size(); ++i)
      if (raw_number[i] < '0' || raw_number[i] > '9')
        return false;
    try {
      out = std::stoll(raw_number);
    } catch (...) {
      return false;
    }
    return true;
  }
};

struct JsonParser {
  const std::string& s;
  std::size_t pos = 0;
  std::string error;
  explicit JsonParser(const std::string& text) : s(text) {}
  bool fail(const std::string& why) {
    error = why + ":at=" + std::to_string(pos);
    return false;
  }
  void skip_ws() {
    while (pos < s.size() &&
           (s[pos] == ' ' || s[pos] == '\t' ||
            s[pos] == '\n' || s[pos] == '\r'))
      ++pos;
  }
  bool consume(char c) {
    skip_ws();
    if (pos < s.size() && s[pos] == c) {
      ++pos;
      return true;
    }
    return false;
  }
  bool parse_literal(const char* literal) {
    const std::size_t n = std::string(literal).size();
    if (s.compare(pos, n, literal) != 0)
      return fail(std::string("LITERAL_INVALID:") + literal);
    pos += n;
    return true;
  }
  bool parse_hex4(std::uint32_t& out) {
    if (pos + 4 > s.size()) return fail("UNICODE_ESCAPE_SHORT");
    out = 0;
    for (int i = 0; i < 4; ++i) {
      const char c = s[pos++];
      out <<= 4;
      if (c >= '0' && c <= '9')
        out |= static_cast<std::uint32_t>(c - '0');
      else if (c >= 'a' && c <= 'f')
        out |= static_cast<std::uint32_t>(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F')
        out |= static_cast<std::uint32_t>(c - 'A' + 10);
      else
        return fail("UNICODE_ESCAPE_INVALID");
    }
    return true;
  }
  static void append_utf8(std::string& out,
                          std::uint32_t cp) {
    if (cp < 0x80) {
      out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
      out.push_back(static_cast<char>(0xc0 | (cp >> 6)));
      out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    } else if (cp < 0x10000) {
      out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
      out.push_back(
          static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
      out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    } else {
      out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
      out.push_back(
          static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
      out.push_back(
          static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
      out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    }
  }
  bool parse_string(std::string& out) {
    if (pos >= s.size() || s[pos] != '"')
      return fail("STRING_EXPECTED");
    ++pos;
    out.clear();
    while (pos < s.size()) {
      const unsigned char c =
          static_cast<unsigned char>(s[pos++]);
      if (c == '"') return true;
      if (c < 0x20) return fail("STRING_CONTROL_CHAR");
      if (c != '\\') {
        out.push_back(static_cast<char>(c));
        continue;
      }
      if (pos >= s.size()) return fail("ESCAPE_SHORT");
      const char e = s[pos++];
      switch (e) {
        case '"': out.push_back('"'); break;
        case '\\': out.push_back('\\'); break;
        case '/': out.push_back('/'); break;
        case 'b': out.push_back('\b'); break;
        case 'f': out.push_back('\f'); break;
        case 'n': out.push_back('\n'); break;
        case 'r': out.push_back('\r'); break;
        case 't': out.push_back('\t'); break;
        case 'u': {
          std::uint32_t cp = 0;
          if (!parse_hex4(cp)) return false;
          if (cp >= 0xd800 && cp <= 0xdbff) {
            if (pos + 1 >= s.size() || s[pos] != '\\' ||
                s[pos + 1] != 'u')
              return fail("SURROGATE_PAIR_MISSING");
            pos += 2;
            std::uint32_t lo = 0;
            if (!parse_hex4(lo)) return false;
            if (lo < 0xdc00 || lo > 0xdfff)
              return fail("SURROGATE_PAIR_INVALID");
            cp = 0x10000 + ((cp - 0xd800) << 10) +
                 (lo - 0xdc00);
          } else if (cp >= 0xdc00 && cp <= 0xdfff) {
            return fail("SURROGATE_LONE_LOW");
          }
          append_utf8(out, cp);
          break;
        }
        default: return fail("ESCAPE_INVALID");
      }
    }
    return fail("STRING_UNTERMINATED");
  }
  bool parse_number(JsonValue& out) {
    const std::size_t begin = pos;
    if (pos < s.size() && s[pos] == '-') ++pos;
    if (pos >= s.size()) return fail("NUMBER_INVALID");
    if (s[pos] == '0') {
      ++pos;
    } else if (s[pos] >= '1' && s[pos] <= '9') {
      while (pos < s.size() && s[pos] >= '0' &&
             s[pos] <= '9')
        ++pos;
    } else {
      return fail("NUMBER_INVALID");
    }
    if (pos < s.size() && s[pos] == '.') {
      ++pos;
      if (pos >= s.size() || s[pos] < '0' || s[pos] > '9')
        return fail("NUMBER_FRACTION_INVALID");
      while (pos < s.size() && s[pos] >= '0' &&
             s[pos] <= '9')
        ++pos;
    }
    if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
      ++pos;
      if (pos < s.size() && (s[pos] == '+' || s[pos] == '-'))
        ++pos;
      if (pos >= s.size() || s[pos] < '0' || s[pos] > '9')
        return fail("NUMBER_EXPONENT_INVALID");
      while (pos < s.size() && s[pos] >= '0' &&
             s[pos] <= '9')
        ++pos;
    }
    out.type = JsonValue::Type::Number;
    out.raw_number = s.substr(begin, pos - begin);
    out.number = std::strtod(out.raw_number.c_str(), nullptr);
    if (!std::isfinite(out.number))
      return fail("NUMBER_NOT_FINITE");
    return true;
  }
  bool parse_value(JsonValue& out, int depth) {
    if (depth > 16) return fail("DEPTH_EXCEEDED");
    skip_ws();
    if (pos >= s.size()) return fail("VALUE_MISSING");
    const char c = s[pos];
    if (c == '{') {
      ++pos;
      out.type = JsonValue::Type::Object;
      if (consume('}')) return true;
      while (true) {
        skip_ws();
        std::string key;
        if (!parse_string(key)) return false;
        if (out.find(key) != nullptr)
          return fail("DUPLICATE_KEY:" + key);
        if (!consume(':')) return fail("COLON_EXPECTED");
        JsonValue value;
        if (!parse_value(value, depth + 1)) return false;
        out.members.emplace_back(std::move(key),
                                 std::move(value));
        if (consume(',')) continue;
        if (consume('}')) return true;
        return fail("OBJECT_SEPARATOR_EXPECTED");
      }
    }
    if (c == '[') {
      ++pos;
      out.type = JsonValue::Type::Array;
      if (consume(']')) return true;
      while (true) {
        JsonValue value;
        if (!parse_value(value, depth + 1)) return false;
        out.items.push_back(std::move(value));
        if (consume(',')) continue;
        if (consume(']')) return true;
        return fail("ARRAY_SEPARATOR_EXPECTED");
      }
    }
    if (c == '"') {
      out.type = JsonValue::Type::String;
      return parse_string(out.str);
    }
    if (c == 't') {
      if (!parse_literal("true")) return false;
      out.type = JsonValue::Type::Bool;
      out.boolean = true;
      return true;
    }
    if (c == 'f') {
      if (!parse_literal("false")) return false;
      out.type = JsonValue::Type::Bool;
      out.boolean = false;
      return true;
    }
    if (c == 'n') {
      if (!parse_literal("null")) return false;
      out.type = JsonValue::Type::Null;
      return true;
    }
    return parse_number(out);
  }
  bool parse(JsonValue& out) {
    if (!parse_value(out, 0)) return false;
    skip_ws();
    if (pos != s.size()) return fail("TRAILING_GARBAGE");
    return true;
  }
};

inline std::string read_file_bytes(
    const std::filesystem::path& path, std::string& bytes) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return "READ_FAILED";
  std::ostringstream ss;
  ss << in.rdbuf();
  if (in.bad()) return "READ_FAILED";
  bytes = ss.str();
  return "";
}

// Exact key set check: "" or KEY_MISSING:/KEY_UNEXPECTED:
inline std::string exact_keys_error(
    const JsonValue& object,
    const std::vector<const char*>& expected) {
  for (const char* key : expected)
    if (object.find(key) == nullptr)
      return std::string("KEY_MISSING:") + key;
  for (const auto& [key, value] : object.members) {
    (void)value;
    bool known = false;
    for (const char* e : expected)
      if (key == e) known = true;
    if (!known) return "KEY_UNEXPECTED:" + key;
  }
  return "";
}

// Parse "<prefix> <peak>ms @ <t>s" label tail numbers.
inline bool parse_peak_label(const std::string& label,
                             double& peak_ms, double& peak_t_s) {
  const std::string marker = "ms @ ";
  const std::size_t at = label.rfind(marker);
  if (at == std::string::npos || label.empty() ||
      label.back() != 's')
    return false;
  const std::string t_part =
      label.substr(at + marker.size(),
                   label.size() - at - marker.size() - 1);
  const std::size_t space = label.rfind(' ', at - 1);
  if (space == std::string::npos) return false;
  const std::string peak_part =
      label.substr(space + 1, at - space - 1);
  auto parse_double = [](const std::string& text,
                         double& out) {
    if (text.empty()) return false;
    char* end = nullptr;
    out = std::strtod(text.c_str(), &end);
    return end == text.c_str() + text.size() &&
           std::isfinite(out);
  };
  return parse_double(peak_part, peak_ms) &&
         parse_double(t_part, peak_t_s);
}
}  // namespace advance23_detail

inline constexpr std::size_t kAvOffsetSvgBatchIndexMaxBytes =
    1024 * 1024;

struct AvOffsetSvgBatchVerifyConfig {
  std::string index_file_name = "index.json";
  bool require_no_extra_files = true;
};

struct AvOffsetSvgBatchVerifiedDocument {
  std::string id;
  std::string file_name;
  std::int64_t bytes = 0;         // index claim == actual
  std::uint64_t hash = 0;         // index claim == actual
  double peak_ms = 0.0;           // index claim
  double peak_t_s = 0.0;          // index claim
  std::int64_t peak_bucket_index = -1;
  std::string label;
  double label_peak_ms = 0.0;     // parsed from label
  double label_peak_t_s = 0.0;    // parsed from label
};

struct AvOffsetSvgBatchVerification {
  std::string error;  // "" when the batch verified whole
  std::vector<AvOffsetSvgBatchVerifiedDocument> documents;
  std::int64_t total_bytes = 0;
  std::int64_t index_bytes = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Read-only verification of an advance22 batch
// directory. Every inconsistency is a named refusal;
// no file is created, modified or deleted.
inline AvOffsetSvgBatchVerification verify_av_offset_svg_batch(
    const std::filesystem::path& output_dir,
    const AvOffsetSvgBatchVerifyConfig& cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::fmt_fixed;
  namespace fs = std::filesystem;
  AvOffsetSvgBatchVerification out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.documents.clear();
    out.lines.clear();
    out.total_bytes = 0;
    return out;
  };
  const std::string prefix = "M10_SVG_BATCH_VERIFY_";
  if (!advance22_detail::batch_file_name_valid(
          cfg.index_file_name, ".json"))
    return refuse(prefix + "INDEX_NAME_INVALID:" +
                  cfg.index_file_name);
  std::error_code ec;
  if (!fs::exists(output_dir, ec))
    return refuse(prefix + "DIR_MISSING:" +
                  output_dir.string());
  if (!fs::is_directory(output_dir, ec))
    return refuse(prefix + "DIR_NOT_DIRECTORY:" +
                  output_dir.string());
  const fs::path index_path = output_dir / cfg.index_file_name;
  if (!fs::exists(index_path, ec))
    return refuse(prefix + "INDEX_MISSING:" +
                  cfg.index_file_name);
  if (!fs::is_regular_file(index_path, ec))
    return refuse(prefix + "INDEX_NOT_REGULAR_FILE:" +
                  cfg.index_file_name);
  std::string index_json;
  if (!advance23_detail::read_file_bytes(index_path,
                                         index_json)
           .empty())
    return refuse(prefix + "INDEX_READ_FAILED:" +
                  cfg.index_file_name);
  out.index_bytes =
      static_cast<std::int64_t>(index_json.size());
  if (index_json.size() > kAvOffsetSvgBatchIndexMaxBytes)
    return refuse(prefix + "INDEX_TOO_LARGE:" +
                  std::to_string(index_json.size()) + ":max=" +
                  std::to_string(
                      kAvOffsetSvgBatchIndexMaxBytes));

  advance23_detail::JsonValue root;
  advance23_detail::JsonParser parser(index_json);
  if (!parser.parse(root))
    return refuse(prefix + "INDEX_JSON_INVALID:" +
                  parser.error);
  if (root.type != advance23_detail::JsonValue::Type::Object)
    return refuse(prefix + "INDEX_NOT_OBJECT");
  const std::string keys_error =
      advance23_detail::exact_keys_error(
          root, {"schema", "document_count", "total_bytes",
                 "documents", "real_gpu"});
  if (!keys_error.empty())
    return refuse(prefix + "INDEX_" + keys_error);
  const advance23_detail::JsonValue& schema =
      *root.find("schema");
  if (schema.type !=
          advance23_detail::JsonValue::Type::String ||
      schema.str != kAvOffsetSvgBatchIndexSchema)
    return refuse(prefix + "SCHEMA_MISMATCH:" +
                  (schema.type ==
                           advance23_detail::JsonValue::Type::
                               String
                       ? schema.str
                       : std::string("<not-a-string>")) +
                  ":expected=" + kAvOffsetSvgBatchIndexSchema);
  const advance23_detail::JsonValue& real_gpu =
      *root.find("real_gpu");
  if (real_gpu.type !=
          advance23_detail::JsonValue::Type::String ||
      real_gpu.str != "NOT_VERIFIED")
    return refuse(prefix + "REAL_GPU_NOT_NOT_VERIFIED:" +
                  (real_gpu.type ==
                           advance23_detail::JsonValue::Type::
                               String
                       ? real_gpu.str
                       : std::string("<not-a-string>")));
  std::int64_t document_count = -1;
  std::int64_t total_bytes = -1;
  if (!root.find("document_count")->is_integer(
          document_count) ||
      document_count < 1 ||
      document_count >
          static_cast<std::int64_t>(
              kAvOffsetSvgBatchMaxDocuments))
    return refuse(prefix + "DOCUMENT_COUNT_INVALID:" +
                  root.find("document_count")->raw_number);
  if (!root.find("total_bytes")->is_integer(total_bytes) ||
      total_bytes <= 0)
    return refuse(prefix + "TOTAL_BYTES_INVALID:" +
                  root.find("total_bytes")->raw_number);
  const advance23_detail::JsonValue& documents =
      *root.find("documents");
  if (documents.type !=
      advance23_detail::JsonValue::Type::Array)
    return refuse(prefix + "DOCUMENTS_NOT_ARRAY");
  if (static_cast<std::int64_t>(documents.items.size()) !=
      document_count)
    return refuse(prefix + "DOCUMENT_COUNT_MISMATCH:index=" +
                  std::to_string(document_count) +
                  ":documents=" +
                  std::to_string(documents.items.size()));

  std::set<std::string> ids;
  std::set<std::string> file_names;
  std::int64_t sum_bytes = 0;
  for (std::size_t i = 0; i < documents.items.size(); ++i) {
    const advance23_detail::JsonValue& doc =
        documents.items[i];
    const std::string where =
        ":index=" + std::to_string(i);
    if (doc.type != advance23_detail::JsonValue::Type::Object)
      return refuse(prefix + "DOCUMENT_NOT_OBJECT" + where);
    const std::string doc_keys_error =
        advance23_detail::exact_keys_error(
            doc, {"id", "file", "bytes", "hash", "peak_ms",
                  "peak_t_s", "peak_bucket_index", "label"});
    if (!doc_keys_error.empty())
      return refuse(prefix + "DOCUMENT_" + doc_keys_error +
                    where);
    AvOffsetSvgBatchVerifiedDocument verified;
    const advance23_detail::JsonValue& id = *doc.find("id");
    const advance23_detail::JsonValue& file =
        *doc.find("file");
    const advance23_detail::JsonValue& hash =
        *doc.find("hash");
    const advance23_detail::JsonValue& label =
        *doc.find("label");
    if (id.type != advance23_detail::JsonValue::Type::String ||
        !advance22_detail::batch_id_valid(id.str))
      return refuse(prefix + "ID_INVALID" + where + ":" +
                    (id.type ==
                             advance23_detail::JsonValue::
                                 Type::String
                         ? id.str
                         : std::string("<not-a-string>")));
    verified.id = id.str;
    if (!ids.insert(verified.id).second)
      return refuse(prefix + "DUPLICATE_ID:" + verified.id);
    if (file.type !=
            advance23_detail::JsonValue::Type::String ||
        !advance22_detail::batch_file_name_valid(file.str,
                                                 ".svg"))
      return refuse(prefix + "FILE_NAME_INVALID:" +
                    verified.id + ":" +
                    (file.type ==
                             advance23_detail::JsonValue::
                                 Type::String
                         ? file.str
                         : std::string("<not-a-string>")));
    verified.file_name = file.str;
    if (!file_names.insert(verified.file_name).second)
      return refuse(prefix + "DUPLICATE_FILE:" +
                    verified.file_name);
    std::int64_t bytes = -1;
    if (!doc.find("bytes")->is_integer(bytes) || bytes <= 0)
      return refuse(prefix + "BYTES_INVALID:" + verified.id +
                    ":" + doc.find("bytes")->raw_number);
    verified.bytes = bytes;
    sum_bytes += bytes;
    if (hash.type !=
            advance23_detail::JsonValue::Type::String ||
        hash.str.size() != 16)
      return refuse(prefix + "HASH_FORMAT_INVALID:" +
                    verified.id);
    std::uint64_t parsed_hash = 0;
    for (const char ch : hash.str) {
      parsed_hash <<= 4;
      if (ch >= '0' && ch <= '9')
        parsed_hash |= static_cast<std::uint64_t>(ch - '0');
      else if (ch >= 'a' && ch <= 'f')
        parsed_hash |=
            static_cast<std::uint64_t>(ch - 'a' + 10);
      else
        return refuse(prefix + "HASH_FORMAT_INVALID:" +
                      verified.id + ":" + hash.str);
    }
    verified.hash = parsed_hash;
    const advance23_detail::JsonValue& peak_ms =
        *doc.find("peak_ms");
    const advance23_detail::JsonValue& peak_t_s =
        *doc.find("peak_t_s");
    if (peak_ms.type !=
            advance23_detail::JsonValue::Type::Number ||
        peak_t_s.type !=
            advance23_detail::JsonValue::Type::Number)
      return refuse(prefix + "PEAK_TYPE_INVALID:" +
                    verified.id);
    verified.peak_ms = peak_ms.number;
    verified.peak_t_s = peak_t_s.number;
    std::int64_t bucket = -1;
    if (!doc.find("peak_bucket_index")->is_integer(bucket) ||
        bucket < 0)
      return refuse(prefix + "PEAK_BUCKET_INVALID:" +
                    verified.id + ":" +
                    doc.find("peak_bucket_index")->raw_number);
    verified.peak_bucket_index = bucket;
    if (label.type !=
            advance23_detail::JsonValue::Type::String ||
        label.str.empty() ||
        advance22_detail::has_control_char(label.str))
      return refuse(prefix + "LABEL_INVALID:" + verified.id);
    verified.label = label.str;
    if (!advance23_detail::parse_peak_label(
            verified.label, verified.label_peak_ms,
            verified.label_peak_t_s))
      return refuse(prefix + "PEAK_LABEL_UNPARSEABLE:" +
                    verified.id + ":label=\"" + verified.label +
                    "\"");
    // Label numbers are 2dp, index numbers 3dp: agree
    // within combined rounding.
    if (std::abs(verified.label_peak_ms - verified.peak_ms) >
        0.0051)
      return refuse(prefix + "PEAK_MS_MISMATCH:" +
                    verified.id + ":index=" +
                    fmt_fixed(verified.peak_ms, 3) +
                    ":label=" +
                    fmt_fixed(verified.label_peak_ms, 2));
    if (std::abs(verified.label_peak_t_s - verified.peak_t_s) >
        0.0051)
      return refuse(prefix + "PEAK_T_MISMATCH:" + verified.id +
                    ":index=" +
                    fmt_fixed(verified.peak_t_s, 3) +
                    ":label=" +
                    fmt_fixed(verified.label_peak_t_s, 2));

    const fs::path doc_path = output_dir / verified.file_name;
    if (!fs::exists(doc_path, ec))
      return refuse(prefix + "DOCUMENT_MISSING:" +
                    verified.id + ":" + verified.file_name);
    if (!fs::is_regular_file(doc_path, ec))
      return refuse(prefix + "DOCUMENT_NOT_REGULAR_FILE:" +
                    verified.id + ":" + verified.file_name);
    std::string svg;
    if (!advance23_detail::read_file_bytes(doc_path, svg)
             .empty())
      return refuse(prefix + "DOCUMENT_READ_FAILED:" +
                    verified.id + ":" + verified.file_name);
    if (static_cast<std::int64_t>(svg.size()) !=
        verified.bytes)
      return refuse(prefix + "BYTES_MISMATCH:" + verified.id +
                    ":index=" +
                    std::to_string(verified.bytes) +
                    ":actual=" + std::to_string(svg.size()));
    const std::uint64_t actual_hash =
        advance20_detail::fnv1a(svg);
    if (actual_hash != verified.hash)
      return refuse(prefix + "HASH_MISMATCH:" + verified.id +
                    ":index=" +
                    advance21_detail::hex64(verified.hash) +
                    ":actual=" +
                    advance21_detail::hex64(actual_hash));
    const std::string close = "</svg>\n";
    if (svg.rfind("<?xml version=\"1.0\"", 0) != 0 ||
        svg.size() < close.size() ||
        svg.compare(svg.size() - close.size(), close.size(),
                    close) != 0 ||
        svg.find("id=\"peak-annotation\"") ==
            std::string::npos ||
        svg.find("<script") != std::string::npos)
      return refuse(prefix + "SVG_SHAPE_INVALID:" +
                    verified.id);
    if (svg.find(advance16_detail::xml_escape(
            verified.label)) == std::string::npos)
      return refuse(prefix + "LABEL_NOT_IN_SVG:" +
                    verified.id);
    out.documents.push_back(std::move(verified));
  }
  if (sum_bytes != total_bytes)
    return refuse(prefix + "TOTAL_BYTES_MISMATCH:index=" +
                  std::to_string(total_bytes) + ":sum=" +
                  std::to_string(sum_bytes));
  out.total_bytes = total_bytes;

  if (cfg.require_no_extra_files) {
    std::set<std::string> expected = file_names;
    expected.insert(cfg.index_file_name);
    std::vector<std::string> extras;
    for (const fs::directory_entry& entry :
         fs::directory_iterator(output_dir, ec)) {
      const std::string name =
          entry.path().filename().string();
      if (expected.count(name) == 0) extras.push_back(name);
    }
    if (ec)
      return refuse(prefix + "DIR_LIST_FAILED:" +
                    output_dir.string());
    if (!extras.empty()) {
      std::sort(extras.begin(), extras.end());
      return refuse(prefix + "EXTRA_FILE:" + extras.front() +
                    ":extra_count=" +
                    std::to_string(extras.size()));
    }
  }

  std::uint64_t h = kHashSeed;
  for (const AvOffsetSvgBatchVerifiedDocument& d :
       out.documents) {
    out.lines.push_back(
        "M10_SVG_BATCH_VERIFY_DOCUMENT id=" + d.id +
        " file=" + d.file_name +
        " bytes=" + std::to_string(d.bytes) +
        " hash=" + advance21_detail::hex64(d.hash) +
        " peak_ms=" + fmt_fixed(d.peak_ms, 3) +
        " peak_t_s=" + fmt_fixed(d.peak_t_s, 3) +
        " peak_bucket_index=" +
        std::to_string(d.peak_bucket_index) + " label=\"" +
        d.label + "\" label_peak_ms=" +
        fmt_fixed(d.label_peak_ms, 2) + " label_peak_t_s=" +
        fmt_fixed(d.label_peak_t_s, 2) + " verified=true");
    h = hash_str(h, d.id);
    h = hash_mix(h, d.hash);
  }
  out.lines.push_back(
      "M10_SVG_BATCH_VERIFY documents=" +
      std::to_string(out.documents.size()) +
      " total_bytes=" + std::to_string(out.total_bytes) +
      " index=" + cfg.index_file_name + " index_bytes=" +
      std::to_string(out.index_bytes) +
      " extra_files=0 peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED");
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

// ============================ AICL+ =========================
// Panel batch cursor sequence (package batch + cursor).
struct AiclPanelBatchCursorStep {
  std::string label;  // caller step name, unique
  AiclPanelCursorText snapshot;
  // Package name -> named batch status at this step, in
  // panel row order.
  std::vector<std::pair<std::string, std::string>>
      package_statuses;
  std::int64_t batch_loaded = 0;
  std::int64_t batch_failed = 0;
  std::int64_t batch_skipped = 0;
};

struct AiclPanelBatchCursorSequence {
  std::string error;  // "" when the sequence is whole
  std::vector<AiclPanelBatchCursorStep> steps;
  // The advance22 cursor-sequence validation result the
  // snapshots passed (empty steps on refusal).
  AiclPanelCursorSequence cursor_sequence;
  // Always false: pure data, A3 stays unauthorized.
  bool ai_policy_widened = false;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

// Validate batch state + cursor snapshots as one
// sequence or refuse it whole: a partial record would
// misstate which package was isolated when.
inline AiclPanelBatchCursorSequence
build_aicl_panel_batch_cursor_sequence(
    std::vector<AiclPanelBatchCursorStep> steps) {
  using namespace advance17_detail;
  AiclPanelBatchCursorSequence out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.steps.clear();
    out.lines.clear();
    out.cursor_sequence = AiclPanelCursorSequence{};
    return out;
  };
  if (steps.empty())
    return refuse("AICL_PANEL_BATCH_CURSOR_NO_STEPS");
  std::vector<AiclPanelCursorSequenceStep> cursor_steps;
  cursor_steps.reserve(steps.size());
  for (const AiclPanelBatchCursorStep& step : steps)
    cursor_steps.push_back({step.label, step.snapshot});
  AiclPanelCursorSequence cursor =
      build_aicl_panel_cursor_sequence(
          std::move(cursor_steps));
  if (!cursor.ok())
    return refuse("AICL_PANEL_BATCH_CURSOR_SNAPSHOT_"
                  "SEQUENCE_REFUSED:" +
                  cursor.error);

  static const char* kKnownStatuses[] = {
      "ALL_LOADED", "PARTIAL", "ROLLED_BACK", "FAILED",
      "BATCH_REFUSED"};
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, cursor.hash);
  for (std::size_t i = 0; i < steps.size(); ++i) {
    const AiclPanelBatchCursorStep& step = steps[i];
    if (step.package_statuses.empty())
      return refuse("AICL_PANEL_BATCH_CURSOR_NO_PACKAGES:" +
                    step.label);
    if (step.snapshot.row_count !=
        static_cast<std::int64_t>(
            step.package_statuses.size()))
      return refuse(
          "AICL_PANEL_BATCH_CURSOR_ROW_COUNT_MISMATCH:" +
          step.label + ":rows=" +
          std::to_string(step.snapshot.row_count) +
          ":packages=" +
          std::to_string(step.package_statuses.size()));
    if (step.batch_loaded < 0 || step.batch_failed < 0 ||
        step.batch_skipped < 0)
      return refuse("AICL_PANEL_BATCH_CURSOR_COUNTS_INVALID:" +
                    step.label);
    std::set<std::string> names;
    bool all_loaded = true;
    bool any_batch_refused = false;
    std::string statuses;
    for (const auto& [name, status] :
         step.package_statuses) {
      if (name.empty() ||
          advance22_detail::has_control_char(name) ||
          name.find_first_of(":,= ") != std::string::npos)
        return refuse(
            "AICL_PANEL_BATCH_CURSOR_PACKAGE_NAME_INVALID:" +
            step.label + ":" + name);
      if (!names.insert(name).second)
        return refuse(
            "AICL_PANEL_BATCH_CURSOR_DUPLICATE_PACKAGE:" +
            step.label + ":" + name);
      bool known = false;
      for (const char* k : kKnownStatuses)
        if (status == k) known = true;
      if (!known)
        return refuse(
            "AICL_PANEL_BATCH_CURSOR_STATUS_UNKNOWN:" +
            step.label + ":" + name + ":" + status);
      if (status != "ALL_LOADED") all_loaded = false;
      if (status == "BATCH_REFUSED") any_batch_refused = true;
      if (!statuses.empty()) statuses += ",";
      statuses += name + ":" + status;
      h = hash_str(h, name);
      h = hash_str(h, status);
    }
    if (all_loaded &&
        (step.batch_failed > 0 || step.batch_skipped > 0 ||
         step.batch_loaded == 0))
      return refuse(
          "AICL_PANEL_BATCH_CURSOR_STATUS_COUNT_"
          "INCONSISTENT:" +
          step.label + ":all ALL_LOADED but loaded=" +
          std::to_string(step.batch_loaded) + " failed=" +
          std::to_string(step.batch_failed) + " skipped=" +
          std::to_string(step.batch_skipped));
    if (any_batch_refused && step.batch_loaded > 0)
      return refuse(
          "AICL_PANEL_BATCH_CURSOR_STATUS_COUNT_"
          "INCONSISTENT:" +
          step.label + ":BATCH_REFUSED but loaded=" +
          std::to_string(step.batch_loaded));
    out.lines.push_back(
        "AICL_PANEL_BATCH_CURSOR_STEP index=" +
        std::to_string(i) + " label=" + step.label +
        " focus=" +
        (step.snapshot.focused_id.empty()
             ? "none"
             : step.snapshot.focused_id) +
        " packages=" + statuses +
        " loaded=" + std::to_string(step.batch_loaded) +
        " failed=" + std::to_string(step.batch_failed) +
        " skipped=" + std::to_string(step.batch_skipped) +
        " snapshot_hash=" +
        advance21_detail::hex64(step.snapshot.hash) +
        " ai_policy_widened=false");
    h = hash_mix(h, static_cast<std::uint64_t>(
                        step.batch_loaded));
    h = hash_mix(h, static_cast<std::uint64_t>(
                        step.batch_failed));
  }
  out.lines.push_back(
      "AICL_PANEL_BATCH_CURSOR_SEQUENCE steps=" +
      std::to_string(steps.size()) +
      " ai_policy_widened=false note=\"" +
      std::string(kAiclPanelCursorAiPolicyNote) + "\"");
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  out.cursor_sequence = std::move(cursor);
  out.steps = std::move(steps);
  return out;
}

// ============================ M11+ ==========================
// Determinism verdict verify + console render, one gate.
struct ImportBatchDeterminismVerdictRender {
  std::string error;  // "" when verdict rendered whole
  ImportBatchWorkerDeterminism verdict;
  ImportBatchDeterminismConsoleText console;
  bool deterministic = false;
  int formal_assets_present = 0;
  std::vector<std::string> lines;  // empty on refusal
  std::uint64_t hash = 0;
  bool ok() const { return error.empty(); }
};

inline ImportBatchDeterminismVerdictRender
verify_and_render_import_batch_determinism(
    const std::vector<ImportBatchProgressReport>& reports,
    const std::vector<int>& worker_counts,
    const ImportBatchDeterminismConsoleConfig& console_cfg =
        {},
    const ImportBatchCanonicalConfig& canonical_cfg = {}) {
  using namespace advance17_detail;
  using advance20_detail::bool_name;
  ImportBatchDeterminismVerdictRender out;
  auto refuse = [&out](const std::string& error) {
    out.error = error;
    out.lines.clear();
    out.console = ImportBatchDeterminismConsoleText{};
    return out;
  };
  out.verdict = verify_import_batch_worker_determinism(
      reports, worker_counts, canonical_cfg);
  if (!out.verdict.ok())
    return refuse(
        "IMPORT_BATCH_DETERMINISM_VERDICT_RENDER_VERDICT_"
        "REFUSED:" +
        out.verdict.error);
  out.deterministic = out.verdict.deterministic;
  out.formal_assets_present =
      out.verdict.formal_assets_present;
  out.console = render_import_batch_determinism_console_text(
      out.verdict, console_cfg);
  if (!out.console.ok())
    return refuse(
        "IMPORT_BATCH_DETERMINISM_VERDICT_RENDER_CONSOLE_"
        "REFUSED:" +
        out.console.error);
  if (out.console.deterministic != out.verdict.deterministic ||
      out.console.formal_assets_present !=
          out.verdict.formal_assets_present ||
      out.formal_assets_present != 0)
    return refuse(
        "IMPORT_BATCH_DETERMINISM_VERDICT_RENDER_"
        "INCONSISTENT:verdict_deterministic=" +
        std::string(bool_name(out.verdict.deterministic)) +
        ":console_deterministic=" +
        bool_name(out.console.deterministic) +
        ":formal_assets_present=" +
        std::to_string(out.formal_assets_present) +
        ":expected=0");
  std::string workers_list;
  for (std::size_t i = 0; i < worker_counts.size(); ++i) {
    if (i > 0) workers_list += ",";
    workers_list += std::to_string(worker_counts[i]);
  }
  out.lines = out.verdict.lines;
  out.lines.push_back(
      "M11_VERDICT_RENDER workers=" + workers_list +
      " deterministic=" + bool_name(out.deterministic) +
      " formal_assets_present=0 console_lines=" +
      std::to_string(out.console.line_count) +
      " console_hash=" +
      advance21_detail::hex64(out.console.hash) +
      " canonical_hash=" +
      advance21_detail::hex64(out.verdict.canonical_hash));
  std::uint64_t h = kHashSeed;
  h = hash_mix(h, out.verdict.hash);
  h = hash_mix(h, out.console.hash);
  for (const std::string& l : out.lines) h = hash_str(h, l);
  out.hash = h;
  return out;
}

}  // namespace wf::milestone
