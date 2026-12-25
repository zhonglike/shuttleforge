// M8-M11 advance eighteenth-cut tests (2026-12-26):
// M9 capture-chain auto profile mode (advance17
// recommender wired through resolve_capture_profile_
// mode, named selection log with reason/profile/bound/
// guarantees, default unchanged, unknown mode and
// missing-complexity named refusals), M10 multi-track
// offset SVG (dissolve-span band + cut-point marker
// layers over the advance16 document, legend, XML
// escaping, empty/illegal named refusals with no
// partial document, determinism), AICL widget-tree
// incremental update from advance13 panel diffs
// (named add/remove/change ops, hash-identical to full
// rebuild, stale/untracked-field named refusals, state
// intact on refusal), M11 batch progress event stream
// (QUEUED/STARTED/PROGRESS/DONE/FAILED/CANCELLED/
// TIMEOUT named events, deterministic schedule-order
// terminal summary under concurrency, failure
// isolation, throwing-callback isolation, stream
// validator, toy formal_assets_present == 0).
// Self-contained main (single TU, no Catch) so the
// same file also runs under ThreadSanitizer. CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance18.cpp -pthread -o /tmp/t18
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance18.h"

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

// ---- toy import fixtures (same shape as advance15) ----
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

// ---- M9 capture-chain auto profile mode ----
CaptureProfileModeInput auto_input(double mean,
                                   double peak) {
  CaptureProfileModeInput in;
  in.mode = "auto";
  in.has_complexity = true;
  in.complexity.mean = mean;
  in.complexity.peak = peak;
  in.complexity.frame_pairs = 239;
  return in;
}

void test_m9_default_and_explicit_unchanged() {
  CaptureProfileModeInput in;  // mode "" = default
  const CaptureProfileModeResult def =
      resolve_capture_profile_mode(in);
  CHECK(def.ok());
  CHECK(def.mode_effective == "default");
  CHECK(def.profile_name == "default_2m");
  CHECK(def.entry.profile.bitrate_bps == 2'000'000);
  CHECK(def.entry.profile.maxrate_bps == 2'400'000);
  CHECK(def.entry.profile.bufsize_bits == 600'000);
  CHECK(def.window_bound_bps == 3'000'000);
  CHECK(def.guarantees_window_cap);
  CHECK(!def.has_recommendation);
  CHECK(any_contains(def.log_lines,
                     "M9_PROFILE_SELECTED mode=default "
                     "profile=default_2m "
                     "reason=default_unchanged"));
  CHECK(any_contains(def.log_lines,
                     "guarantees_window_cap=true"));

  in.mode = "tight_2p5m";
  const CaptureProfileModeResult tight =
      resolve_capture_profile_mode(in);
  CHECK(tight.ok());
  CHECK(tight.mode_effective == "explicit");
  CHECK(tight.profile_name == "tight_2p5m");
  CHECK(tight.window_bound_bps == 3'360'000);
  CHECK(!tight.guarantees_window_cap);
  CHECK(any_contains(tight.log_lines,
                     "M9_PROFILE_WINDOW_NOT_GUARANTEED"));
  CHECK(any_contains(tight.log_lines,
                     "guarantees_window_cap=false"));

  in.mode = "default_2m";
  const CaptureProfileModeResult expl =
      resolve_capture_profile_mode(in);
  CHECK((expl.ok() && expl.profile_name == "default_2m"));
  CHECK(expl.hash != def.hash);  // mode in hash
  const CaptureProfileModeResult expl2 =
      resolve_capture_profile_mode(in);
  CHECK(expl2.hash == expl.hash);  // deterministic
}

void test_m9_auto_selects_with_named_log() {
  const CaptureProfileModeResult low =
      resolve_capture_profile_mode(auto_input(1.0, 1.2));
  CHECK(low.ok());
  CHECK(low.mode_effective == "auto");
  CHECK(low.profile_name == "default_2m");
  CHECK(low.guarantees_window_cap);
  CHECK(low.has_recommendation);
  CHECK(any_contains(low.log_lines,
                     "M9_PROFILE_AUTO_SELECTED mode=auto "
                     "profile=default_2m "
                     "reason=complexity_band=LOW_MEASURED"));
  CHECK(any_contains(low.log_lines, "complexity_mean=1.0000"));
  CHECK(any_contains(low.log_lines,
                     "expected_psnr_anchor_db=43.41"));
  CHECK(any_contains(low.log_lines, "M9_PROFILE_AUTO_BASIS"));
  CHECK(any_contains(low.log_lines,
                     "M9_PROFILE_AUTO_GUARANTEE"));
  CHECK(any_contains(low.log_lines,
                     "guarantees_window_cap=true"));

  const CaptureProfileModeResult high =
      resolve_capture_profile_mode(auto_input(4.5, 6.79));
  CHECK(high.ok());
  CHECK(high.profile_name == "tight_2p5m");
  CHECK(high.window_bound_bps == 3'360'000);
  CHECK(high.window_cap_bps == 3'000'000);
  CHECK(!high.guarantees_window_cap);
  CHECK(any_contains(high.log_lines,
                     "reason=complexity_band=HIGH_MEASURED"));
  CHECK(any_contains(high.log_lines,
                     "guarantees_window_cap=false"));
  CHECK(any_contains(high.log_lines, "NOT guaranteed"));
  CHECK(any_contains(high.log_lines, "2830000"));

  // Guarantee required: tight is not eligible under a
  // 3.0M cap, recommender falls back to default_2m.
  CaptureProfileModeInput req = auto_input(4.5, 6.79);
  req.require_window_guarantee = true;
  const CaptureProfileModeResult guaranteed =
      resolve_capture_profile_mode(req);
  CHECK(guaranteed.ok());
  CHECK(guaranteed.profile_name == "default_2m");
  CHECK(guaranteed.guarantees_window_cap);
  CHECK(any_contains(guaranteed.log_lines,
                     "require_window_guarantee=true"));

  // Cap covering the tight bound restores guarantee.
  CaptureProfileModeInput wide = auto_input(4.5, 6.79);
  wide.window_cap_bps = 3'400'000;
  wide.require_window_guarantee = true;
  const CaptureProfileModeResult wide_r =
      resolve_capture_profile_mode(wide);
  CHECK(wide_r.ok());
  CHECK(wide_r.profile_name == "tight_2p5m");
  CHECK(wide_r.guarantees_window_cap);
}

void test_m9_auto_named_refusals() {
  CaptureProfileModeInput in;
  in.mode = "bogus";
  const CaptureProfileModeResult unknown =
      resolve_capture_profile_mode(in);
  CHECK(!unknown.ok());
  CHECK(contains(unknown.error,
                 "M9_PROFILE_UNKNOWN:bogus:known="
                 "default_2m,tight_2p5m,auto"));
  CHECK(unknown.log_lines.empty());
  CHECK(unknown.profile_name.empty());

  in.mode = "auto";  // no complexity supplied
  const CaptureProfileModeResult missing =
      resolve_capture_profile_mode(in);
  CHECK(!missing.ok());
  CHECK(contains(missing.error,
                 "M9_PROFILE_AUTO_COMPLEXITY_MISSING"));
  CHECK(missing.profile_name.empty());  // no fallback

  CaptureProfileModeInput bad = auto_input(5.0, 4.0);
  const CaptureProfileModeResult bad_stats =
      resolve_capture_profile_mode(bad);
  CHECK(!bad_stats.ok());
  CHECK(contains(bad_stats.error,
                 "M9_PROFILE_AUTO_RECOMMEND_FAILED:"));
  CHECK(contains(bad_stats.error,
                 "VBV_RECOMMEND_PEAK_BELOW_MEAN"));

  CaptureProfileModeInput cap = auto_input(1.0, 1.2);
  cap.window_cap_bps = 0;
  const CaptureProfileModeResult bad_cap =
      resolve_capture_profile_mode(cap);
  CHECK(!bad_cap.ok());
  CHECK(contains(bad_cap.error, "M9_PROFILE_CAP_INVALID:0"));

  // Guarantee required under a cap below every bound.
  CaptureProfileModeInput tiny = auto_input(4.5, 6.79);
  tiny.window_cap_bps = 2'500'000;
  tiny.require_window_guarantee = true;
  const CaptureProfileModeResult tiny_r =
      resolve_capture_profile_mode(tiny);
  CHECK(!tiny_r.ok());
  CHECK(contains(tiny_r.error,
                 "VBV_RECOMMEND_NO_GUARANTEED_PROFILE_"
                 "UNDER_CAP"));
}

// ---- M10 multi-track SVG ----
AvOffsetSeriesViz make_viz() {
  std::vector<AvOffsetSample> samples;
  for (int i = 0; i <= 100; ++i) {
    AvOffsetSample s;
    s.t_s = i * 0.1;
    s.offset_ms = 8.0 * std::sin(i * 0.35);
    s.dissolving = (s.t_s >= 2.0 && s.t_s < 3.5) ||
                   (s.t_s >= 6.0 && s.t_s < 7.0);
    samples.push_back(s);
  }
  return downsample_av_offset_series(samples, 50);
}

void test_m10_multitrack_svg() {
  const AvOffsetSeriesViz viz = make_viz();
  CHECK(viz.ok());
  const AvDissolveSpansResult spans =
      dissolve_spans_from_viz(viz);
  CHECK(spans.ok());
  CHECK(spans.spans.size() == 2);
  CHECK(spans.spans[0].label == "dissolve 1");
  CHECK(spans.spans[0].t_start_s < 2.2);
  CHECK(spans.spans[0].t_end_s > 3.3);
  const std::vector<AvCutPoint> cuts =
      cut_points_from_dissolve_spans(spans.spans);
  CHECK(cuts.size() == 4);
  CHECK(contains(cuts[0].label, "start"));
  CHECK(contains(cuts[1].label, "end"));

  AvOffsetSvgMultiTrackConfig cfg;
  cfg.base.title = "offset <multi> & \"track\"";
  cfg.dissolve_spans = spans.spans;
  cfg.cut_points = cuts;
  const AvOffsetSvgMultiTrack r =
      av_offset_series_svg_multitrack(viz, cfg);
  CHECK(r.ok());
  CHECK(r.dissolve_span_count == 2);
  CHECK(r.cut_point_count == 4);
  CHECK(r.clipped_span_count == 0);
  CHECK(contains(r.svg, "id=\"dissolve-track\""));
  CHECK(contains(r.svg, "id=\"cut-track\""));
  CHECK(contains(r.svg, "id=\"multitrack-legend\""));
  CHECK(contains(r.svg, "class=\"dissolve-span\""));
  CHECK(contains(r.svg, "class=\"dissolve-label\""));
  CHECK(contains(r.svg, "class=\"cut-point\""));
  CHECK(contains(r.svg, "class=\"cut-marker\""));
  CHECK(contains(r.svg, "class=\"cut-label\""));
  CHECK(contains(r.svg, "id=\"mean-line\""));  // base kept
  CHECK(contains(r.svg, "&lt;multi&gt; &amp;"));
  CHECK(!contains(r.svg, "<multi>"));
  CHECK((r.svg.size() > 9 &&
        r.svg.compare(r.svg.size() - 7, 7, "</svg>\n") ==
            0));
  const AvOffsetSvgMultiTrack r2 =
      av_offset_series_svg_multitrack(viz, cfg);
  CHECK(r2.hash == r.hash);  // deterministic
  CHECK(r2.svg == r.svg);

  // Write one document for external XML parse evidence.
  const fs::path path = fs::temp_directory_path() /
                        "wf_advance18_multitrack.svg";
  std::ofstream(path) << r.svg;
  std::printf("M10_MULTITRACK_SVG %s bytes=%zu\n",
              path.string().c_str(), r.svg.size());

  // Evil labels are escaped, never raw markup.
  AvOffsetSvgMultiTrackConfig evil = cfg;
  evil.dissolve_spans[0].label = "<script>alert(1)</script>";
  evil.cut_points[0].label = "a & b <c> \"d\" 'e'";
  evil.dissolve_legend = "<dissolve>";
  const AvOffsetSvgMultiTrack er =
      av_offset_series_svg_multitrack(viz, evil);
  CHECK(er.ok());
  CHECK(!contains(er.svg, "<script>"));
  CHECK(contains(er.svg, "&lt;script&gt;"));
  CHECK(contains(er.svg, "a &amp; b &lt;c&gt;"));
  CHECK(contains(er.svg, "&lt;dissolve&gt;"));

  // Single-track documents are allowed.
  AvOffsetSvgMultiTrackConfig only_cuts;
  only_cuts.cut_points = cuts;
  CHECK(av_offset_series_svg_multitrack(viz, only_cuts)
            .ok());
  AvOffsetSvgMultiTrackConfig only_spans;
  only_spans.dissolve_spans = spans.spans;
  CHECK(av_offset_series_svg_multitrack(viz, only_spans)
            .ok());

  // Partially outside span clips and is counted.
  AvOffsetSvgMultiTrackConfig clip;
  clip.dissolve_spans = {{-1.0, 1.0, "head"}};
  const AvOffsetSvgMultiTrack cr =
      av_offset_series_svg_multitrack(viz, clip);
  CHECK(cr.ok());
  CHECK(cr.clipped_span_count == 1);
}

void test_m10_multitrack_refusals() {
  const AvOffsetSeriesViz viz = make_viz();
  auto expect_refusal =
      [&](const AvOffsetSvgMultiTrackConfig& cfg,
          const char* needle) {
        const AvOffsetSvgMultiTrack r =
            av_offset_series_svg_multitrack(viz, cfg);
        CHECK(!r.ok());
        CHECK(r.svg.empty());  // no partial document
        CHECK(contains(r.error, needle));
      };
  expect_refusal(AvOffsetSvgMultiTrackConfig{},
                 "AV_OFFSET_SVG_MULTITRACK_EMPTY_TRACKS");
  AvOffsetSvgMultiTrackConfig cfg;
  cfg.dissolve_spans = {{3.0, 2.0, "backwards"}};
  expect_refusal(cfg, "NOT_POSITIVE_WIDTH");
  cfg.dissolve_spans = {{1.0, 3.0, "a"}, {2.0, 4.0, "b"}};
  expect_refusal(cfg, "OVERLAPS_PREVIOUS");
  cfg.dissolve_spans = {{5.0, 6.0, "a"}, {1.0, 2.0, "b"}};
  expect_refusal(cfg, "NOT_SORTED");
  cfg.dissolve_spans = {
      {std::numeric_limits<double>::quiet_NaN(), 2.0, "x"}};
  expect_refusal(cfg, "NONFINITE");
  cfg.dissolve_spans = {{20.0, 21.0, "far"}};
  expect_refusal(cfg,
                 "AV_OFFSET_SVG_DISSOLVE_SPAN_OUTSIDE_"
                 "DOMAIN:0");
  cfg.dissolve_spans.clear();
  cfg.cut_points = {{2.0, "a"}, {2.0, "b"}};
  expect_refusal(cfg, "DUPLICATE");
  cfg.cut_points = {{5.0, "a"}, {2.0, "b"}};
  expect_refusal(cfg, "NOT_SORTED");
  cfg.cut_points = {{99.0, "far"}};
  expect_refusal(cfg,
                 "AV_OFFSET_SVG_CUT_POINT_OUTSIDE_DOMAIN:0");
  cfg.cut_points = {
      {std::numeric_limits<double>::infinity(), "inf"}};
  expect_refusal(cfg, "NONFINITE");

  // Failed / empty source viz propagates by name.
  AvOffsetSeriesViz failed;
  failed.error = "AV_SERIES_EMPTY";
  AvOffsetSvgMultiTrackConfig ok_cfg;
  ok_cfg.cut_points = {{1.0, "cut"}};
  const AvOffsetSvgMultiTrack fr =
      av_offset_series_svg_multitrack(failed, ok_cfg);
  CHECK((!fr.ok() && fr.svg.empty()));
  CHECK(contains(fr.error, "AV_OFFSET_SVG_SOURCE_ERROR"));
  const AvDissolveSpansResult bad_spans =
      dissolve_spans_from_viz(failed);
  CHECK(!bad_spans.ok());
  CHECK(contains(bad_spans.error,
                 "AV_DISSOLVE_SPANS_SOURCE_ERROR"));

  AvOffsetSeriesViz corrupt = viz;
  corrupt.points[0].dissolving_count =
      corrupt.points[0].count + 1;
  const AvDissolveSpansResult cs =
      dissolve_spans_from_viz(corrupt);
  CHECK(!cs.ok());
  CHECK(contains(cs.error, "DISSOLVING_COUNT"));
  CHECK(cs.spans.empty());
}

// ---- AICL widget-tree incremental update ----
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

void test_aicl_incremental_apply() {
  const std::vector<AiclPanelRow> initial = {
      make_row("pkg:core", "ALL_LOADED",
               AiclPanelStatusClass::Ok, "loaded=2/2"),
      make_row("script:hud", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
      make_row("script:ai", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
  };
  AiclPanelPollDiffer differ;
  const AiclPanelPollDiff first = differ.poll(initial);
  CHECK((first.ok() && first.added.size() == 3));

  AiclWidgetTreeIncremental inc;
  const AiclWidgetIncrementalResult seeded =
      inc.reset(initial, "script:hud");
  CHECK(seeded.ok());
  CHECK(seeded.matches_full_rebuild);
  CHECK(any_contains(seeded.ops, "RESET rows=3"));
  CHECK(inc.tracked_rows() == 3);

  // hud breaks (status/class/detail/error/jump), ai
  // removed, net added, core unchanged; selection
  // moves to the new row.
  const std::vector<AiclPanelRow> next = {
      initial[0],
      make_row("script:hud", "ROLLED_BACK",
               AiclPanelStatusClass::Error, "v2",
               "AICL_HOT_RELOAD_ROLLED_BACK hud.aicl:12:3"),
      make_row("script:net", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
  };
  const AiclPanelPollDiff diff = differ.poll(next);
  CHECK(diff.ok());
  CHECK((diff.added.size() == 1 && diff.removed.size() == 1));
  CHECK((diff.changed.size() == 1 && diff.unchanged == 1));
  const AiclWidgetIncrementalResult applied =
      inc.apply(diff, next, "script:net");
  CHECK(applied.ok());
  CHECK(applied.matches_full_rebuild);
  CHECK((applied.added == 1 && applied.removed == 1));
  CHECK((applied.changed == 1 && applied.unchanged == 1));
  CHECK(any_contains(applied.ops, "ADD row:script:net"));
  CHECK(any_contains(applied.ops, "REMOVE row:script:ai"));
  CHECK(any_contains(applied.ops,
                     "CHANGE row:script:hud fields="));
  CHECK(any_contains(applied.ops, "status"));
  CHECK(any_contains(applied.ops, "SELECT script:net"));
  const AiclWidgetTree full =
      bind_aicl_panel_widgets(next, "script:net", &diff);
  CHECK(applied.tree.hash == full.hash);
  CHECK(applied.full_rebuild_hash == full.hash);
  const AiclWidgetNode* hud =
      find_aicl_widget(applied.tree.root, "row:script:hud");
  CHECK((hud != nullptr && hud->change_marker == "*"));
  CHECK((hud != nullptr &&
        hud->color == AiclWidgetColorLevel::Error));
  const AiclWidgetNode* jump = find_aicl_widget(
      applied.tree.root, "row:script:hud:jump");
  CHECK((jump != nullptr && jump->jump_line == 12));
  CHECK((jump != nullptr && jump->jump_column == 3));
  const AiclWidgetNode* net =
      find_aicl_widget(applied.tree.root, "row:script:net");
  CHECK((net != nullptr && net->change_marker == "+"));
  CHECK((net != nullptr && net->selected));
  const AiclWidgetNode* ghost =
      find_aicl_widget(applied.tree.root, "row:script:ai");
  CHECK((ghost != nullptr && ghost->change_marker == "-"));
  CHECK((ghost != nullptr && !ghost->enabled));
  CHECK(inc.last_sequence() == diff.sequence);
  CHECK(inc.tracked_rows() == 3);

  // Second poll: hud fixed, everything else unchanged.
  std::vector<AiclPanelRow> fixed = next;
  fixed[1] = make_row("script:hud", "LOADED",
                      AiclPanelStatusClass::Ok, "v3");
  const AiclPanelPollDiff diff2 = differ.poll(fixed);
  const AiclWidgetIncrementalResult applied2 =
      inc.apply(diff2, fixed, "script:net");
  CHECK((applied2.ok() && applied2.matches_full_rebuild));
  CHECK((applied2.changed == 1 && applied2.added == 0));
  CHECK(applied2.tree.hash ==
        bind_aicl_panel_widgets(fixed, "script:net", &diff2)
            .hash);
  const AiclWidgetNode* hud2 =
      find_aicl_widget(applied2.tree.root, "row:script:hud");
  CHECK((hud2 != nullptr &&
        hud2->color == AiclWidgetColorLevel::Ok));

  // Reorder-only poll: empty diff, new order, still
  // hash-identical to full rebuild.
  const std::vector<AiclPanelRow> reordered = {fixed[2],
                                               fixed[0],
                                               fixed[1]};
  const AiclPanelPollDiff diff3 = differ.poll(reordered);
  CHECK(diff3.empty());
  const AiclWidgetIncrementalResult applied3 =
      inc.apply(diff3, reordered, "");
  CHECK((applied3.ok() && applied3.matches_full_rebuild));
  CHECK(any_contains(applied3.ops, "SELECT none"));

  // Empty panel seed, then first row arrives.
  AiclPanelPollDiffer differ2;
  CHECK(differ2.poll({}).ok());
  AiclWidgetTreeIncremental inc2;
  CHECK(inc2.reset({}).ok());
  CHECK(inc2.tree().empty);
  const std::vector<AiclPanelRow> one = {initial[0]};
  const AiclPanelPollDiff d = differ2.poll(one);
  const AiclWidgetIncrementalResult a = inc2.apply(d, one);
  CHECK((a.ok() && a.matches_full_rebuild && a.added == 1));
  CHECK(!a.tree.empty);
}

void test_aicl_incremental_refusals() {
  const std::vector<AiclPanelRow> initial = {
      make_row("script:hud", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
      make_row("script:ai", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
  };
  AiclWidgetTreeIncremental unseeded;
  AiclPanelPollDiff empty_diff;
  empty_diff.sequence = 1;
  const AiclWidgetIncrementalResult no_seed =
      unseeded.apply(empty_diff, initial);
  CHECK(!no_seed.ok());
  CHECK(contains(no_seed.error,
                 "AICL_WIDGET_INCREMENTAL_NOT_SEEDED"));

  AiclPanelPollDiffer differ;
  CHECK(differ.poll(initial).ok());
  AiclWidgetTreeIncremental inc;
  CHECK(inc.reset(initial).ok());
  const std::uint64_t seed_hash = inc.tree().hash;

  std::vector<AiclPanelRow> next = initial;
  next[0].status = "ROLLED_BACK";
  next[0].status_class = AiclPanelStatusClass::Error;
  const AiclPanelPollDiff diff = differ.poll(next);
  CHECK(inc.apply(diff, next).ok());
  // Same diff again: stale sequence, state intact.
  const AiclWidgetIncrementalResult stale =
      inc.apply(diff, next);
  CHECK(!stale.ok());
  CHECK(contains(stale.error,
                 "AICL_WIDGET_INCREMENTAL_STALE_DIFF"));
  CHECK(inc.tree().hash != seed_hash);
  CHECK(inc.last_sequence() == diff.sequence);

  // Title change the differ does not track: next
  // snapshot disagrees with diff-applied store.
  std::vector<AiclPanelRow> retitled = next;
  retitled[1].title = "renamed";
  const AiclPanelPollDiff diff2 = differ.poll(retitled);
  CHECK(diff2.empty());  // differ cannot see title
  const AiclWidgetIncrementalResult untracked =
      inc.apply(diff2, retitled);
  CHECK(!untracked.ok());
  CHECK(contains(untracked.error,
                 "AICL_WIDGET_INCREMENTAL_UNTRACKED_FIELD:"
                 "title:script:ai"));
  CHECK(inc.last_sequence() == diff.sequence);

  // Handcrafted diff removing an unknown row.
  AiclPanelPollDiff bogus;
  bogus.sequence = diff.sequence + 10;
  bogus.removed = {"script:ghost"};
  bogus.unchanged = 2;
  const AiclWidgetIncrementalResult bogus_r =
      inc.apply(bogus, next);
  CHECK(!bogus_r.ok());
  CHECK(contains(bogus_r.error,
                 "AICL_WIDGET_INCREMENTAL_REMOVE_UNKNOWN:"
                 "script:ghost"));

  // Unchanged count lying about the store.
  AiclPanelPollDiff lying;
  lying.sequence = diff.sequence + 11;
  lying.unchanged = 99;
  const AiclWidgetIncrementalResult lying_r =
      inc.apply(lying, next);
  CHECK(!lying_r.ok());
  CHECK(contains(lying_r.error,
                 "AICL_WIDGET_INCREMENTAL_UNCHANGED_"
                 "MISMATCH"));

  // Failed diff and unknown selection refuse by name,
  // state intact.
  AiclPanelPollDiff failed;
  failed.error = "AICL_PANEL_DIFF_DUPLICATE_ROW:x";
  failed.sequence = diff.sequence + 12;
  CHECK(contains(inc.apply(failed, next).error,
                 "AICL_WIDGET_INCREMENTAL_DIFF_ERROR"));
  AiclPanelPollDiff noop;
  noop.sequence = diff.sequence + 13;
  noop.unchanged = 2;
  const AiclWidgetIncrementalResult bad_sel =
      inc.apply(noop, next, "script:nope");
  CHECK(!bad_sel.ok());
  CHECK(contains(bad_sel.error,
                 "AICL_WIDGET_UNKNOWN_SELECTION"));
  CHECK(inc.last_sequence() == diff.sequence);
  CHECK(inc.tracked_rows() == 2);
}

// ---- M11 batch progress event stream ----
std::vector<ImportBatchItem> make_batch(
    const ToyFiles& files, int n) {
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
std::int64_t kind_count(const ImportBatchProgressReport& r,
                        const char* kind) {
  const auto it = r.event_kind_counts.find(kind);
  return it == r.event_kind_counts.end() ? 0 : it->second;
}

void test_m11_progress_stream_normal() {
  ToyFiles files("wf_adv18_progress");
  std::vector<ImportBatchItem> items = make_batch(files, 6);
  // item2 fails in isolation (corrupt wmfproj bytes).
  items[2].input.wmfproj_bytes = {0x00, 0x01, 0x02};
  std::vector<ImportBatchProgressEvent> seen;
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = 4;
  cfg.on_event = [&seen](const ImportBatchProgressEvent& e) {
    seen.push_back(e);
  };
  const ImportBatchProgressReport r =
      run_import_batch_with_progress(
          items, cfg, toy_requirements(toy_req_ids(6)));
  CHECK(r.ok());
  CHECK(r.stream_validation_error.empty());
  CHECK(r.formal_assets_present == 0);
  CHECK(r.batch.formal_assets_present == 0);
  CHECK((r.batch.succeeded == 5 && r.batch.failed == 1));
  CHECK(kind_count(r, "QUEUED") == 6);
  CHECK(kind_count(r, "STARTED") == 6);
  CHECK(kind_count(r, "PROGRESS") >= 6);
  CHECK(kind_count(r, "DONE") == 5);
  CHECK(kind_count(r, "FAILED") == 1);
  CHECK(kind_count(r, "CANCELLED") == 0);
  // Callback saw every event, in sequence order.
  CHECK(seen.size() == r.events.size());
  for (std::size_t i = 0; i < seen.size(); ++i) {
    CHECK(seen[i].sequence ==
          static_cast<std::int64_t>(i) + 1);
    CHECK(seen[i].item_id == r.events[i].item_id);
    CHECK(seen[i].kind == r.events[i].kind);
  }
  // QUEUED first, in schedule order (priority desc).
  for (int i = 0; i < 6; ++i) {
    CHECK(r.events[static_cast<std::size_t>(i)].kind ==
          ImportBatchProgressKind::Queued);
    CHECK(r.events[static_cast<std::size_t>(i)].item_id ==
          "item" + std::to_string(i));
  }
  // Terminal summary in schedule order, failure named.
  CHECK(r.terminal_by_item.size() == 6);
  CHECK(r.terminal_by_item[0].second == "DONE");
  CHECK(r.terminal_by_item[2].first == "item2");
  CHECK(r.terminal_by_item[2].second == "FAILED");
  for (const ImportBatchProgressEvent& e : r.events) {
    if (import_batch_progress_is_terminal(e.kind)) {
      CHECK(e.total == 6);
      CHECK((e.completed >= 1 && e.completed <= 6));
      CHECK((e.fraction > 0.0 && e.fraction <= 1.0));
      if (e.item_id == "item2") CHECK(!e.detail.empty());
      if (e.kind == ImportBatchProgressKind::Done)
        CHECK(e.detail == "ok");
    } else {
      CHECK((e.completed == -1 && e.fraction == -1.0));
    }
  }
  // Deterministic summary: workers=1 same hash/terminals.
  ImportBatchProgressConfig one;
  one.batch.workers = 1;
  const ImportBatchProgressReport r1 =
      run_import_batch_with_progress(
          items, one, toy_requirements(toy_req_ids(6)));
  CHECK((r1.ok() && r1.stream_validation_error.empty()));
  CHECK(r1.summary_hash == r.summary_hash);
  CHECK(r1.terminal_by_item == r.terminal_by_item);
  CHECK(r1.event_kind_counts == r.event_kind_counts);
  CHECK(r.summary_hash != 0);
}

void test_m11_progress_cancel_and_timeout() {
  ToyFiles files("wf_adv18_cancel");
  const std::vector<ImportBatchItem> items =
      make_batch(files, 5);
  // Pre-cancelled: QUEUED -> CANCELLED, never STARTED.
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = 3;
  cfg.batch.cancel_token.cancel();
  const ImportBatchProgressReport r =
      run_import_batch_with_progress(
          items, cfg, toy_requirements(toy_req_ids(5)));
  CHECK(r.ok());
  CHECK(r.stream_validation_error.empty());
  CHECK(kind_count(r, "QUEUED") == 5);
  CHECK(kind_count(r, "STARTED") == 0);
  CHECK(kind_count(r, "PROGRESS") == 0);
  CHECK(kind_count(r, "CANCELLED") == 5);
  CHECK((r.batch.cancelled == 5 && r.batch.succeeded == 0));
  CHECK(r.formal_assets_present == 0);
  for (const auto& [id, kind] : r.terminal_by_item) {
    (void)id;
    CHECK(kind == "CANCELLED");
  }

  // Cooperative cancel at item1's PRE_IMPORT checkpoint
  // (workers=1 deterministic): item0 DONE, item1
  // CANCELLED after STARTED/PROGRESS, rest CANCELLED
  // not-started.
  ImportBatchProgressConfig cfg2;
  cfg2.batch.workers = 1;
  ImportBatchCancelToken token = cfg2.batch.cancel_token;
  cfg2.batch.checkpoint_observer =
      [token](const std::string& id, const char* phase) {
        if (id == "item1" &&
            std::string(phase) == "PRE_IMPORT")
          token.cancel();
      };
  const ImportBatchProgressReport r2 =
      run_import_batch_with_progress(
          items, cfg2, toy_requirements(toy_req_ids(5)));
  CHECK((r2.ok() && r2.stream_validation_error.empty()));
  CHECK(r2.terminal_by_item[0].second == "DONE");
  CHECK(r2.terminal_by_item[1].second == "CANCELLED");
  CHECK(r2.terminal_by_item[4].second == "CANCELLED");
  CHECK(kind_count(r2, "DONE") == 1);
  CHECK(kind_count(r2, "CANCELLED") == 4);
  CHECK(kind_count(r2, "STARTED") == 2);
  CHECK(r2.formal_assets_present == 0);

  // Per-job timeout: item0 sleeps past its deadline at
  // JOB_START checkpoint, terminal TIMEOUT; others run.
  ImportBatchProgressConfig cfg3;
  cfg3.batch.workers = 1;
  cfg3.batch.per_job_timeout_ms = 1500;
  cfg3.batch.checkpoint_observer =
      [](const std::string& id, const char* phase) {
        if (id == "item0" &&
            std::string(phase) == "JOB_START")
          std::this_thread::sleep_for(
              std::chrono::milliseconds(1700));
      };
  const ImportBatchProgressReport r3 =
      run_import_batch_with_progress(
          items, cfg3, toy_requirements(toy_req_ids(5)));
  CHECK((r3.ok() && r3.stream_validation_error.empty()));
  CHECK(r3.terminal_by_item[0].second == "TIMEOUT");
  CHECK(kind_count(r3, "TIMEOUT") == 1);
  CHECK(r3.batch.timed_out == 1);
  CHECK(r3.formal_assets_present == 0);
}

void test_m11_progress_callback_and_refusals() {
  ToyFiles files("wf_adv18_callback");
  const std::vector<ImportBatchItem> items =
      make_batch(files, 4);
  // Throwing callback: named+counted, batch unaffected.
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = 2;
  cfg.on_event = [](const ImportBatchProgressEvent&) {
    throw std::runtime_error("listener boom");
  };
  const ImportBatchProgressReport r =
      run_import_batch_with_progress(
          items, cfg, toy_requirements(toy_req_ids(4)));
  CHECK(r.ok());
  CHECK(r.batch.succeeded == 4);
  CHECK(kind_count(r, "DONE") == 4);
  CHECK(r.event_callback_errors.size() == r.events.size());
  CHECK(contains(r.event_callback_errors[0],
                 "IMPORT_BATCH_EVENT_CALLBACK_THREW:"));
  CHECK(r.stream_validation_error.empty());
  CHECK(r.formal_assets_present == 0);

  // Shape refusal: no events, callback never called.
  std::vector<ImportBatchItem> dup = items;
  dup.push_back(items[0]);
  int calls = 0;
  ImportBatchProgressConfig cfg2;
  cfg2.batch.workers = 2;
  cfg2.on_event = [&calls](const ImportBatchProgressEvent&) {
    ++calls;
  };
  const ImportBatchProgressReport r2 =
      run_import_batch_with_progress(
          dup, cfg2, toy_requirements(toy_req_ids(4)));
  CHECK(!r2.ok());
  CHECK(contains(r2.error, "IMPORT_BATCH_DUPLICATE_ITEM:"));
  CHECK(r2.events.empty());
  CHECK(calls == 0);

  const ImportBatchProgressReport empty =
      run_import_batch_with_progress(
          {}, cfg2, toy_requirements(toy_req_ids(0)));
  CHECK(!empty.ok());
  CHECK(empty.error == "IMPORT_BATCH_EMPTY");
  CHECK(empty.events.empty());

  ImportBatchProgressConfig bad_workers;
  bad_workers.batch.workers = 99;
  const ImportBatchProgressReport bw =
      run_import_batch_with_progress(
          items, bad_workers, toy_requirements(toy_req_ids(4)));
  CHECK((!bw.ok() && bw.events.empty()));
  CHECK(contains(bw.error,
                 "IMPORT_BATCH_THREADED_WORKERS_INVALID:99"));
}

void test_m11_event_stream_validator() {
  auto ev = [](std::int64_t seq, const char* id,
               ImportBatchProgressKind kind,
               std::int64_t completed = -1) {
    ImportBatchProgressEvent e;
    e.sequence = seq;
    e.item_id = id;
    e.kind = kind;
    e.completed = completed;
    e.total = 2;
    e.fraction = completed >= 0 ? completed / 2.0 : -1.0;
    return e;
  };
  const std::vector<std::string> order = {"a", "b"};
  const std::vector<ImportBatchProgressEvent> good = {
      ev(1, "a", ImportBatchProgressKind::Queued),
      ev(2, "b", ImportBatchProgressKind::Queued),
      ev(3, "a", ImportBatchProgressKind::Started),
      ev(4, "a", ImportBatchProgressKind::Progress),
      ev(5, "a", ImportBatchProgressKind::Done, 1),
      ev(6, "b", ImportBatchProgressKind::Cancelled, 2),
  };
  CHECK(validate_import_batch_progress_events(good, order)
            .empty());

  std::vector<ImportBatchProgressEvent> missing = good;
  missing.pop_back();
  CHECK(contains(
      validate_import_batch_progress_events(missing, order),
      "IMPORT_BATCH_EVENT_MISSING_TERMINAL:b"));

  std::vector<ImportBatchProgressEvent> after = good;
  after.push_back(
      ev(7, "a", ImportBatchProgressKind::Progress));
  CHECK(contains(
      validate_import_batch_progress_events(after, order),
      "IMPORT_BATCH_EVENT_AFTER_TERMINAL:PROGRESS:a"));

  std::vector<ImportBatchProgressEvent> dup_term = good;
  dup_term.push_back(
      ev(7, "b", ImportBatchProgressKind::Done, 2));
  CHECK(contains(validate_import_batch_progress_events(
                     dup_term, order),
                 "AFTER_TERMINAL"));

  std::vector<ImportBatchProgressEvent> seq = good;
  seq[3].sequence = 3;
  CHECK(contains(
      validate_import_batch_progress_events(seq, order),
      "SEQUENCE_NOT_INCREASING"));

  const std::vector<ImportBatchProgressEvent> before = {
      ev(1, "a", ImportBatchProgressKind::Started)};
  CHECK(contains(
      validate_import_batch_progress_events(before, order),
      "BEFORE_QUEUED"));

  const std::vector<ImportBatchProgressEvent> unknown = {
      ev(1, "zz", ImportBatchProgressKind::Queued)};
  CHECK(contains(
      validate_import_batch_progress_events(unknown, order),
      "UNKNOWN_ITEM:zz"));

  std::vector<ImportBatchProgressEvent> bad_frac = good;
  bad_frac[4].completed = 2;  // first terminal claims 2/2
  CHECK(contains(validate_import_batch_progress_events(
                     bad_frac, order),
                 "TERMINAL_PROGRESS_INVALID:a"));
}

}  // namespace

int main() {
  test_m9_default_and_explicit_unchanged();
  test_m9_auto_selects_with_named_log();
  test_m9_auto_named_refusals();
  test_m10_multitrack_svg();
  test_m10_multitrack_refusals();
  test_aicl_incremental_apply();
  test_aicl_incremental_refusals();
  test_m11_progress_stream_normal();
  test_m11_progress_cancel_and_timeout();
  test_m11_progress_callback_and_refusals();
  test_m11_event_stream_validator();
  std::printf("advance18 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE18_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
