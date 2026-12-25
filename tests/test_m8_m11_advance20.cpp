// M8-M11 advance twentieth-cut tests (2026-12-26):
// M9 peak-anchored recommendation (v17 measured
// mean 6.167 / peak 29.718 burst ratio 4.82 forces
// require_window_guarantee and falls back tight ->
// default with a named reason; the advance19 legacy
// failure window 3031632bps / held=false is retained
// and re-verified as a red record, the same-frames
// default fallback observation 2669072bps / 44.37dB
// verifies held=true; low-peak content still
// recommends tight; threshold boundary, cap-covers-
// bound, already-required and no-guaranteed-profile
// refusals. No encode runs in this test: observations
// are the advance19 measured values replayed at unit
// level, labelled as such), M10 offset SVG peak
// annotation (largest-|peak| bucket ring/leader/
// value+time label over the advance16 document and
// the advance18 multi-track document, XML escaping,
// illegal label / failed source named refusals with
// no partial document, determinism), AICL keyboard
// navigation (ArrowUp/Down bounded steps, PageUp/
// PageDown clamped page steps, NextError without
// wrap, unknown key / invalid page size / empty
// panel named refusals leaving state hash untouched,
// selection never moved by keys, diff apply keeps
// NextError on the committed snapshot,
// ai_policy_widened=false), M11 progress console
// snapshot sequence (real toy batch, PARTIAL prefix
// snapshots at queued/terminal checkpoints, final
// snapshot byte-identical to the advance19 renderer,
// prefix/sequence named refusals with no partial
// output, formal_assets_present == 0).
// Self-contained main (single TU, no Catch) so the
// same file also runs under ThreadSanitizer. CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance20.cpp -pthread -o /tmp/t20
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance20.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool cond, const char* expr, int line) {
  ++g_checks;
  if (!cond) {
    ++g_failures;
    std::printf("FAIL line %d: %s\n", line, expr);
  }
}
#define CHECK(cond) check(static_cast<bool>(cond), #cond, __LINE__)

bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
bool any_contains(const std::vector<std::string>& lines,
                  const char* needle) {
  for (const std::string& l : lines)
    if (contains(l, needle)) return true;
  return false;
}
std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}

// ---- toy import fixtures (same shape as advance18) ----
std::vector<std::uint8_t> make_wmfproj(
    const std::string& manifest, const std::string& project) {
  std::vector<std::uint8_t> out;
  auto put16 = [&out](std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
  };
  auto put32 = [&out](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  auto entry = [&](const std::string& name,
                   const std::string& body) {
    put32(0x04034b50u);
    put16(20); put16(0); put16(0);
    put16(0); put16(0x21);
    put32(0);
    put32(static_cast<std::uint32_t>(body.size()));
    put32(static_cast<std::uint32_t>(body.size()));
    put16(static_cast<std::uint16_t>(name.size()));
    put16(0);
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), body.begin(), body.end());
  };
  entry("manifest.json", manifest);
  entry("project.json", project);
  return out;
}

std::vector<std::uint8_t> toy_wmfproj() {
  const std::string project =
      "{\"schema_version\":\"wmf.project.v1\","
      "\"name\":\"toy_rock\","
      "\"license\":{\"spdx\":\"CC0-1.0\","
      "\"commercial_use\":\"allowed\"},\"meshes\":[],"
      "\"materials\":[]}";
  const std::string manifest =
      "{\"format\":\"wmfproj\",\"schema_version\":"
      "\"wmf.project.v1\",\"project_name\":\"toy_rock\","
      "\"content_sha256\":\"" +
      formal_asset_sha256_hex(project) +
      "\",\"producer\":{\"name\":\"WEFT MODEL FORGE\","
      "\"version\":\"0.1.0\"},\"versions\":{"
      "\"knowledge_version\":\"kb-2026-12-10.1\","
      "\"skill_version\":\"1\","
      "\"validation_rules_version\":\"1\"}}";
  return make_wmfproj(manifest, project);
}

LodMesh make_sphere(int rings, int segs, double radius) {
  LodMesh m;
  for (int r = 0; r <= rings; ++r) {
    const double phi = 3.141592653589793 * r / rings;
    for (int s = 0; s < segs; ++s) {
      const double th = 2 * 3.141592653589793 * s / segs;
      m.positions.push_back(
          {radius * std::sin(phi) * std::cos(th),
           radius * std::cos(phi),
           radius * std::sin(phi) * std::sin(th)});
    }
  }
  auto idx = [&](int r, int s) {
    return static_cast<std::uint32_t>(
        r * segs + ((s % segs + segs) % segs));
  };
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segs; ++s) {
      m.faces.push_back({idx(r, s), idx(r + 1, s), idx(r, s + 1)});
      m.faces.push_back(
          {idx(r, s + 1), idx(r + 1, s), idx(r + 1, s + 1)});
    }
  return m;
}

struct ToyFiles {
  fs::path dir;
  std::string asset_bytes = "toy-glb-bytes-not-formal";
  explicit ToyFiles(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    std::ofstream(dir / "toy.glb", std::ios::binary)
        << asset_bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence (not a formal asset)\n";
  }
  ~ToyFiles() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  FormalAssetCandidate candidate(
      const std::string& requirement_id) const {
    FormalAssetCandidate c;
    c.requirement_id = requirement_id;
    c.asset_path = (dir / "toy.glb").string();
    c.licence_path = (dir / "toy.LICENCE.txt").string();
    c.declared_sha256_hex =
        formal_asset_sha256_hex(asset_bytes);
    c.format = "glb";
    c.triangles = 256;
    c.texture_px = 256;
    c.lod_levels = 3;
    c.route = AssetLicenceRoute::DownloadCc0;
    c.synthetic = false;  // toy requirement, not formal
    return c;
  }
};

std::vector<FormalAssetRequirement> toy_requirements(
    const std::vector<std::string>& ids) {
  std::vector<FormalAssetRequirement> out;
  for (const std::string& id : ids)
    out.push_back({id, "pipeline fixture (not formal)",
                   "glb", 1000, 512, 3,
                   AssetLicenceRoute::DownloadCc0, true,
                   "REQUIRED_NOT_PRESENT",
                   "test fixture only"});
  return out;
}

ImportBatchItem make_item(const ToyFiles& files,
                          const std::string& item_id,
                          const std::string& requirement_id,
                          int priority,
                          std::vector<LodLevelStats>* sink,
                          bool toy = true) {
  ImportBatchItem item;
  item.item_id = item_id;
  item.input.wmfproj_bytes = toy_wmfproj();
  item.input.task.task_id = item_id;
  item.input.task.candidate = files.candidate(requirement_id);
  item.input.qem_source_mesh = make_sphere(8, 16, 1.0);
  if (sink != nullptr)
    item.input.qem_stats_sink =
        [sink](const LodGenerationJob&,
               const std::vector<LodLevelStats>& levels) {
          *sink = levels;
        };
  item.input.toy_fixture_not_formal = toy;
  item.input.priority = priority;
  return item;
}

// ---- M9 peak-anchored recommendation ----
VbvProfileRecommendInput rec_input(double mean, double peak,
                                   bool require = false,
                                   std::int64_t cap = 3'000'000) {
  VbvProfileRecommendInput in;
  in.complexity.mean = mean;
  in.complexity.peak = peak;
  in.complexity.frame_pairs = 239;
  in.window_cap_bps = cap;
  in.require_window_guarantee = require;
  return in;
}
AutoEncodeObservation obs(std::int64_t window, double psnr,
                          std::int64_t avg) {
  AutoEncodeObservation o;
  o.measured_worst_window_bps = window;
  o.measured_psnr_db = psnr;
  o.measured_avg_bps = avg;
  o.frames = 240;
  o.width = 640;
  o.height = 360;
  return o;
}

void test_m9_peak_anchor_v17_fallback_held() {
  // Advance19 measured v17 pan-crop statistics.
  const VbvPeakAnchoredRecommendation r =
      recommend_vbv_profile_peak_anchored(
          rec_input(6.167, 29.718));
  CHECK(r.ok());
  CHECK(r.base_profile_name == "tight_2p5m");
  CHECK(r.recommendation.profile_name == "default_2m");
  CHECK(r.high_peak);
  CHECK((r.peak_mean_ratio > 4.81 && r.peak_mean_ratio < 4.83));
  CHECK(r.peak_mean_ratio_threshold == 3.0);
  CHECK(!r.caller_require_window_guarantee);
  CHECK(r.effective_require_window_guarantee);
  CHECK(r.peak_forced_guarantee);
  CHECK(r.peak_fallback_applied);
  CHECK(r.reason ==
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_FALLBACK_"
        "DEFAULT");
  CHECK(r.recommendation.guarantees_window_cap);
  CHECK(r.recommendation.window_bound_bps == 3'000'000);
  CHECK(r.recommendation.complexity_band == "HIGH_MEASURED");
  CHECK(any_contains(r.lines, "M9_PEAK_ANCHORED profile="
                              "default_2m"));
  CHECK(any_contains(r.lines, "base_profile=tight_2p5m"));
  CHECK(any_contains(r.lines, "peak_mean_ratio=4.8189"));
  CHECK(any_contains(r.lines, "high_peak=true"));
  CHECK(any_contains(r.lines, "peak_fallback_applied=true"));
  CHECK(any_contains(r.lines,
                     "effective_require_window_guarantee="
                     "true"));
  // Legacy red record retained, named in the output.
  CHECK(kVbvPeakAnchorLegacyFailureWindowBps == 3'031'632);
  CHECK(contains(r.legacy_failure_note, "3031632"));
  CHECK(contains(r.legacy_failure_note, "held=false"));
  CHECK(any_contains(r.lines, "M9_PEAK_ANCHOR_LEGACY"));
  CHECK(any_contains(r.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(r.lines, "retained_not_erased=true"));

  const VbvPeakAnchoredRecommendation r2 =
      recommend_vbv_profile_peak_anchored(
          rec_input(6.167, 29.718));
  CHECK(r2.hash == r.hash);  // deterministic
  CHECK(r2.lines == r.lines);

  // Capture resolution carries the fallback unchanged.
  const CaptureProfileModeResult resolved =
      peak_anchored_capture_resolution(r);
  CHECK(resolved.ok());
  CHECK(resolved.mode_effective == "auto");
  CHECK(resolved.profile_name == "default_2m");
  CHECK(resolved.has_recommendation);
  CHECK(resolved.guarantees_window_cap);
  CHECK(resolved.log_lines == r.lines);

  // Held logic on the advance19 same-frames measured
  // fallback observation (window 2669072, PSNR 44.37,
  // avg 1956312). Unit-level replay of measured
  // values; no encode runs in this test.
  const AutoEncodeVerification v =
      verify_peak_anchored_auto_encode(
          r, obs(2'669'072, 44.37, 1'956'312));
  CHECK(v.ok());
  CHECK(v.profile_name == "default_2m");
  CHECK(v.window_within_cap);
  CHECK(v.guarantees_window_cap);
  CHECK(v.psnr_verdict == "ABOVE_EXPECTED_INTERVAL");
  CHECK(v.recommendation_held);
  CHECK(any_contains(v.lines, "MEASURED_WITHIN_CAP"));
  CHECK(any_contains(v.lines, "recommendation_held=true"));
  std::printf(
      "M9_PEAK_ANCHORED_UNIT_REPLAY real_encode=false "
      "obs=advance19_measured_fallback window=2669072 "
      "psnr=44.37 held=true legacy_window=3031632 "
      "retained=true\n");

  // The legacy failure itself still verifies red
  // through the old mean-only path: not erased, not
  // rewritten as a pass.
  CaptureProfileModeInput legacy_in;
  legacy_in.mode = "auto";
  legacy_in.has_complexity = true;
  legacy_in.complexity.mean = 6.167;
  legacy_in.complexity.peak = 29.718;
  legacy_in.complexity.frame_pairs = 239;
  const CaptureProfileModeResult legacy =
      resolve_capture_profile_mode(legacy_in);
  CHECK((legacy.ok() && legacy.profile_name == "tight_2p5m"));
  CHECK(!legacy.guarantees_window_cap);
  const AutoEncodeVerification legacy_v =
      verify_auto_encode_observation(
          legacy, obs(kVbvPeakAnchorLegacyFailureWindowBps,
                      45.08, 2'367'652));
  CHECK(legacy_v.ok());
  CHECK(!legacy_v.window_within_cap);
  CHECK(!legacy_v.recommendation_held);
  CHECK(any_contains(legacy_v.lines, "MEASURED_OVER_CAP"));
  CHECK(any_contains(legacy_v.lines,
                     "recommendation_held=false"));
}

void test_m9_peak_anchor_low_peak_and_edges() {
  // Low-peak camera-motion-like content: tight stands,
  // guarantee still honestly false under the 3.0M cap.
  const VbvPeakAnchoredRecommendation low =
      recommend_vbv_profile_peak_anchored(
          rec_input(4.5, 6.79));
  CHECK(low.ok());
  CHECK(low.base_profile_name == "tight_2p5m");
  CHECK(low.recommendation.profile_name == "tight_2p5m");
  CHECK(!low.high_peak);
  CHECK((low.peak_mean_ratio > 1.50 &&
        low.peak_mean_ratio < 1.52));
  CHECK(!low.effective_require_window_guarantee);
  CHECK(!low.peak_forced_guarantee);
  CHECK(!low.peak_fallback_applied);
  CHECK(low.reason == "PEAK_MEAN_RATIO_WITHIN_ANCHOR");
  CHECK(!low.recommendation.guarantees_window_cap);
  CHECK(low.lines.size() == 1);  // no legacy line needed
  CHECK(contains(low.legacy_failure_note, "3031632"));

  // Threshold boundary: ratio exactly 3.0 is not a
  // burst (strictly above), just past it falls back.
  const VbvPeakAnchoredRecommendation at =
      recommend_vbv_profile_peak_anchored(rec_input(2.0, 6.0));
  CHECK((at.ok() && !at.high_peak));
  CHECK(at.recommendation.profile_name == "tight_2p5m");
  const VbvPeakAnchoredRecommendation past =
      recommend_vbv_profile_peak_anchored(
          rec_input(2.0, 6.02));
  CHECK((past.ok() && past.high_peak));
  CHECK(past.recommendation.profile_name == "default_2m");
  CHECK(past.peak_fallback_applied);

  // Caller already required the guarantee: same
  // fallback, but the peak rule did not force it.
  const VbvPeakAnchoredRecommendation already =
      recommend_vbv_profile_peak_anchored(
          rec_input(6.167, 29.718, true));
  CHECK(already.ok());
  CHECK(already.base_profile_name == "default_2m");
  CHECK(already.recommendation.profile_name == "default_2m");
  CHECK(already.high_peak);
  CHECK(!already.peak_forced_guarantee);
  CHECK(!already.peak_fallback_applied);
  CHECK(already.reason ==
        "PEAK_MEAN_RATIO_HIGH_GUARANTEE_ALREADY_REQUIRED");

  // Cap covering the tight bound: forcing the
  // guarantee keeps tight, now genuinely guaranteed.
  const VbvPeakAnchoredRecommendation covered =
      recommend_vbv_profile_peak_anchored(
          rec_input(6.167, 29.718, false, 3'400'000));
  CHECK(covered.ok());
  CHECK(covered.high_peak);
  CHECK(covered.effective_require_window_guarantee);
  CHECK(covered.recommendation.profile_name == "tight_2p5m");
  CHECK(covered.recommendation.guarantees_window_cap);
  CHECK(!covered.peak_fallback_applied);
  CHECK(covered.reason ==
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_CAP_COVERS_"
        "TIGHT_BOUND");

  // Low mean, high burst: already default, guarantee
  // requirement still switches on by name.
  const VbvPeakAnchoredRecommendation low_mean =
      recommend_vbv_profile_peak_anchored(rec_input(1.0, 4.0));
  CHECK((low_mean.ok() && low_mean.high_peak));
  CHECK(low_mean.recommendation.profile_name == "default_2m");
  CHECK(low_mean.effective_require_window_guarantee);
  CHECK(!low_mean.peak_fallback_applied);
  CHECK(low_mean.reason ==
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_ALREADY_"
        "DEFAULT");

  // Flat zero content: ratio defined as 1, default.
  const VbvPeakAnchoredRecommendation flat =
      recommend_vbv_profile_peak_anchored(rec_input(0.0, 0.0));
  CHECK((flat.ok() && !flat.high_peak));
  CHECK(flat.peak_mean_ratio == 1.0);
  CHECK(flat.recommendation.profile_name == "default_2m");

  // Cap below every bound + high peak: named refusal,
  // flags/reason still diagnosable, no lines/profile.
  const VbvPeakAnchoredRecommendation refused =
      recommend_vbv_profile_peak_anchored(
          rec_input(6.167, 29.718, false, 2'500'000));
  CHECK(!refused.ok());
  CHECK(contains(refused.error,
                 "VBV_RECOMMEND_NO_GUARANTEED_PROFILE_"
                 "UNDER_CAP:2500000"));
  CHECK(refused.high_peak);
  CHECK(refused.effective_require_window_guarantee);
  CHECK(refused.recommendation.profile_name.empty());
  CHECK(refused.lines.empty());
  CHECK(refused.reason ==
        "PEAK_MEAN_RATIO_HIGH_FORCE_GUARANTEE_"
        "NO_GUARANTEED_PROFILE");
  CHECK(contains(
      peak_anchored_capture_resolution(refused).error,
      "M9_PEAK_ANCHORED_RESOLUTION_FAILED:"));
  CHECK(contains(
      verify_peak_anchored_auto_encode(
          refused, obs(2'669'072, 44.37, 1'956'312))
          .error,
      "M9_PEAK_ANCHORED_VERIFY_FAILED:"));

  // Invalid statistics propagate verbatim.
  VbvProfileRecommendInput bad = rec_input(4.5, 6.79);
  bad.complexity.error = "VBV_COMPLEXITY_SAMPLES_EMPTY";
  const VbvPeakAnchoredRecommendation bad_r =
      recommend_vbv_profile_peak_anchored(bad);
  CHECK(!bad_r.ok());
  CHECK(contains(bad_r.error,
                 "VBV_RECOMMEND_COMPLEXITY_INVALID:"));
  CHECK(bad_r.lines.empty());
  const VbvPeakAnchoredRecommendation peak_below =
      recommend_vbv_profile_peak_anchored(rec_input(5.0, 4.0));
  CHECK(!peak_below.ok());
  CHECK(contains(peak_below.error,
                 "VBV_RECOMMEND_PEAK_BELOW_MEAN"));
}

// ---- M10 offset SVG peak annotation ----
AvOffsetSeriesViz peak_viz() {
  AvOffsetSeriesViz viz;
  viz.source_samples = 40;
  viz.target_points = 4;
  viz.source_min_ms = -18.5;
  viz.source_max_ms = 4.0;
  viz.source_mean_ms = -2.0;
  viz.source_peak_ms = -18.5;
  auto bucket = [](double t0, double t1, double mn, double mx,
                   double mean, double peak) {
    AvOffsetBucket b;
    b.t_start_s = t0;
    b.t_end_s = t1;
    b.count = 10;
    b.min_ms = mn;
    b.max_ms = mx;
    b.mean_ms = mean;
    b.peak_ms = peak;
    return b;
  };
  viz.points = {bucket(0.0, 1.0, -1.0, 2.0, 0.5, 2.0),
                bucket(1.0, 2.0, -18.5, 1.0, -6.0, -18.5),
                bucket(2.0, 3.0, -2.0, 3.0, 0.0, 3.0),
                bucket(3.0, 4.0, -1.0, 4.0, 1.0, 4.0)};
  return viz;
}

void test_m10_svg_peak_annotation() {
  const AvOffsetSeriesViz viz = peak_viz();
  AvOffsetSvgPeakAnnotatedConfig cfg;
  cfg.base.width = 960;
  cfg.base.height = 420;
  cfg.base.title = "offset peak demo";
  const AvOffsetSvgPeakAnnotated r =
      av_offset_series_svg_peak_annotated(viz, cfg);
  CHECK(r.ok());
  CHECK(!r.multitrack);
  CHECK(r.peak_bucket_index == 1);
  CHECK(r.peak_ms == -18.5);
  CHECK(r.peak_bucket_t_start_s == 1.0);
  CHECK(r.peak_bucket_t_end_s == 2.0);
  CHECK(r.peak_t_s == 1.5);
  CHECK(r.label == "peak -18.50ms @ 1.50s");
  CHECK(contains(r.svg, "id=\"peak-annotation\""));
  CHECK(contains(r.svg, "class=\"peak-annotation-ring\""));
  CHECK(contains(r.svg, "class=\"peak-annotation-leader\""));
  CHECK(contains(r.svg, "class=\"peak-annotation-label\""));
  CHECK(contains(r.svg, "peak -18.50ms @ 1.50s"));
  CHECK(contains(r.svg, "peak bucket 1.00s..2.00s peak "
                        "-18.50ms"));
  CHECK(contains(r.svg, "class=\"peak-point\""));
  CHECK(!contains(r.svg, "<script"));
  CHECK((r.svg.size() > 9 &&
        r.svg.compare(r.svg.size() - 7, 7, "</svg>\n") == 0));
  // Annotation layer is injected before the close,
  // after the base document body.
  CHECK(r.svg.find("id=\"peak-annotation\"") <
        r.svg.rfind("</svg>"));
  const AvOffsetSvgPeakAnnotated r2 =
      av_offset_series_svg_peak_annotated(viz, cfg);
  CHECK(r2.hash == r.hash);  // deterministic
  CHECK(r2.svg == r.svg);

  const fs::path path = fs::temp_directory_path() /
                        "wf_advance20_peak_annotated.svg";
  std::ofstream(path) << r.svg;
  std::printf("M10_SVG_PEAK_ANNOTATED %s bytes=%zu "
              "label=\"%s\"\n",
              path.string().c_str(), r.svg.size(),
              r.label.c_str());

  // XML escaping of the caller label prefix.
  AvOffsetSvgPeakAnnotatedConfig esc = cfg;
  esc.label_prefix = "peak <&\"'>";
  const AvOffsetSvgPeakAnnotated e =
      av_offset_series_svg_peak_annotated(viz, esc);
  CHECK(e.ok());
  CHECK(e.label == "peak <&\"'> -18.50ms @ 1.50s");
  CHECK(contains(e.svg,
                 "peak &lt;&amp;&quot;&apos;&gt; "
                 "-18.50ms @ 1.50s"));
  CHECK(!contains(e.svg, "peak <&"));

  // Illegal labels: named refusals, no partial SVG.
  for (const std::string& bad_label :
       {std::string(""), std::string("   "),
        std::string("peak\nx"), std::string(65, 'p')}) {
    AvOffsetSvgPeakAnnotatedConfig bad = cfg;
    bad.label_prefix = bad_label;
    const AvOffsetSvgPeakAnnotated refused =
        av_offset_series_svg_peak_annotated(viz, bad);
    CHECK(!refused.ok());
    CHECK(refused.svg.empty());
    CHECK(contains(refused.error, "AV_OFFSET_SVG_PEAK_"
                                  "LABEL_"));
  }
  AvOffsetSvgPeakAnnotatedConfig ctrl = cfg;
  ctrl.label_prefix = "peak\nx";
  CHECK(contains(
      av_offset_series_svg_peak_annotated(viz, ctrl).error,
      "AV_OFFSET_SVG_PEAK_LABEL_CONTROL_CHAR:4"));

  // Failed / empty source viz propagate by name.
  AvOffsetSeriesViz failed = viz;
  failed.error = "AV_SERIES_EMPTY";
  const AvOffsetSvgPeakAnnotated f =
      av_offset_series_svg_peak_annotated(failed, cfg);
  CHECK((!f.ok() && f.svg.empty()));
  CHECK(contains(f.error,
                 "AV_OFFSET_SVG_SOURCE_ERROR:AV_SERIES_"
                 "EMPTY"));
  AvOffsetSeriesViz empty;
  const AvOffsetSvgPeakAnnotated em =
      av_offset_series_svg_peak_annotated(empty, cfg);
  CHECK((!em.ok() && em.svg.empty()));
  CHECK(contains(em.error, "AV_OFFSET_SVG_EMPTY"));

  // Multi-track document keeps its tracks and gains
  // the annotation (the full-film demo path).
  AvOffsetSvgMultiTrackConfig mt;
  mt.base = cfg.base;
  mt.dissolve_spans = {{1.0, 2.0, "dissolve a->b"}};
  mt.cut_points = {{3.0, "cut c"}};
  mt.dissolve_legend = "dissolve span";
  mt.cut_legend = "hard cut";
  const AvOffsetSvgPeakAnnotated m =
      av_offset_series_svg_multitrack_peak_annotated(viz, mt);
  CHECK(m.ok());
  CHECK(m.multitrack);
  CHECK(m.dissolve_span_count == 1);
  CHECK(m.cut_point_count == 1);
  CHECK(m.peak_bucket_index == 1);
  CHECK(m.label == "peak -18.50ms @ 1.50s");
  CHECK(contains(m.svg, "id=\"dissolve-track\""));
  CHECK(contains(m.svg, "id=\"cut-track\""));
  CHECK(contains(m.svg, "id=\"multitrack-legend\""));
  CHECK(contains(m.svg, "id=\"peak-annotation\""));
  CHECK(contains(m.svg, "peak -18.50ms @ 1.50s"));
  CHECK(m.svg.find("id=\"peak-annotation\"") >
        m.svg.find("id=\"multitrack-legend\""));
  const AvOffsetSvgPeakAnnotated m2 =
      av_offset_series_svg_multitrack_peak_annotated(viz, mt);
  CHECK((m2.hash == m.hash && m2.svg == m.svg));

  // Illegal multi-track shape refuses whole, peak
  // layer never partially emitted.
  AvOffsetSvgMultiTrackConfig overlap = mt;
  overlap.dissolve_spans = {{1.0, 2.5, "a"}, {2.0, 3.0, "b"}};
  const AvOffsetSvgPeakAnnotated o =
      av_offset_series_svg_multitrack_peak_annotated(viz,
                                                     overlap);
  CHECK((!o.ok() && o.svg.empty()));
  CHECK(contains(o.error, "OVERLAPS_PREVIOUS"));
  const AvOffsetSvgPeakAnnotated bad_label =
      av_offset_series_svg_multitrack_peak_annotated(viz, mt,
                                                     "");
  CHECK((!bad_label.ok() && bad_label.svg.empty()));
  CHECK(contains(bad_label.error,
                 "AV_OFFSET_SVG_PEAK_LABEL_EMPTY"));
}

// ---- AICL keyboard navigation ----
AiclPanelRow make_row(const std::string& id,
                      const std::string& status,
                      AiclPanelStatusClass cls,
                      const std::string& detail = "",
                      const std::string& error = "") {
  AiclPanelRow r;
  r.id = id;
  r.kind = id.rfind("pkg:", 0) == 0
               ? AiclPanelRowKind::Package
               : AiclPanelRowKind::Script;
  r.title = id.substr(id.find(':') + 1);
  r.status = status;
  r.status_class = cls;
  r.detail = detail;
  r.error = error;
  r.jump = aicl_parse_error_jump(error);
  return r;
}
// 12 rows script:a..l; errors at c, h, k.
std::vector<AiclPanelRow> nav_rows() {
  std::vector<AiclPanelRow> rows;
  for (char c = 'a'; c <= 'l'; ++c) {
    const std::string id = std::string("script:") + c;
    if (c == 'c' || c == 'h' || c == 'k')
      rows.push_back(make_row(
          id, "ROLLED_BACK", AiclPanelStatusClass::Error, "v2",
          "AICL_HOT_RELOAD_ROLLED_BACK " + std::string(1, c) +
              ".aicl:12:3"));
    else
      rows.push_back(make_row(id, "LOADED",
                              AiclPanelStatusClass::Ok, "v1"));
  }
  return rows;
}

void test_aicl_keyboard_nav() {
  const std::vector<AiclPanelRow> rows = nav_rows();
  AiclWidgetKeyboardNav nav;
  CHECK(contains(nav.handle_key(AiclNavKey::ArrowDown).error,
                 "AICL_KEY_NAV_NOT_SEEDED:ArrowDown"));
  CHECK(nav.reset(rows, "script:a", "script:a", 5).ok());
  CHECK(nav.page_size() == 5);
  CHECK(nav.focused_id() == "script:a");
  CHECK(nav.selected_id() == "script:a");

  // Single steps, boundary refusal state intact.
  AiclKeyboardNavResult r =
      nav.handle_key(AiclNavKey::ArrowDown);
  CHECK(r.ok());
  CHECK(r.key == "ArrowDown");
  CHECK(r.focused_before == "script:a");
  CHECK(r.focused_after == "script:b");
  CHECK(r.focus_index == 1);
  CHECK(r.row_count == 12);
  CHECK(r.matches_full_rebuild);
  CHECK(!r.ai_policy_widened);
  CHECK(any_contains(r.events, "KEY_NAV_DOWN:script:a->"
                               "script:b"));
  CHECK(nav.handle_key(AiclNavKey::ArrowUp).ok());
  CHECK(nav.focused_id() == "script:a");
  const std::uint64_t hash_a = nav.state_hash();
  r = nav.handle_key(AiclNavKey::ArrowUp);
  CHECK(!r.ok());
  CHECK(contains(r.error, "AICL_KEY_NAV_AT_START:script:a"));
  CHECK(r.focused_after == "script:a");
  CHECK(nav.focused_id() == "script:a");
  CHECK(nav.state_hash() == hash_a);  // untouched
  CHECK(r.state_hash == hash_a);
  CHECK(!r.ai_policy_widened);

  // Page steps clamp at the ends, then refuse.
  r = nav.handle_key(AiclNavKey::PageDown);
  CHECK((r.ok() && !r.clamped));
  CHECK(nav.focused_id() == "script:f");  // a + 5
  CHECK(any_contains(r.events, "KEY_NAV_PAGE_DOWN:script:a"
                               "->script:f:clamped=false"));
  CHECK(nav.handle_key(AiclNavKey::PageDown).ok());
  CHECK(nav.focused_id() == "script:k");  // f + 5
  r = nav.handle_key(AiclNavKey::PageDown);
  CHECK((r.ok() && r.clamped));
  CHECK(nav.focused_id() == "script:l");  // clamped to end
  CHECK(any_contains(r.events, "clamped=true"));
  const std::uint64_t hash_l = nav.state_hash();
  r = nav.handle_key(AiclNavKey::PageDown);
  CHECK(!r.ok());
  CHECK(contains(r.error,
                 "AICL_KEY_NAV_PAGE_AT_END:script:l"));
  CHECK(nav.state_hash() == hash_l);
  r = nav.handle_key(AiclNavKey::ArrowDown);
  CHECK(!r.ok());
  CHECK(contains(r.error, "AICL_KEY_NAV_AT_END:script:l"));
  CHECK(nav.state_hash() == hash_l);
  CHECK(nav.handle_key(AiclNavKey::PageUp).ok());
  CHECK(nav.focused_id() == "script:g");  // l - 5
  CHECK(nav.handle_key(AiclNavKey::PageUp).ok());
  CHECK(nav.focused_id() == "script:b");  // g - 5
  r = nav.handle_key(AiclNavKey::PageUp);
  CHECK((r.ok() && r.clamped));
  CHECK(nav.focused_id() == "script:a");
  r = nav.handle_key(AiclNavKey::PageUp);
  CHECK(!r.ok());
  CHECK(contains(r.error,
                 "AICL_KEY_NAV_PAGE_AT_START:script:a"));
  // Keys never moved the selection.
  CHECK(nav.selected_id() == "script:a");

  // NextError walks c -> h -> k, then refuses without
  // wrapping, state intact.
  r = nav.handle_key(AiclNavKey::NextError);
  CHECK(r.ok());
  CHECK(nav.focused_id() == "script:c");
  CHECK(any_contains(r.events, "KEY_NAV_NEXT_ERROR:script:a"
                               "->script:c"));
  CHECK(nav.handle_key(AiclNavKey::NextError).ok());
  CHECK(nav.focused_id() == "script:h");
  CHECK(nav.handle_key(AiclNavKey::NextError).ok());
  CHECK(nav.focused_id() == "script:k");
  const std::uint64_t hash_k = nav.state_hash();
  r = nav.handle_key(AiclNavKey::NextError);
  CHECK(!r.ok());
  CHECK(contains(r.error,
                 "AICL_KEY_NAV_NO_NEXT_ERROR:after=script:k"
                 ":errors=3"));
  CHECK(nav.focused_id() == "script:k");
  CHECK(nav.state_hash() == hash_k);
  CHECK(nav.selected_id() == "script:a");
  CHECK(contains(kAiclKeyboardNavAiPolicyNote, "AiPolicy"));
  CHECK(contains(kAiclKeyboardNavAiPolicyNote,
                 "not authorized"));

  // Entry from no focus mirrors advance19.
  AiclWidgetKeyboardNav entry;
  CHECK(entry.reset(rows, "", "", 5).ok());
  r = entry.handle_key(AiclNavKey::ArrowDown);
  CHECK((r.ok() && entry.focused_id() == "script:a"));
  CHECK(any_contains(r.events, "KEY_NAV_ENTER:ArrowDown->"
                               "script:a"));
  CHECK(entry.reset(rows, "", "", 5).ok());
  CHECK(entry.handle_key(AiclNavKey::ArrowUp).ok());
  CHECK(entry.focused_id() == "script:l");
  CHECK(entry.reset(rows, "", "", 5).ok());
  CHECK(entry.handle_key(AiclNavKey::PageDown).ok());
  CHECK(entry.focused_id() == "script:a");
  CHECK(entry.reset(rows, "", "", 5).ok());
  CHECK(entry.handle_key(AiclNavKey::PageUp).ok());
  CHECK(entry.focused_id() == "script:l");
  CHECK(entry.reset(rows, "", "", 5).ok());
  CHECK(entry.handle_key(AiclNavKey::NextError).ok());
  CHECK(entry.focused_id() == "script:c");

  // Key names parse; unknown key refuses by name.
  CHECK(aicl_nav_key_from_name("ArrowDown").ok());
  CHECK(aicl_nav_key_from_name("PageUp").key ==
        AiclNavKey::PageUp);
  CHECK(aicl_nav_key_from_name("NextError").key ==
        AiclNavKey::NextError);
  CHECK(std::string(aicl_nav_key_name(AiclNavKey::PageDown)) ==
        "PageDown");
  const std::uint64_t hash_entry = entry.state_hash();
  r = entry.handle_key_name("F13");
  CHECK(!r.ok());
  CHECK(contains(r.error, "AICL_KEY_NAV_UNKNOWN_KEY:F13"));
  CHECK(entry.state_hash() == hash_entry);
  CHECK(entry.handle_key_name("ArrowDown").ok());
  CHECK(entry.focused_id() == "script:d");

  // Invalid page size refuses, previous state intact.
  const std::uint64_t hash_before_bad = entry.state_hash();
  CHECK(contains(entry.reset(rows, "", "", 0).error,
                 "AICL_KEY_NAV_PAGE_SIZE_INVALID:0"));
  CHECK(contains(entry.reset(rows, "", "", 1001).error,
                 "AICL_KEY_NAV_PAGE_SIZE_INVALID:1001"));
  CHECK(entry.focused_id() == "script:d");
  CHECK(entry.page_size() == 5);
  CHECK(entry.state_hash() == hash_before_bad);

  // Empty panel and error-free panel refusals.
  AiclWidgetKeyboardNav empty_nav;
  CHECK(empty_nav.reset({}, "", "", 5).ok());
  for (AiclNavKey key :
       {AiclNavKey::ArrowDown, AiclNavKey::PageDown,
        AiclNavKey::NextError}) {
    r = empty_nav.handle_key(key);
    CHECK(!r.ok());
    CHECK(contains(r.error, "AICL_KEY_NAV_EMPTY_PANEL:"));
    CHECK(empty_nav.focused_id().empty());
  }
  std::vector<AiclPanelRow> clean;
  for (char c = 'a'; c <= 'c'; ++c)
    clean.push_back(make_row(std::string("script:") + c,
                             "LOADED",
                             AiclPanelStatusClass::Ok, "v1"));
  AiclWidgetKeyboardNav clean_nav;
  CHECK(clean_nav.reset(clean, "", "script:a", 5).ok());
  r = clean_nav.handle_key(AiclNavKey::NextError);
  CHECK(!r.ok());
  CHECK(contains(r.error,
                 "AICL_KEY_NAV_NO_NEXT_ERROR:after=script:a"
                 ":errors=0"));
  CHECK(clean_nav.focused_id() == "script:a");

  // Diff apply: focused row removed moves focus to
  // the next survivor (advance19), and NextError then
  // reads the committed snapshot (new error row z).
  AiclPanelPollDiffer differ;
  CHECK(differ.poll(rows).ok());
  AiclWidgetKeyboardNav diff_nav;
  CHECK(diff_nav.reset(rows, "", "script:b", 5).ok());
  std::vector<AiclPanelRow> next;
  for (const AiclPanelRow& row : rows)
    if (row.id != "script:b") next.push_back(row);
  next.push_back(make_row(
      "script:z", "ROLLED_BACK", AiclPanelStatusClass::Error,
      "v2", "AICL_HOT_RELOAD_ROLLED_BACK z.aicl:3:1"));
  const AiclPanelPollDiff diff = differ.poll(next);
  CHECK(diff.ok());
  const AiclSelectionFocusResult applied =
      diff_nav.apply(diff, next);
  CHECK(applied.ok());
  CHECK(diff_nav.focused_id() == "script:c");
  CHECK(diff_nav.handle_key(AiclNavKey::NextError).ok());
  CHECK(diff_nav.focused_id() == "script:h");
  CHECK(diff_nav.handle_key(AiclNavKey::NextError).ok());
  CHECK(diff_nav.focused_id() == "script:k");
  CHECK(diff_nav.handle_key(AiclNavKey::NextError).ok());
  CHECK(diff_nav.focused_id() == "script:z");
  r = diff_nav.handle_key(AiclNavKey::NextError);
  CHECK(!r.ok());
  CHECK(contains(r.error, ":errors=4"));
}

// ---- M11 progress console snapshot sequence ----
std::vector<ImportBatchItem> make_batch(const ToyFiles& files,
                                        int n) {
  std::vector<ImportBatchItem> items;
  for (int i = 0; i < n; ++i) {
    const std::string id = "item" + std::to_string(i);
    ImportBatchItem item =
        make_item(files, id, "req_" + id, 100 - i, nullptr);
    item.input.qem_stats_sink =
        [](const LodGenerationJob&,
           const std::vector<LodLevelStats>&) {};
    items.push_back(std::move(item));
  }
  return items;
}
std::vector<std::string> toy_req_ids(int n) {
  std::vector<std::string> ids;
  for (int i = 0; i < n; ++i)
    ids.push_back("req_item" + std::to_string(i));
  return ids;
}

ImportBatchProgressReport run_toy_batch(const ToyFiles& files) {
  std::vector<ImportBatchItem> items = make_batch(files, 6);
  items[2].input.wmfproj_bytes = {0x00, 0x01, 0x02};
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = 1;  // deterministic event order
  return run_import_batch_with_progress(
      items, cfg, toy_requirements(toy_req_ids(6)));
}

void test_m11_snapshot_sequence() {
  ToyFiles files("wf_adv20_snapshot_seq");
  const ImportBatchProgressReport r = run_toy_batch(files);
  CHECK(r.ok());
  CHECK(r.stream_validation_error.empty());
  CHECK(r.formal_assets_present == 0);
  const std::int64_t total_events =
      static_cast<std::int64_t>(r.events.size());
  CHECK(total_events > 12);

  ImportBatchProgressTextConfig cfg;
  cfg.width = 100;
  cfg.expect_formal_assets_zero = true;
  const ImportBatchProgressSnapshotSequence seq =
      render_import_batch_progress_snapshot_sequence(r, cfg);
  CHECK(seq.ok());
  CHECK(seq.formal_assets_present == 0);
  // Queued block + one checkpoint per terminal flush
  // (final checkpoint deduplicates with the last one).
  CHECK(seq.snapshots.size() == 7);
  CHECK(seq.snapshot_event_counts.size() == 7);
  CHECK(seq.snapshot_event_counts.front() == 6);
  CHECK(seq.snapshot_event_counts.back() == total_events);
  for (std::size_t i = 1; i < seq.snapshot_event_counts.size();
       ++i)
    CHECK(seq.snapshot_event_counts[i] >
          seq.snapshot_event_counts[i - 1]);
  for (const std::string& snap : seq.snapshots)
    for (const std::string& line : split_lines(snap))
      CHECK(line.size() == 100);

  // First snapshot: queued block only, PARTIAL footer.
  const std::string& first = seq.snapshots.front();
  CHECK(contains(first, "QUEUED"));
  CHECK(!contains(first, "DONE"));
  CHECK(contains(first, "PARTIAL events=6/"));
  CHECK(contains(first, "TOTAL 6"));
  CHECK(contains(first, "QUEUED=6"));
  CHECK(contains(first, "formal_assets_present=0"));
  // Second snapshot: first terminal flush (item0 DONE
  // in schedule order), still PARTIAL.
  const std::string& second = seq.snapshots[1];
  CHECK(contains(second, "PARTIAL events="));
  CHECK(contains(second, "DONE=1"));
  CHECK(contains(second, "item0"));
  // Final snapshot is byte-identical to advance19.
  const ImportBatchProgressText full =
      render_import_batch_progress_text(r, cfg);
  CHECK(full.ok());
  CHECK(seq.snapshots.back() == full.text);
  CHECK(!contains(seq.snapshots.back(), "PARTIAL"));
  CHECK(contains(seq.snapshots.back(), "DONE=5"));
  CHECK(contains(seq.snapshots.back(), "FAILED=1"));
  CHECK(contains(seq.snapshots.back(),
                 "formal_assets_present=0"));

  // Prefix renderer: partial flags, full delegation.
  const ImportBatchProgressPrefixText prefix =
      render_import_batch_progress_prefix_text(r, 6, cfg);
  CHECK((prefix.ok() && prefix.partial));
  CHECK(prefix.event_count == 6);
  CHECK(prefix.total_event_count == total_events);
  CHECK(prefix.text == first);
  const ImportBatchProgressPrefixText whole =
      render_import_batch_progress_prefix_text(r, total_events,
                                              cfg);
  CHECK((whole.ok() && !whole.partial));
  CHECK(whole.text == full.text);
  CHECK(whole.hash == full.hash);

  // Deterministic: re-render and a fresh identical
  // batch (1 worker) produce the same sequence hash.
  const ImportBatchProgressSnapshotSequence seq2 =
      render_import_batch_progress_snapshot_sequence(r, cfg);
  CHECK(seq2.hash == seq.hash);
  CHECK(seq2.snapshots == seq.snapshots);
  const ImportBatchProgressReport r2 = run_toy_batch(files);
  const ImportBatchProgressSnapshotSequence seq3 =
      render_import_batch_progress_snapshot_sequence(r2, cfg);
  CHECK(seq3.ok());
  CHECK(seq3.hash == seq.hash);
  std::printf(
      "M11_SNAPSHOT_SEQUENCE snapshots=%zu events=%lld "
      "formal_assets_present=0\n",
      seq.snapshots.size(),
      static_cast<long long>(total_events));
  std::printf("M11_FINAL_SNAPSHOT_BEGIN\n%s"
              "M11_FINAL_SNAPSHOT_END\n",
              seq.snapshots.back().c_str());
}

void test_m11_snapshot_refusals() {
  ToyFiles files("wf_adv20_snapshot_refusals");
  const ImportBatchProgressReport r = run_toy_batch(files);
  ImportBatchProgressTextConfig cfg;
  cfg.width = 100;
  cfg.expect_formal_assets_zero = true;
  const std::int64_t total_events =
      static_cast<std::int64_t>(r.events.size());

  for (std::int64_t bad_count :
       {std::int64_t{0}, std::int64_t{-1}, total_events + 1}) {
    const ImportBatchProgressPrefixText refused =
        render_import_batch_progress_prefix_text(r, bad_count,
                                                 cfg);
    CHECK(!refused.ok());
    CHECK(refused.text.empty());
    CHECK(contains(refused.error,
                   "IMPORT_BATCH_PREFIX_EVENT_COUNT_"
                   "INVALID:"));
  }
  ImportBatchProgressTextConfig bad_width = cfg;
  bad_width.width = 63;
  const ImportBatchProgressPrefixText width_refused =
      render_import_batch_progress_prefix_text(r, 6, bad_width);
  CHECK((!width_refused.ok() && width_refused.text.empty()));
  CHECK(contains(width_refused.error,
                 "IMPORT_BATCH_TEXT_WIDTH_INVALID:63"));

  ImportBatchProgressReport formal = r;
  formal.formal_assets_present = 2;
  const ImportBatchProgressPrefixText formal_refused =
      render_import_batch_progress_prefix_text(formal, 6, cfg);
  CHECK((!formal_refused.ok() && formal_refused.text.empty()));
  CHECK(contains(formal_refused.error,
                 "IMPORT_BATCH_TEXT_FORMAL_ASSETS_"
                 "PRESENT:2:expected=0"));
  const ImportBatchProgressSnapshotSequence formal_seq =
      render_import_batch_progress_snapshot_sequence(formal,
                                                     cfg);
  CHECK(!formal_seq.ok());
  CHECK(formal_seq.snapshots.empty());

  // Invalid stream (missing terminal): the sequence
  // refuses whole, no partial sequence emitted.
  ImportBatchProgressReport invalid = r;
  invalid.events.pop_back();
  const ImportBatchProgressSnapshotSequence invalid_seq =
      render_import_batch_progress_snapshot_sequence(invalid,
                                                     cfg);
  CHECK(!invalid_seq.ok());
  CHECK(invalid_seq.snapshots.empty());
  CHECK(invalid_seq.snapshot_event_counts.empty());
  CHECK(contains(invalid_seq.error,
                 "IMPORT_BATCH_TEXT_STREAM_INVALID:"));
  // ...while a labelled PARTIAL prefix of the same
  // stream still renders (console mid-run shape).
  const ImportBatchProgressPrefixText partial =
      render_import_batch_progress_prefix_text(invalid, 6, cfg);
  CHECK((partial.ok() && partial.partial));
  CHECK(contains(partial.text, "PARTIAL events=6/"));

  // Hand-built prefix shape violations refuse by name.
  ImportBatchProgressReport hand;
  auto ev = [](std::int64_t seq, const std::string& id,
               ImportBatchProgressKind kind) {
    ImportBatchProgressEvent e;
    e.sequence = seq;
    e.item_id = id;
    e.kind = kind;
    e.total = 2;
    e.completed =
        import_batch_progress_is_terminal(kind) ? 1 : -1;
    e.fraction =
        import_batch_progress_is_terminal(kind) ? 0.5 : -1.0;
    e.detail = "priority=1";
    return e;
  };
  hand.events = {ev(1, "a", ImportBatchProgressKind::Queued),
                 ev(1, "b", ImportBatchProgressKind::Queued),
                 ev(3, "a", ImportBatchProgressKind::Done)};
  hand.formal_assets_present = 0;
  const ImportBatchProgressPrefixText seq_refused =
      render_import_batch_progress_prefix_text(hand, 2, cfg);
  CHECK((!seq_refused.ok() && seq_refused.text.empty()));
  CHECK(contains(seq_refused.error,
                 "IMPORT_BATCH_PREFIX_EVENT_INVALID:1:"
                 "SEQUENCE_NOT_RISING"));
  hand.events[1].sequence = 2;
  hand.events[1].item_id.clear();
  CHECK(contains(
      render_import_batch_progress_prefix_text(hand, 2, cfg)
          .error,
      "IMPORT_BATCH_PREFIX_EVENT_INVALID:1:ITEM_ID_EMPTY"));
  hand.events[1].item_id = "b";
  hand.events[1].kind =
      static_cast<ImportBatchProgressKind>(99);
  CHECK(contains(
      render_import_batch_progress_prefix_text(hand, 2, cfg)
          .error,
      "IMPORT_BATCH_PREFIX_EVENT_INVALID:1:KIND_INVALID"));

  // Empty report refuses both entry points.
  const ImportBatchProgressSnapshotSequence empty_seq =
      render_import_batch_progress_snapshot_sequence(
          ImportBatchProgressReport{}, cfg);
  CHECK((!empty_seq.ok() && empty_seq.snapshots.empty()));
  CHECK(contains(empty_seq.error,
                 "IMPORT_BATCH_TEXT_NO_EVENTS"));
  CHECK(contains(
      render_import_batch_progress_prefix_text(
          ImportBatchProgressReport{}, 1, cfg)
          .error,
      "IMPORT_BATCH_TEXT_NO_EVENTS"));
}

}  // namespace

int main() {
  test_m9_peak_anchor_v17_fallback_held();
  test_m9_peak_anchor_low_peak_and_edges();
  test_m10_svg_peak_annotation();
  test_aicl_keyboard_nav();
  test_m11_snapshot_sequence();
  test_m11_snapshot_refusals();
  std::printf("advance20 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE20_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
