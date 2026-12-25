// M8-M11 advance nineteenth-cut tests (2026-12-26):
// M9 auto-profile real-encode verification verdicts
// (measured window within/over cap never upgrades the
// tight_2p5m 3.36M-bound guarantees_window_cap=false,
// PSNR below/within/above the expected interval,
// non-auto and invalid-observation named refusals;
// the real 640x360 auto encode itself is evidence in
// docs/reports/m8-m11-advance19-20261225/), M10
// full-film multi-track SVG (document dissolve tracks
// as bands, hard cuts as markers, legend/escaping,
// empty-film and invalid-document named refusals,
// determinism; XML parse evidence beside the demo
// output), AICL selection/focus state model over the
// advance18 incremental tree (selection kept/cleared
// on diff, focus moved on removal, bounded focus
// movement with named refusals, state-hash and
// full-rebuild consistency), M11 progress-stream
// console text snapshot (fixed byte width per line,
// named kinds, progress bar/count, truncation and
// control-folding rules, invalid-stream/width named
// refusals, toy formal_assets_present == 0).
// Self-contained main (single TU, no Catch) so the
// same file also runs under ThreadSanitizer. CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance19.cpp -pthread -o /tmp/t19
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance19.h"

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

// ---- M9 auto-encode verification ----
CaptureProfileModeResult auto_resolved(double mean,
                                       double peak) {
  CaptureProfileModeInput in;
  in.mode = "auto";
  in.has_complexity = true;
  in.complexity.mean = mean;
  in.complexity.peak = peak;
  in.complexity.frame_pairs = 239;
  return resolve_capture_profile_mode(in);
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

void test_m9_verify_tight_measured_pass_not_guarantee() {
  const CaptureProfileModeResult tight =
      auto_resolved(4.5, 6.79);
  CHECK((tight.ok() && tight.profile_name == "tight_2p5m"));
  CHECK(!tight.guarantees_window_cap);
  const AutoEncodeVerification v =
      verify_auto_encode_observation(
          tight, obs(2'830'000, 35.10, 2'491'000));
  CHECK(v.ok());
  CHECK(v.profile_name == "tight_2p5m");
  CHECK(v.complexity_band == "HIGH_MEASURED");
  CHECK(v.window_bound_bps == 3'360'000);
  CHECK(v.window_cap_bps == 3'000'000);
  CHECK(v.window_within_cap);
  // Measured pass does NOT upgrade the guarantee.
  CHECK(!v.guarantees_window_cap);
  CHECK(v.psnr_verdict == "WITHIN_EXPECTED_INTERVAL");
  CHECK(v.recommendation_held);
  CHECK(any_contains(v.lines, "M9_AUTO_VERIFY profile="
                              "tight_2p5m"));
  CHECK(any_contains(v.lines, "MEASURED_WITHIN_CAP"));
  CHECK(any_contains(v.lines, "guarantees_window_cap=false"));
  CHECK(any_contains(v.lines, "not a guarantee"));
  CHECK(any_contains(v.lines, "recommendation_held=true"));
  const AutoEncodeVerification v2 =
      verify_auto_encode_observation(
          tight, obs(2'830'000, 35.10, 2'491'000));
  CHECK(v2.hash == v.hash);  // deterministic

  // Over-cap measurement is reported, not repaired.
  const AutoEncodeVerification over =
      verify_auto_encode_observation(
          tight, obs(3'200'000, 35.10, 2'491'000));
  CHECK(over.ok());
  CHECK(!over.window_within_cap);
  CHECK(!over.recommendation_held);
  CHECK(any_contains(over.lines, "MEASURED_OVER_CAP"));
  CHECK(!over.guarantees_window_cap);

  // PSNR below the interval: recommendation not held
  // even with the window inside the cap.
  const AutoEncodeVerification below =
      verify_auto_encode_observation(
          tight, obs(2'830'000, 30.0, 2'491'000));
  CHECK(below.psnr_verdict == "BELOW_EXPECTED_INTERVAL");
  CHECK(!below.recommendation_held);
  // Above the interval is better than the anchor
  // content, not a failure.
  const AutoEncodeVerification above =
      verify_auto_encode_observation(
          tight, obs(2'830'000, 48.0, 2'491'000));
  CHECK(above.psnr_verdict == "ABOVE_EXPECTED_INTERVAL");
  CHECK(above.recommendation_held);
}

void test_m9_verify_default_and_refusals() {
  const CaptureProfileModeResult low =
      auto_resolved(1.0, 1.2);
  CHECK((low.ok() && low.profile_name == "default_2m"));
  const AutoEncodeVerification v =
      verify_auto_encode_observation(
          low, obs(2'324'000, 43.41, 1'900'000));
  CHECK(v.ok());
  CHECK(v.guarantees_window_cap);
  CHECK(v.window_bound_bps == 3'000'000);
  CHECK(v.recommendation_held);
  CHECK(any_contains(v.lines, "guarantees_window_cap=true"));

  // Explicit/default resolutions are not auto-verified.
  CaptureProfileModeInput expl;
  expl.mode = "tight_2p5m";
  const AutoEncodeVerification not_auto =
      verify_auto_encode_observation(
          resolve_capture_profile_mode(expl),
          obs(2'830'000, 35.0, 2'491'000));
  CHECK(!not_auto.ok());
  CHECK(contains(not_auto.error, "M9_AUTO_VERIFY_NOT_AUTO"));
  CHECK(not_auto.lines.empty());

  CaptureProfileModeInput bad;
  bad.mode = "bogus";
  const AutoEncodeVerification failed =
      verify_auto_encode_observation(
          resolve_capture_profile_mode(bad),
          obs(2'830'000, 35.0, 2'491'000));
  CHECK(!failed.ok());
  CHECK(contains(failed.error,
                 "M9_AUTO_VERIFY_RESOLUTION_FAILED:"));
  CHECK(contains(failed.error, "M9_PROFILE_UNKNOWN"));

  const CaptureProfileModeResult tight =
      auto_resolved(4.5, 6.79);
  CHECK(contains(verify_auto_encode_observation(
                     tight, obs(0, 35.0, 2'491'000))
                     .error,
                 "M9_AUTO_VERIFY_WINDOW_INVALID:0"));
  CHECK(contains(
      verify_auto_encode_observation(
          tight, obs(2'830'000,
                     std::numeric_limits<double>::quiet_NaN(),
                     2'491'000))
          .error,
      "M9_AUTO_VERIFY_PSNR_INVALID"));
  CHECK(contains(verify_auto_encode_observation(
                     tight, obs(2'830'000, 35.0, 0))
                     .error,
                 "M9_AUTO_VERIFY_AVG_INVALID:0"));
  AutoEncodeObservation shape = obs(2'830'000, 35.0, 2'491'000);
  shape.frames = 0;
  CHECK(contains(
      verify_auto_encode_observation(tight, shape).error,
      "M9_AUTO_VERIFY_SHAPE_INVALID"));
}

// ---- M10 full-film multi-track SVG ----
DissolveDocument doc_65s() {
  DissolveDocument doc;
  auto hard = [&doc](double at, const char* shot) {
    CameraCut c;
    c.at_s = at;
    c.shot = shot;
    c.transition = CutTransition::Hard;
    doc.cuts.push_back(c);
  };
  auto dissolve = [&doc](double at, double len,
                         const char* from, const char* to) {
    CameraCut c;
    c.at_s = at;
    c.shot = to;
    c.transition = CutTransition::Dissolve;
    c.dissolve_s = len;
    doc.cuts.push_back(c);
    DissolveTrack t;
    t.from_shot = from;
    t.to_shot = to;
    t.keys = {{at, 0.0f},
              {at + len / 2, 0.4f},
              {at + len, 1.0f}};
    doc.tracks.push_back(t);
  };
  hard(0.0, "shot_a");
  dissolve(8.0, 2.0, "shot_a", "shot_b");
  hard(20.0, "shot_c");
  dissolve(30.0, 1.5, "shot_c", "shot_d");
  hard(45.0, "shot_e");
  hard(55.0, "shot_f");
  return doc;
}
FullFilmAlignConfig film_cfg() {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = 300.0;
  return cfg;
}

void test_m10_fullfilm_multitrack() {
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title = "Full-film AV offset 65s (advance19)";
  const FullFilmMultitrackSvg r =
      build_full_film_multitrack_svg(doc_65s(), film_cfg(),
                                     260, base);
  CHECK(r.ok());
  CHECK(r.svg_result.ok());
  CHECK(r.duration_s == 65.0);
  CHECK(r.hard_cuts == 3);
  CHECK(r.dissolve_transitions == 2);
  CHECK(r.sample_count > 3000);
  CHECK((r.point_count > 0 && r.point_count <= 260));
  // Bands are the authored track windows, exact.
  CHECK(r.dissolve_spans.size() == 2);
  CHECK(r.dissolve_spans[0].t_start_s == 8.0);
  CHECK(r.dissolve_spans[0].t_end_s == 10.0);
  CHECK(r.dissolve_spans[0].label ==
        "dissolve shot_a->shot_b");
  CHECK(r.dissolve_spans[1].t_start_s == 30.0);
  CHECK(r.dissolve_spans[1].t_end_s == 31.5);
  // Markers are the hard cuts after the opening shot.
  CHECK(r.cut_points.size() == 3);
  CHECK(r.cut_points[0].t_s == 20.0);
  CHECK(r.cut_points[0].label == "cut shot_c");
  CHECK(r.cut_points[1].t_s == 45.0);
  CHECK(r.cut_points[2].t_s == 55.0);
  CHECK(r.svg_result.dissolve_span_count == 2);
  CHECK(r.svg_result.cut_point_count == 3);
  CHECK(r.svg_result.clipped_span_count == 0);
  const std::string& svg = r.svg_result.svg;
  CHECK(contains(svg, "id=\"dissolve-track\""));
  CHECK(contains(svg, "id=\"cut-track\""));
  CHECK(contains(svg, "id=\"multitrack-legend\""));
  CHECK(contains(svg, "dissolve shot_a-&gt;shot_b"));
  CHECK(contains(svg, "cut shot_c"));
  CHECK(contains(svg, "dissolve span"));
  CHECK(contains(svg, "hard cut"));
  CHECK(!contains(svg, "<script"));
  CHECK((svg.size() > 9 &&
        svg.compare(svg.size() - 7, 7, "</svg>\n") == 0));
  const FullFilmMultitrackSvg r2 =
      build_full_film_multitrack_svg(doc_65s(), film_cfg(),
                                     260, base);
  CHECK(r2.hash == r.hash);  // deterministic
  CHECK(r2.svg_result.svg == svg);

  const fs::path path = fs::temp_directory_path() /
                        "wf_advance19_fullfilm_multitrack.svg";
  std::ofstream(path) << svg;
  std::printf("M10_FULLFILM_MULTITRACK_SVG %s bytes=%zu\n",
              path.string().c_str(), svg.size());
}

void test_m10_fullfilm_refusals() {
  AvOffsetSvgConfig base;
  // Film with no hard cut after the opening shot:
  // the full-film layer refuses by name before any
  // SVG exists (it requires both transition kinds).
  DissolveDocument plain;
  CameraCut opening;
  opening.at_s = 0.0;
  opening.shot = "shot_a";
  opening.transition = CutTransition::Hard;
  plain.cuts.push_back(opening);
  const FullFilmMultitrackSvg empty =
      build_full_film_multitrack_svg(plain, film_cfg(), 260,
                                     base);
  CHECK(!empty.ok());
  CHECK(contains(empty.error, "FULL_FILM_NO_HARD_CUT"));
  CHECK(empty.svg_result.svg.empty());

  // Overlapping dissolve tracks: document invalid.
  DissolveDocument overlap = doc_65s();
  DissolveTrack extra;
  extra.from_shot = "shot_b";
  extra.to_shot = "shot_x";
  extra.keys = {{9.0, 0.0f}, {11.0, 1.0f}};
  overlap.tracks.push_back(extra);
  const FullFilmMultitrackSvg bad =
      build_full_film_multitrack_svg(overlap, film_cfg(),
                                     260, base);
  CHECK(!bad.ok());
  CHECK(contains(bad.error,
                 "M10_FULLFILM_MULTITRACK_DOC_INVALID:"));
  CHECK(bad.svg_result.svg.empty());

  // Duplicate hard-cut times reach the multi-track
  // layer and refuse by name there.
  DissolveDocument dup = doc_65s();
  CameraCut again;
  again.at_s = 20.0;
  again.shot = "shot_c2";
  again.transition = CutTransition::Hard;
  dup.cuts.push_back(again);
  const FullFilmMultitrackSvg dup_r =
      build_full_film_multitrack_svg(dup, film_cfg(), 260,
                                     base);
  CHECK(!dup_r.ok());
  CHECK(contains(dup_r.error, "DUPLICATE"));
  CHECK(dup_r.svg_result.svg.empty());
}

// ---- AICL selection/focus state model ----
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

void test_aicl_selection_focus_survival() {
  const std::vector<AiclPanelRow> initial = {
      make_row("pkg:core", "ALL_LOADED",
               AiclPanelStatusClass::Ok, "loaded=2/2"),
      make_row("script:hud", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
      make_row("script:ai", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
      make_row("script:net", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
  };
  AiclPanelPollDiffer differ;
  CHECK(differ.poll(initial).ok());
  AiclWidgetSelectionFocus sf;
  const AiclSelectionFocusResult seeded =
      sf.reset(initial, "script:hud", "script:ai");
  CHECK(seeded.ok());
  CHECK(seeded.matches_full_rebuild);
  CHECK(sf.selected_id() == "script:hud");
  CHECK(sf.focused_id() == "script:ai");
  CHECK(seeded.state_hash == sf.state_hash());
  const AiclWidgetNode* hud =
      find_aicl_widget(sf.tree().root, "row:script:hud");
  CHECK((hud != nullptr && hud->selected));

  // hud changes (selection kept), ai removed (focus
  // moves to next surviving row net), order flips.
  const std::vector<AiclPanelRow> next = {
      make_row("script:net", "LOADED",
               AiclPanelStatusClass::Ok, "v1"),
      make_row("script:hud", "ROLLED_BACK",
               AiclPanelStatusClass::Error, "v2",
               "AICL_HOT_RELOAD_ROLLED_BACK hud.aicl:12:3"),
      initial[0],
  };
  const AiclPanelPollDiff diff = differ.poll(next);
  CHECK((diff.ok() && diff.removed.size() == 1));
  const AiclSelectionFocusResult applied =
      sf.apply(diff, next);
  CHECK(applied.ok());
  CHECK(applied.has_incremental);
  CHECK(applied.incremental.matches_full_rebuild);
  CHECK(applied.matches_full_rebuild);
  CHECK(any_contains(applied.events,
                     "SELECTION_KEPT:script:hud"));
  CHECK(any_contains(applied.events,
                     "FOCUS_MOVED_REMOVED:script:ai->"
                     "script:net"));
  CHECK(sf.selected_id() == "script:hud");
  CHECK(sf.focused_id() == "script:net");
  CHECK(applied.tree_hash ==
        bind_aicl_panel_widgets(next, "script:hud", &diff)
            .hash);
  CHECK(applied.state_hash == sf.state_hash());

  // Selected row removed: selection clears by name,
  // never re-targeted; focus (net) kept.
  const std::vector<AiclPanelRow> next2 = {next[0], next[2]};
  const AiclPanelPollDiff diff2 = differ.poll(next2);
  const AiclSelectionFocusResult applied2 =
      sf.apply(diff2, next2);
  CHECK(applied2.ok());
  CHECK(any_contains(applied2.events,
                     "SELECTION_CLEARED_REMOVED:script:hud"));
  CHECK(any_contains(applied2.events, "FOCUS_KEPT:script:net"));
  CHECK(sf.selected_id().empty());
  CHECK(sf.focused_id() == "script:net");
  CHECK(applied2.matches_full_rebuild);
  for (const AiclWidgetNode& child : sf.tree().root.children)
    CHECK(!child.selected);

  // Focused row removed with no next survivor: focus
  // falls back to the previous surviving row.
  CHECK(sf.focus("pkg:core").ok());
  const std::vector<AiclPanelRow> next3 = {next2[0]};
  const AiclPanelPollDiff diff3 = differ.poll(next3);
  const AiclSelectionFocusResult applied3 =
      sf.apply(diff3, next3);
  CHECK(applied3.ok());
  CHECK(any_contains(applied3.events,
                     "FOCUS_MOVED_REMOVED:pkg:core->"
                     "script:net"));
  CHECK(sf.focused_id() == "script:net");
  CHECK(any_contains(applied3.events, "SELECTION_NONE"));

  // Last row removed: focus clears by name, empty tree.
  const AiclPanelPollDiff diff4 = differ.poll({});
  const AiclSelectionFocusResult applied4 =
      sf.apply(diff4, {});
  CHECK(applied4.ok());
  CHECK(any_contains(applied4.events,
                     "FOCUS_CLEARED_REMOVED:script:net"));
  CHECK(sf.focused_id().empty());
  CHECK(sf.tree().empty);
  CHECK(applied4.matches_full_rebuild);
}

void test_aicl_selection_focus_ops_and_refusals() {
  const std::vector<AiclPanelRow> rows = {
      make_row("script:a", "LOADED", AiclPanelStatusClass::Ok),
      make_row("script:b", "LOADED", AiclPanelStatusClass::Ok),
      make_row("script:c", "LOADED", AiclPanelStatusClass::Ok),
  };
  AiclWidgetSelectionFocus unseeded;
  CHECK(contains(unseeded.select("script:a").error,
                 "AICL_SELECTION_FOCUS_NOT_SEEDED"));
  CHECK(contains(unseeded.move_focus(1).error,
                 "AICL_SELECTION_FOCUS_NOT_SEEDED"));

  AiclWidgetSelectionFocus sf;
  CHECK(contains(sf.reset(rows, "script:nope").error,
                 "AICL_SELECTION_UNKNOWN_ROW:script:nope"));
  CHECK(!sf.seeded());
  CHECK(contains(sf.reset(rows, "", "script:nope").error,
                 "AICL_FOCUS_UNKNOWN_ROW:script:nope"));
  CHECK(sf.reset(rows).ok());

  // Focus entry from none, then bounded movement.
  const AiclSelectionFocusResult entered = sf.move_focus(1);
  CHECK(entered.ok());
  CHECK(any_contains(entered.events, "FOCUS_ENTERED:script:a"));
  CHECK(sf.focused_id() == "script:a");
  const std::uint64_t hash_a = sf.state_hash();
  const AiclSelectionFocusResult at_start = sf.move_focus(-1);
  CHECK(!at_start.ok());
  CHECK(contains(at_start.error,
                 "AICL_FOCUS_AT_START:script:a"));
  CHECK(sf.focused_id() == "script:a");  // intact
  CHECK(sf.state_hash() == hash_a);
  CHECK(sf.move_focus(2).ok());
  CHECK(sf.focused_id() == "script:c");
  CHECK(contains(sf.move_focus(1).error,
                 "AICL_FOCUS_AT_END:script:c"));
  CHECK(sf.focused_id() == "script:c");
  CHECK(contains(sf.move_focus(0).error,
                 "AICL_FOCUS_MOVE_ZERO_DELTA"));
  CHECK(sf.move_focus(-1).ok());
  CHECK(sf.focused_id() == "script:b");
  const AiclSelectionFocusResult overshoot = sf.move_focus(5);
  CHECK(!overshoot.ok());
  CHECK(contains(overshoot.error,
                 "AICL_FOCUS_MOVE_OUT_OF_RANGE:delta=5"));
  CHECK(sf.focused_id() == "script:b");  // intact
  CHECK(contains(sf.move_focus(-5).error,
                 "AICL_FOCUS_MOVE_OUT_OF_RANGE:delta=-5"));

  // Select/focus by id, named refusals, clear.
  CHECK(sf.select("script:b").ok());
  CHECK(sf.selected_id() == "script:b");
  const AiclWidgetNode* b =
      find_aicl_widget(sf.tree().root, "row:script:b");
  CHECK((b != nullptr && b->selected));
  CHECK(contains(sf.select("script:nope").error,
                 "AICL_SELECTION_UNKNOWN_ROW:script:nope"));
  CHECK(sf.selected_id() == "script:b");
  CHECK(contains(sf.select("").error,
                 "AICL_SELECTION_EMPTY_ID"));
  CHECK(contains(sf.focus("script:nope").error,
                 "AICL_FOCUS_UNKNOWN_ROW:script:nope"));
  CHECK(contains(sf.focus("").error, "AICL_FOCUS_EMPTY_ID"));
  CHECK(sf.focus("script:c").ok());
  const AiclSelectionFocusResult cleared =
      sf.clear_selection();
  CHECK(cleared.ok());
  CHECK(any_contains(cleared.events,
                     "SELECTION_CLEARED:script:b"));
  CHECK(sf.selected_id().empty());
  CHECK(cleared.matches_full_rebuild);
  // Selection does not move focus and vice versa.
  CHECK(sf.focused_id() == "script:c");
  CHECK(sf.select("script:a").ok());
  CHECK(sf.focused_id() == "script:c");
  // State hash distinguishes selection/focus/order.
  const std::uint64_t h1 = sf.state_hash();
  CHECK(sf.focus("script:a").ok());
  CHECK(sf.state_hash() != h1);

  // Empty panel movement refusal; entry from the end.
  AiclWidgetSelectionFocus empty_sf;
  CHECK(empty_sf.reset({}).ok());
  CHECK(contains(empty_sf.move_focus(1).error,
                 "AICL_FOCUS_MOVE_EMPTY_PANEL"));
  AiclWidgetSelectionFocus from_end;
  CHECK(from_end.reset(rows).ok());
  CHECK(contains(from_end.move_focus(2).error,
                 "AICL_FOCUS_MOVE_OUT_OF_RANGE:delta=2:"
                 "from=none"));
  CHECK(from_end.move_focus(-1).ok());
  CHECK(from_end.focused_id() == "script:c");

  // Stale diff refusal leaves selection/focus intact.
  AiclPanelPollDiffer differ;
  CHECK(differ.poll(rows).ok());
  AiclWidgetSelectionFocus sf2;
  CHECK(sf2.reset(rows, "script:a", "script:b").ok());
  std::vector<AiclPanelRow> changed = rows;
  changed[0].status = "ROLLED_BACK";
  changed[0].status_class = AiclPanelStatusClass::Error;
  const AiclPanelPollDiff diff = differ.poll(changed);
  CHECK(sf2.apply(diff, changed).ok());
  const std::uint64_t before = sf2.state_hash();
  const AiclSelectionFocusResult stale =
      sf2.apply(diff, changed);
  CHECK(!stale.ok());
  CHECK(contains(stale.error,
                 "AICL_WIDGET_INCREMENTAL_STALE_DIFF"));
  CHECK(sf2.selected_id() == "script:a");
  CHECK(sf2.focused_id() == "script:b");
  CHECK(sf2.state_hash() == before);
}

// ---- M11 progress-stream console text ----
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

void test_m11_progress_text_snapshot() {
  ToyFiles files("wf_adv19_progress_text");
  std::vector<ImportBatchItem> items = make_batch(files, 6);
  items[2].input.wmfproj_bytes = {0x00, 0x01, 0x02};
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = 4;
  const ImportBatchProgressReport r =
      run_import_batch_with_progress(
          items, cfg, toy_requirements(toy_req_ids(6)));
  CHECK(r.ok());
  CHECK(r.stream_validation_error.empty());
  CHECK(r.formal_assets_present == 0);
  CHECK(kind_count(r, "DONE") == 5);
  CHECK(kind_count(r, "FAILED") == 1);
  CHECK(kind_count(r, "QUEUED") == 6);

  ImportBatchProgressTextConfig text_cfg;
  text_cfg.width = 100;
  text_cfg.expect_formal_assets_zero = true;
  const ImportBatchProgressText snap =
      render_import_batch_progress_text(r, text_cfg);
  CHECK(snap.ok());
  CHECK(snap.formal_assets_present == 0);
  CHECK(snap.event_count ==
        static_cast<std::int64_t>(r.events.size()));
  CHECK(snap.line_count == snap.event_count + 4);
  const std::vector<std::string> lines =
      split_lines(snap.text);
  CHECK(static_cast<std::int64_t>(lines.size()) ==
        snap.line_count);
  for (const std::string& line : lines)
    CHECK(line.size() == 100);  // fixed byte width
  CHECK(contains(lines[0], "SEQ"));
  CHECK(contains(lines[0], "ITEM"));
  CHECK(contains(lines[0], "KIND"));
  CHECK(contains(lines[0], "PROGRESS"));
  CHECK(contains(lines[0], "DETAIL"));
  CHECK(lines[1] == std::string(100, '-'));
  CHECK(contains(lines[2], "QUEUED"));
  CHECK(contains(lines[2], "item0"));
  CHECK(contains(lines[2], "[--------] --/ 6 --%"));
  CHECK(contains(lines[2], "priority=100"));
  // Terminal lines: named kind, bar, count, percent.
  bool saw_done = false, saw_failed = false;
  for (std::size_t li = 2; li + 2 < lines.size(); ++li) {
    const std::string& line = lines[li];
    if (contains(line, "DONE") && contains(line, "100%")) {
      saw_done = true;
      CHECK(contains(line, "[########]"));
      CHECK(contains(line, "6/ 6"));
      CHECK(contains(line, "ok"));
    }
    if (contains(line, "FAILED")) {
      saw_failed = true;
      CHECK(contains(line, "item2"));
    }
    if (contains(line, "STARTED"))
      CHECK(contains(line, "--%"));
  }
  CHECK(saw_done);
  CHECK(saw_failed);
  CHECK(contains(lines.back(), "TOTAL 6"));
  CHECK(contains(lines.back(), "DONE=5"));
  CHECK(contains(lines.back(), "FAILED=1"));
  CHECK(contains(lines.back(), "formal_assets_present=0"));
  std::printf("M11_PROGRESS_TEXT_SNAPSHOT_BEGIN\n%s"
              "M11_PROGRESS_TEXT_SNAPSHOT_END\n",
              snap.text.c_str());

  // Deterministic for the same report; width changes
  // every line and the hash.
  const ImportBatchProgressText again =
      render_import_batch_progress_text(r, text_cfg);
  CHECK(again.hash == snap.hash);
  CHECK(again.text == snap.text);
  ImportBatchProgressTextConfig narrow;
  narrow.width = 64;
  narrow.expect_formal_assets_zero = true;
  const ImportBatchProgressText narrow_snap =
      render_import_batch_progress_text(r, narrow);
  CHECK(narrow_snap.ok());
  CHECK(narrow_snap.hash != snap.hash);
  for (const std::string& line :
       split_lines(narrow_snap.text))
    CHECK(line.size() == 64);

  // Pre-cancelled stream renders QUEUED -> CANCELLED.
  ImportBatchProgressConfig cancel_cfg;
  cancel_cfg.batch.workers = 3;
  cancel_cfg.batch.cancel_token.cancel();
  const ImportBatchProgressReport cancelled =
      run_import_batch_with_progress(
          make_batch(files, 3), cancel_cfg,
          toy_requirements(toy_req_ids(3)));
  CHECK(cancelled.ok());
  CHECK(cancelled.formal_assets_present == 0);
  const ImportBatchProgressText cancel_snap =
      render_import_batch_progress_text(cancelled, text_cfg);
  CHECK(cancel_snap.ok());
  CHECK(contains(cancel_snap.text, "CANCELLED"));
  CHECK(!contains(cancel_snap.text, "STARTED"));
  CHECK(contains(cancel_snap.text, "CANCELLED=3"));
  CHECK(contains(cancel_snap.text, "formal_assets_present=0"));
}

void test_m11_progress_text_rules_and_refusals() {
  // Hand-built report: overlong item/detail truncate
  // with "...", control bytes fold, one line/event.
  ImportBatchProgressReport r;
  auto ev = [](std::int64_t seq, const std::string& id,
               ImportBatchProgressKind kind,
               const std::string& detail,
               std::int64_t completed) {
    ImportBatchProgressEvent e;
    e.sequence = seq;
    e.item_id = id;
    e.kind = kind;
    e.completed = completed;
    e.total = 1;
    e.fraction = completed >= 0 ? 1.0 : -1.0;
    e.detail = detail;
    return e;
  };
  const std::string long_id =
      "item_with_a_very_long_identifier_xyz";
  r.events = {
      ev(1, long_id, ImportBatchProgressKind::Queued,
         "priority=1", -1),
      ev(2, long_id, ImportBatchProgressKind::Failed,
         "line one\nline two\twith a very long detail "
         "that exceeds the detail column width for sure",
         1),
  };
  r.event_kind_counts = {{"QUEUED", 1}, {"FAILED", 1}};
  r.formal_assets_present = 0;
  ImportBatchProgressTextConfig cfg;
  cfg.width = 80;
  cfg.expect_formal_assets_zero = true;
  const ImportBatchProgressText snap =
      render_import_batch_progress_text(r, cfg);
  CHECK(snap.ok());
  const std::vector<std::string> lines =
      split_lines(snap.text);
  CHECK(lines.size() == 6);
  for (const std::string& line : lines)
    CHECK(line.size() == 80);
  CHECK(contains(lines[2], "item_with_a_very_..."));
  CHECK(contains(lines[3], "FAILED"));
  CHECK(contains(lines[3], "line one.line tw..."));
  CHECK(contains(lines[3], "..."));
  CHECK(snap.text.find('\t') == std::string::npos);

  // Width refusals, no partial text.
  for (int bad_width : {63, 241, 0, -5}) {
    ImportBatchProgressTextConfig bad;
    bad.width = bad_width;
    const ImportBatchProgressText refused =
        render_import_batch_progress_text(r, bad);
    CHECK(!refused.ok());
    CHECK(refused.text.empty());
    CHECK(contains(refused.error,
                   "IMPORT_BATCH_TEXT_WIDTH_INVALID:"));
  }
  // Formal-assets assertion refusal.
  ImportBatchProgressReport formal = r;
  formal.formal_assets_present = 2;
  const ImportBatchProgressText formal_refused =
      render_import_batch_progress_text(formal, cfg);
  CHECK(!formal_refused.ok());
  CHECK(contains(formal_refused.error,
                 "IMPORT_BATCH_TEXT_FORMAL_ASSETS_"
                 "PRESENT:2:expected=0"));
  CHECK(formal_refused.text.empty());
  // Without the expectation it renders the true count.
  ImportBatchProgressTextConfig lax;
  lax.width = 80;
  const ImportBatchProgressText formal_snap =
      render_import_batch_progress_text(formal, lax);
  CHECK(formal_snap.ok());
  CHECK(contains(formal_snap.text, "formal_assets_present=2"));

  // Empty / invalid streams refuse by name.
  const ImportBatchProgressText empty =
      render_import_batch_progress_text(
          ImportBatchProgressReport{}, cfg);
  CHECK(!empty.ok());
  CHECK(contains(empty.error, "IMPORT_BATCH_TEXT_NO_EVENTS"));
  ImportBatchProgressReport invalid = r;
  invalid.events.pop_back();  // missing terminal
  const ImportBatchProgressText invalid_snap =
      render_import_batch_progress_text(invalid, cfg);
  CHECK(!invalid_snap.ok());
  CHECK(contains(invalid_snap.error,
                 "IMPORT_BATCH_TEXT_STREAM_INVALID:"));
  CHECK(contains(invalid_snap.error, "MISSING_TERMINAL"));
  CHECK(invalid_snap.text.empty());
}

}  // namespace

int main() {
  test_m9_verify_tight_measured_pass_not_guarantee();
  test_m9_verify_default_and_refusals();
  test_m10_fullfilm_multitrack();
  test_m10_fullfilm_refusals();
  test_aicl_selection_focus_survival();
  test_aicl_selection_focus_ops_and_refusals();
  test_m11_progress_text_snapshot();
  test_m11_progress_text_rules_and_refusals();
  std::printf("advance19 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE19_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
