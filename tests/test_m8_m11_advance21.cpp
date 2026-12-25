// M8-M11 advance twenty-first-cut tests (2026-12-26):
// M9 peak-anchor same-frames re-encode verdict (v17
// measured mean 6.167 / peak 29.718 falls back
// tight_2p5m -> default_2m; the advance19 same-frames
// fallback observation window 2669072bps / PSNR
// 44.37dB verifies held=true with the legacy red
// 3031632bps retained on every line set; an over-cap
// observation is a held=false verdict, not a refusal;
// low-peak / already-required recommendations refuse
// NO_FALLBACK so an unrelated encode cannot masquerade
// as the peak-anchor re-verification; illegal frame-
// source labels and invalid observations refuse by
// name. No encode runs in this test: observations are
// measured values replayed at unit level, labelled as
// such; the real re-encode is tools/
// m9_peak_anchor_reencode_demo.cpp + ffmpeg, evidence
// docs/reports/m8-m11-advance21-20261225/
// m9_peak_anchor_reencode_summary.txt), M10 full-film
// multi-track SVG + peak annotation wired (65 s
// document, dissolve bands + cut markers + legend +
// peak-annotation layer in one document, annotated ==
// advance19 document + injected layer cross-check,
// illegal label / invalid document named refusals with
// no partial document, determinism; XML well-
// formedness proven externally by ElementTree on the
// demo output), AICL panel text cursor (focus '>' /
// selected '*' fixed-width snapshot byte-exact, nav
// keys move the cursor line, empty panel / unseeded /
// rows-order mismatch / unknown focus/selection /
// duplicate id / control char / invalid width named
// refusals, ai_policy_widened=false), M11 multi-worker
// batch determinism (real toy batch, 8 items, item2
// corrupt + item5 checkpoint observer throws,
// reverse-sleep job-start observer so completion order
// interleaves under workers=2/4;
// canonical summary hash + terminal table identical to
// the serial workers=1 run, failure isolation DONE=6 /
// FAILED=2 at every worker count, formal=0, mismatch
// is a deterministic=false verdict, shape refusals by
// name). Self-contained main (single TU, no Catch) so
// the same file also runs under ThreadSanitizer. CPU
// software layer only; real GPU / hardware encode
// NOT_VERIFIED, carrier 0/4, template 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_m8_m11_advance21.cpp -pthread -o /tmp/t21
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance21.h"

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
std::size_t count_occurrences(const std::string& hay,
                              const char* needle) {
  std::size_t n = 0;
  for (std::size_t pos = hay.find(needle);
       pos != std::string::npos;
       pos = hay.find(needle, pos + 1))
    ++n;
  return n;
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

// ---- M9 peak-anchor re-encode verdict ----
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
const char* kFrameLabel =
    "v17 pan-crop 240f 640x360 same frames";

void test_m9_peak_anchor_reencode_verdict() {
  // Advance19 same-frames fallback measurement replayed
  // at unit level (real re-encode: demo + ffmpeg,
  // evidence summary beside this cut's report dir).
  const PeakAnchorReencodeVerification v =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718),
          obs(2'669'072, 44.37, 1'956'312), kFrameLabel);
  CHECK(v.ok());
  CHECK(v.recommendation_held);
  CHECK(v.recommendation.base_profile_name == "tight_2p5m");
  CHECK(v.recommendation.recommendation.profile_name ==
        "default_2m");
  CHECK(v.recommendation.peak_fallback_applied);
  CHECK(v.verification.profile_name == "default_2m");
  CHECK(v.verification.window_within_cap);
  CHECK(v.verification.guarantees_window_cap);
  CHECK(v.verification.psnr_verdict ==
        "ABOVE_EXPECTED_INTERVAL");
  CHECK(v.legacy_failure_window_bps == 3'031'632);
  CHECK(v.legacy_retained);
  CHECK(any_contains(v.lines, "M9_PEAK_ANCHORED profile="
                              "default_2m"));
  CHECK(any_contains(v.lines, "M9_PEAK_ANCHOR_LEGACY"));
  CHECK(any_contains(v.lines,
                     "legacy_failure_window_bps=3031632"));
  CHECK(any_contains(v.lines, "M9_PEAK_ANCHOR_REENCODE "
                              "profile=default_2m"));
  CHECK(any_contains(v.lines, "base_profile=tight_2p5m"));
  CHECK(any_contains(v.lines, "bitrate=2000000"));
  CHECK(any_contains(v.lines, "maxrate=2400000"));
  CHECK(any_contains(v.lines, "bufsize=600000"));
  CHECK(any_contains(
      v.lines, "measured_worst_window_bps=2669072"));
  CHECK(any_contains(v.lines, "window_cap_bps=3000000"));
  CHECK(any_contains(v.lines, "measured_psnr_db=44.37"));
  CHECK(any_contains(v.lines, "recommendation_held=true"));
  CHECK(any_contains(v.lines, "legacy_retained=true"));
  CHECK(any_contains(v.lines, kFrameLabel));

  const PeakAnchorReencodeVerification v2 =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718),
          obs(2'669'072, 44.37, 1'956'312), kFrameLabel);
  CHECK(v2.hash == v.hash);  // deterministic
  CHECK(v2.lines == v.lines);
  std::printf(
      "M9_PEAK_ANCHOR_REENCODE_UNIT_REPLAY "
      "real_encode=false obs=advance19_measured_fallback "
      "window=2669072 psnr=44.37 held=true "
      "legacy_window=3031632 retained=true\n");

  // Over-cap observation: a held=false verdict with
  // lines, never a refusal and never softened.
  const PeakAnchorReencodeVerification over =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718),
          obs(kVbvPeakAnchorLegacyFailureWindowBps, 45.08,
              2'367'652),
          kFrameLabel);
  CHECK(over.ok());
  CHECK(!over.recommendation_held);
  CHECK(!over.verification.window_within_cap);
  CHECK(any_contains(over.lines, "MEASURED_OVER_CAP"));
  CHECK(any_contains(over.lines,
                     "recommendation_held=false"));
  CHECK(any_contains(
      over.lines, "measured_worst_window_bps=3031632"));

  // PSNR below the expected interval also unholds.
  const PeakAnchorReencodeVerification low_psnr =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718),
          obs(2'669'072, 30.0, 1'956'312), kFrameLabel);
  CHECK((low_psnr.ok() && !low_psnr.recommendation_held));
  CHECK(low_psnr.verification.psnr_verdict ==
        "BELOW_EXPECTED_INTERVAL");
}

void test_m9_peak_anchor_reencode_refusals() {
  // Low-peak content never fell back: refuse by name,
  // no lines, held stays false.
  const PeakAnchorReencodeVerification low =
      verify_peak_anchor_reencode(
          rec_input(4.5, 6.79),
          obs(2'669'072, 44.37, 1'956'312), kFrameLabel);
  CHECK(!low.ok());
  CHECK(contains(low.error,
                 "M9_PEAK_ANCHOR_REENCODE_NO_FALLBACK:"));
  CHECK(contains(low.error,
                 "reason=PEAK_MEAN_RATIO_WITHIN_ANCHOR"));
  CHECK(contains(low.error, "profile=tight_2p5m"));
  CHECK(low.lines.empty());
  CHECK(!low.recommendation_held);
  CHECK(low.legacy_failure_window_bps == 3'031'632);
  CHECK(low.legacy_retained);

  // Caller already required the guarantee: default_2m
  // but not a peak fallback, still refused.
  const PeakAnchorReencodeVerification already =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718, true),
          obs(2'669'072, 44.37, 1'956'312), kFrameLabel);
  CHECK(!already.ok());
  CHECK(contains(already.error, "NO_FALLBACK"));
  CHECK(contains(already.error, "ALREADY_REQUIRED"));
  CHECK(already.lines.empty());

  // Cap covering the tight bound: high peak, no
  // fallback to default, refused.
  const PeakAnchorReencodeVerification covered =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718, false, 3'400'000),
          obs(2'669'072, 44.37, 1'956'312), kFrameLabel);
  CHECK(!covered.ok());
  CHECK(contains(covered.error, "NO_FALLBACK"));
  CHECK(contains(covered.error, "CAP_COVERS_TIGHT_BOUND"));

  // Illegal frame-source labels refuse before any
  // recommendation is consumed.
  for (const std::string& bad :
       {std::string(""), std::string("   "),
        std::string("frames\nx"), std::string(129, 'f')}) {
    const PeakAnchorReencodeVerification refused =
        verify_peak_anchor_reencode(
            rec_input(6.167, 29.718),
            obs(2'669'072, 44.37, 1'956'312), bad);
    CHECK(!refused.ok());
    CHECK(refused.lines.empty());
    CHECK(contains(refused.error,
                   "M9_PEAK_ANCHOR_REENCODE_FRAME_SOURCE_"));
  }
  CHECK(contains(verify_peak_anchor_reencode(
                     rec_input(6.167, 29.718),
                     obs(2'669'072, 44.37, 1'956'312),
                     "frames\nx")
                     .error,
                 "FRAME_SOURCE_CONTROL_CHAR:6"));

  // Invalid statistics / observation propagate named.
  VbvProfileRecommendInput bad = rec_input(6.167, 29.718);
  bad.complexity.error = "VBV_COMPLEXITY_SAMPLES_EMPTY";
  const PeakAnchorReencodeVerification bad_stats =
      verify_peak_anchor_reencode(
          bad, obs(2'669'072, 44.37, 1'956'312),
          kFrameLabel);
  CHECK(!bad_stats.ok());
  CHECK(contains(bad_stats.error,
                 "M9_PEAK_ANCHOR_REENCODE_RECOMMENDATION_"
                 "REFUSED:VBV_RECOMMEND_COMPLEXITY_"
                 "INVALID:"));
  CHECK(bad_stats.lines.empty());
  const PeakAnchorReencodeVerification bad_obs =
      verify_peak_anchor_reencode(
          rec_input(6.167, 29.718), obs(0, 44.37, 1'956'312),
          kFrameLabel);
  CHECK(!bad_obs.ok());
  CHECK(contains(bad_obs.error,
                 "M9_PEAK_ANCHOR_REENCODE_OBSERVATION_"
                 "REFUSED:M9_AUTO_VERIFY_WINDOW_INVALID:0"));
  CHECK(bad_obs.lines.empty());
}

// ---- M10 full-film multi-track peak annotation ----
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
AvOffsetSvgConfig film_base() {
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title =
      "Full-film AV offset 65s drift +300ppm (advance21 "
      "peak-annotated multi-track)";
  return base;
}

void test_m10_fullfilm_peak_annotated() {
  const FullFilmMultitrackPeakAnnotatedSvg r =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), film_cfg(), 260, film_base());
  CHECK(r.ok());
  CHECK(r.film.ok());
  CHECK(r.annotated.ok());
  CHECK(r.annotated.multitrack);
  CHECK(r.film.duration_s == 65.0);
  CHECK(r.film.drift_ppm == 300.0);
  CHECK(r.film.hard_cuts == 3);
  CHECK(r.film.dissolve_transitions == 2);
  CHECK(r.film.point_count == 260);
  CHECK(r.annotated.dissolve_span_count == 2);
  CHECK(r.annotated.cut_point_count == 3);
  // +300ppm drift: offset magnitude grows to the last
  // bucket (advance19 source peak -41.67ms).
  CHECK(r.annotated.peak_bucket_index == 259);
  CHECK((r.annotated.peak_ms < -41.0 &&
        r.annotated.peak_ms > -42.5));
  CHECK(std::abs(r.annotated.peak_t_s - 64.875) < 0.13);
  CHECK(contains(r.annotated.label, "peak -41."));
  CHECK(contains(r.annotated.label, "ms @ 64."));
  const std::string& svg = r.annotated.svg;
  CHECK(svg.rfind("<?xml version=\"1.0\"", 0) == 0);
  CHECK((svg.size() > 9 &&
        svg.compare(svg.size() - 7, 7, "</svg>\n") == 0));
  CHECK(count_occurrences(svg, "class=\"dissolve-span\"") ==
        2);
  CHECK(count_occurrences(svg, "class=\"cut-marker\"") == 3);
  CHECK(count_occurrences(svg, "id=\"peak-annotation\"") ==
        1);
  CHECK(contains(svg, "id=\"dissolve-track\""));
  CHECK(contains(svg, "id=\"cut-track\""));
  CHECK(contains(svg, "id=\"multitrack-legend\""));
  CHECK(contains(svg, "class=\"peak-annotation-ring\""));
  CHECK(contains(svg, "class=\"peak-annotation-label\""));
  CHECK(contains(svg, r.annotated.label.c_str()));
  CHECK(!contains(svg, "<script"));
  CHECK(!contains(svg, "href"));
  // Annotation layer after the legend, before close;
  // annotated document extends the advance19 document.
  CHECK(svg.find("id=\"peak-annotation\"") >
        svg.find("id=\"multitrack-legend\""));
  CHECK(svg.find("id=\"peak-annotation\"") <
        svg.rfind("</svg>"));
  const std::string& base_svg = r.film.svg_result.svg;
  CHECK(svg.size() > base_svg.size());
  CHECK(svg.compare(0, base_svg.size() - 7,
                    base_svg.substr(0, base_svg.size() - 7)) ==
        0);
  CHECK(!contains(base_svg, "peak-annotation"));

  const FullFilmMultitrackPeakAnnotatedSvg r2 =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), film_cfg(), 260, film_base());
  CHECK(r2.hash == r.hash);  // deterministic
  CHECK(r2.annotated.svg == svg);
  CHECK(r2.annotated.hash == r.annotated.hash);

  const fs::path path =
      fs::temp_directory_path() /
      "wf_advance21_fullfilm_peak_annotated.svg";
  std::ofstream(path) << svg;
  std::printf(
      "M10_FULLFILM_PEAK_ANNOTATED %s bytes=%zu "
      "label=\"%s\" peak_bucket=%lld\n",
      path.string().c_str(), svg.size(),
      r.annotated.label.c_str(),
      static_cast<long long>(r.annotated.peak_bucket_index));

  // Caller label prefix is XML-escaped in the document,
  // raw in the result label.
  const FullFilmMultitrackPeakAnnotatedSvg esc =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), film_cfg(), 260, film_base(),
          "peak <&\">");
  CHECK(esc.ok());
  CHECK(contains(esc.annotated.svg,
                 "peak &lt;&amp;&quot;&gt; -41."));
  CHECK(!contains(esc.annotated.svg, "peak <&"));
}

void test_m10_fullfilm_peak_refusals() {
  // Illegal labels: named refusal, no partial document
  // through either svg field.
  for (const std::string& bad_label :
       {std::string(""), std::string("  "),
        std::string("peak\nx"), std::string(65, 'p')}) {
    const FullFilmMultitrackPeakAnnotatedSvg refused =
        build_full_film_multitrack_peak_annotated_svg(
            doc_65s(), film_cfg(), 260, film_base(),
            bad_label);
    CHECK(!refused.ok());
    CHECK(refused.annotated.svg.empty());
    CHECK(refused.film.svg_result.svg.empty());
    CHECK(contains(refused.error,
                   "AV_OFFSET_SVG_PEAK_LABEL_"));
  }
  // Invalid document (no cuts/tracks) propagates named.
  const FullFilmMultitrackPeakAnnotatedSvg empty_doc =
      build_full_film_multitrack_peak_annotated_svg(
          DissolveDocument{}, film_cfg(), 260, film_base());
  CHECK(!empty_doc.ok());
  CHECK(empty_doc.annotated.svg.empty());
  CHECK(empty_doc.film.svg_result.svg.empty());
  CHECK(!empty_doc.error.empty());
  std::printf("M10_FULLFILM_EMPTY_DOC_REFUSAL %s\n",
              empty_doc.error.c_str());
  // Degenerate target points refuse by name.
  const FullFilmMultitrackPeakAnnotatedSvg bad_points =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), film_cfg(), 0, film_base());
  CHECK(!bad_points.ok());
  CHECK(bad_points.annotated.svg.empty());
  CHECK(!bad_points.error.empty());
  std::printf("M10_FULLFILM_BAD_POINTS_REFUSAL %s\n",
              bad_points.error.c_str());
}

// ---- AICL panel text cursor ----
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
std::string pad(const std::string& s, std::size_t width) {
  if (s.size() >= width) return s.substr(0, width);
  return s + std::string(width - s.size(), ' ');
}

void test_aicl_panel_cursor_exact() {
  const std::vector<AiclPanelRow> rows = {
      make_row("script:a", "LOADED", AiclPanelStatusClass::Ok,
               "v1"),
      make_row("script:b", "ROLLED_BACK",
               AiclPanelStatusClass::Error, "v2",
               "boom b.aicl:1:1"),
      make_row("pkg:c", "LOADED", AiclPanelStatusClass::Ok,
               "v3"),
  };
  const AiclPanelCursorText r = render_aicl_panel_cursor_text(
      rows, "script:a", "script:b");
  CHECK(r.ok());
  CHECK(r.row_count == 3);
  CHECK(r.focus_index == 1);
  CHECK(r.selected_index == 0);
  CHECK(r.focused_id == "script:b");
  CHECK(r.selected_id == "script:a");
  CHECK(!r.ai_policy_widened);
  CHECK(contains(kAiclPanelCursorAiPolicyNote, "AiPolicy"));
  CHECK(contains(kAiclPanelCursorAiPolicyNote,
                 "not authorized"));

  // Byte-exact snapshot (width 80, tail width 34).
  std::string expected;
  expected += pad("AICL PANEL rows=3 selected=script:a "
                  "focus=script:b focus_index=1",
                  80) +
              "\n";
  expected += std::string(80, '-') + "\n";
  expected += pad("   " + pad("ID", 20) + " " +
                      pad("STATUS", 14) + " " +
                      pad("CLASS", 6) +
                      " TITLE/DETAIL/ERROR",
                  80) +
              "\n";
  expected += " * " + pad("script:a", 20) + " " +
              pad("LOADED", 14) + " " + pad("OK", 6) + " " +
              pad("a v1", 34) + "\n";
  expected += ">  " + pad("script:b", 20) + " " +
              pad("ROLLED_BACK", 14) + " " +
              pad("ERROR", 6) + " " +
              pad("b v2 !boom b.aicl:1:1", 34) + "\n";
  expected += "   " + pad("pkg:c", 20) + " " +
              pad("LOADED", 14) + " " + pad("OK", 6) + " " +
              pad("c v3", 34) + "\n";
  expected += std::string(80, '-') + "\n";
  expected += pad("focus=script:b selected=script:a "
                  "ai_policy_widened=false",
                  80) +
              "\n";
  CHECK(r.text == expected);
  CHECK(r.line_count == 8);
  for (const std::string& line : split_lines(r.text))
    CHECK(line.size() == 80);

  const AiclPanelCursorText r2 =
      render_aicl_panel_cursor_text(rows, "script:a",
                                    "script:b");
  CHECK(r2.hash == r.hash);  // deterministic
  CHECK(r2.text == r.text);

  // Focus and selection on the same row: ">*" marker.
  const AiclPanelCursorText both =
      render_aicl_panel_cursor_text(rows, "script:b",
                                    "script:b");
  CHECK(both.ok());
  CHECK(split_lines(both.text)[4].rfind(">* ", 0) == 0);
  // No focus / no selection: header/footer say none,
  // no marker anywhere.
  const AiclPanelCursorText none =
      render_aicl_panel_cursor_text(rows, "", "");
  CHECK(none.ok());
  CHECK((none.focus_index == -1 && none.selected_index == -1));
  CHECK(contains(none.text, "selected=none focus=none "
                            "focus_index=-1"));
  for (std::size_t i = 3; i < 6; ++i)
    CHECK(split_lines(none.text)[i].rfind("   ", 0) == 0);
  // Narrow width: every line exactly 48, tail truncates.
  AiclPanelCursorTextConfig narrow;
  narrow.width = 48;
  const AiclPanelCursorText n =
      render_aicl_panel_cursor_text(rows, "script:a",
                                    "script:b", narrow);
  CHECK(n.ok());
  for (const std::string& line : split_lines(n.text))
    CHECK(line.size() == 48);
  std::printf("AICL_PANEL_CURSOR_BEGIN\n%s"
              "AICL_PANEL_CURSOR_END\n",
              r.text.c_str());
}

void test_aicl_panel_cursor_nav_and_refusals() {
  std::vector<AiclPanelRow> rows;
  for (char c = 'a'; c <= 'l'; ++c) {
    const std::string id = std::string("script:") + c;
    if (c == 'c' || c == 'h' || c == 'k')
      rows.push_back(make_row(
          id, "ROLLED_BACK", AiclPanelStatusClass::Error,
          "v2",
          "AICL_HOT_RELOAD_ROLLED_BACK " +
              std::string(1, c) + ".aicl:12:3"));
    else
      rows.push_back(make_row(id, "LOADED",
                              AiclPanelStatusClass::Ok, "v1"));
  }
  AiclWidgetKeyboardNav nav;
  // Unseeded nav refuses by name.
  const AiclPanelCursorText unseeded =
      render_aicl_panel_cursor_text(nav, rows);
  CHECK((!unseeded.ok() && unseeded.text.empty()));
  CHECK(contains(unseeded.error,
                 "AICL_PANEL_CURSOR_NOT_SEEDED"));

  CHECK(nav.reset(rows, "script:a", "script:a", 5).ok());
  AiclPanelCursorText snap =
      render_aicl_panel_cursor_text(nav, rows);
  CHECK(snap.ok());
  CHECK((snap.focus_index == 0 && snap.selected_index == 0));
  CHECK(split_lines(snap.text)[3].rfind(">* ", 0) == 0);

  // Keys move the cursor line; selection marker stays.
  CHECK(nav.handle_key(AiclNavKey::ArrowDown).ok());
  CHECK(nav.handle_key(AiclNavKey::ArrowDown).ok());
  snap = render_aicl_panel_cursor_text(nav, rows);
  CHECK((snap.ok() && snap.focus_index == 2));
  CHECK(snap.focused_id == "script:c");
  CHECK(split_lines(snap.text)[3].rfind(" * ", 0) == 0);
  CHECK(split_lines(snap.text)[5].rfind(">  ", 0) == 0);
  CHECK(contains(snap.text, "focus=script:c"));
  CHECK(nav.handle_key(AiclNavKey::NextError).ok());
  snap = render_aicl_panel_cursor_text(nav, rows);
  CHECK(snap.focused_id == "script:h");
  CHECK(snap.focus_index == 7);
  CHECK(split_lines(snap.text)[10].rfind(">  ", 0) == 0);
  CHECK(snap.selected_id == "script:a");
  CHECK(!snap.ai_policy_widened);

  // Boundary refusal leaves the snapshot identical.
  CHECK(nav.handle_key(AiclNavKey::PageDown).ok());  // h->l
  // (h + 5 clamps to l)
  CHECK(nav.focused_id() == "script:l");
  const AiclPanelCursorText at_end =
      render_aicl_panel_cursor_text(nav, rows);
  CHECK(!nav.handle_key(AiclNavKey::ArrowDown).ok());
  const AiclPanelCursorText after_refusal =
      render_aicl_panel_cursor_text(nav, rows);
  CHECK(after_refusal.text == at_end.text);
  CHECK(after_refusal.hash == at_end.hash);

  // Rows that are not the nav's committed order refuse.
  std::vector<AiclPanelRow> shuffled = rows;
  std::swap(shuffled[0], shuffled[1]);
  const AiclPanelCursorText mismatch =
      render_aicl_panel_cursor_text(nav, shuffled);
  CHECK((!mismatch.ok() && mismatch.text.empty()));
  CHECK(contains(mismatch.error,
                 "AICL_PANEL_CURSOR_ROWS_ORDER_MISMATCH:"));

  // Empty panel (seeded empty + free function).
  AiclWidgetKeyboardNav empty_nav;
  CHECK(empty_nav.reset({}, "", "", 5).ok());
  const AiclPanelCursorText empty_snap =
      render_aicl_panel_cursor_text(empty_nav, {});
  CHECK((!empty_snap.ok() && empty_snap.text.empty()));
  CHECK(contains(empty_snap.error,
                 "AICL_PANEL_CURSOR_EMPTY_PANEL"));
  CHECK(contains(
      render_aicl_panel_cursor_text({}, "", "").error,
      "AICL_PANEL_CURSOR_EMPTY_PANEL"));

  // Width / unknown ids / duplicate / control char.
  AiclPanelCursorTextConfig bad_width;
  bad_width.width = 47;
  CHECK(contains(render_aicl_panel_cursor_text(
                     rows, "script:a", "script:a", bad_width)
                     .error,
                 "AICL_PANEL_CURSOR_WIDTH_INVALID:47"));
  bad_width.width = 201;
  CHECK(contains(render_aicl_panel_cursor_text(
                     rows, "script:a", "script:a", bad_width)
                     .error,
                 "AICL_PANEL_CURSOR_WIDTH_INVALID:201"));
  CHECK(contains(render_aicl_panel_cursor_text(
                     rows, "script:a", "script:zz")
                     .error,
                 "AICL_PANEL_CURSOR_FOCUS_UNKNOWN:script:zz"));
  CHECK(contains(render_aicl_panel_cursor_text(
                     rows, "script:zz", "script:a")
                     .error,
                 "AICL_PANEL_CURSOR_SELECTED_UNKNOWN:"
                 "script:zz"));
  std::vector<AiclPanelRow> dup = rows;
  dup.push_back(rows[0]);
  CHECK(contains(
      render_aicl_panel_cursor_text(dup, "", "").error,
      "AICL_PANEL_CURSOR_DUPLICATE_ID:script:a"));
  std::vector<AiclPanelRow> ctrl = rows;
  ctrl[1].title = "b\nx";
  const AiclPanelCursorText ctrl_r =
      render_aicl_panel_cursor_text(ctrl, "", "");
  CHECK((!ctrl_r.ok() && ctrl_r.text.empty()));
  CHECK(contains(ctrl_r.error,
                 "AICL_PANEL_CURSOR_CONTROL_CHAR:script:b:"
                 "title:1"));
  std::vector<AiclPanelRow> no_id = rows;
  no_id[2].id.clear();
  CHECK(contains(
      render_aicl_panel_cursor_text(no_id, "", "").error,
      "AICL_PANEL_CURSOR_ROW_ID_EMPTY:2"));
}

// ---- M11 multi-worker determinism ----
constexpr int kBatchItems = 8;
std::vector<ImportBatchItem> make_batch(
    const ToyFiles& files) {
  std::vector<ImportBatchItem> items;
  for (int i = 0; i < kBatchItems; ++i) {
    const std::string id = "item" + std::to_string(i);
    ImportBatchItem item =
        make_item(files, id, "req_" + id, 100 - i, nullptr);
    item.input.qem_stats_sink =
        [](const LodGenerationJob&,
           const std::vector<LodLevelStats>&) {};
    items.push_back(std::move(item));
  }
  items[2].input.wmfproj_bytes = {0x00, 0x01, 0x02};
  return items;
}
std::vector<std::string> toy_req_ids() {
  std::vector<std::string> ids;
  for (int i = 0; i < kBatchItems; ++i)
    ids.push_back("req_item" + std::to_string(i));
  return ids;
}
ImportBatchProgressReport run_batch(const ToyFiles& files,
                                    int workers) {
  std::vector<ImportBatchItem> items = make_batch(files);
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = workers;
  // Reverse sleep on the worker at job start: later
  // items finish first under several workers, so
  // completion order interleaves against schedule
  // order. Stateless per item_id, thread-safe.
  cfg.batch.job_start_observer =
      [](const std::string& item_id) {
        const int i = item_id.back() - '0';
        std::this_thread::sleep_for(
            std::chrono::milliseconds((kBatchItems - i) *
                                      3));
      };
  // Failure isolation: item5's checkpoint observer
  // throws; that one job fails by name, neighbours
  // are unaffected at every worker count.
  cfg.batch.checkpoint_observer =
      [](const std::string& item_id, const char* phase) {
        if (item_id == "item5" &&
            std::string(phase) == "PRE_IMPORT")
          throw std::runtime_error(
              "toy checkpoint boom item5");
      };
  return run_import_batch_with_progress(
      items, cfg, toy_requirements(toy_req_ids()));
}

void test_m11_worker_determinism() {
  ToyFiles files("wf_adv21_worker_determinism");
  std::vector<ImportBatchProgressReport> reports;
  for (const int workers : {1, 2, 4})
    reports.push_back(run_batch(files, workers));

  for (std::size_t r = 0; r < reports.size(); ++r) {
    const ImportBatchProgressReport& report = reports[r];
    CHECK(report.ok());
    CHECK(report.stream_validation_error.empty());
    CHECK(report.formal_assets_present == 0);
    CHECK(report.terminal_by_item.size() == kBatchItems);
    // Failure isolation at every worker count: item2
    // corrupt + item5 checkpoint exception FAILED, the rest
    // DONE, schedule order preserved in the table.
    for (int i = 0; i < kBatchItems; ++i) {
      const auto& [id, kind] =
          report.terminal_by_item[static_cast<std::size_t>(i)];
      CHECK(id == "item" + std::to_string(i));
      CHECK(kind ==
            ((i == 2 || i == 5) ? "FAILED" : "DONE"));
    }
    const ImportBatchCanonicalSummary summary =
        summarize_import_batch_canonical(report);
    CHECK(summary.ok());
    CHECK((summary.done == 6 && summary.failed == 2));
    CHECK((summary.cancelled == 0 && summary.timeout == 0));
    CHECK(summary.formal_assets_present == 0);
    CHECK(any_contains(summary.lines, "M11_BATCH_CANONICAL "
                                      "items=8 done=6 "
                                      "failed=2"));
    CHECK(any_contains(summary.lines,
                       "live_event_order_excluded=true"));
    CHECK(any_contains(
        summary.lines,
        "M11_BATCH_CANONICAL_ITEM id=item5 terminal=FAILED"));
    CHECK(contains(summary.terminal_detail_by_item[5].second,
                   "toy checkpoint boom item5"));
    std::printf(
        "M11_WORKER_RUN workers=%zu canonical_hash=%016llx "
        "report_summary_hash=%016llx events=%zu\n",
        r == 0 ? std::size_t{1} : (r == 1 ? 2 : 4),
        static_cast<unsigned long long>(
            summary.canonical_hash),
        static_cast<unsigned long long>(
            summary.report_summary_hash),
        report.events.size());
  }

  const ImportBatchWorkerDeterminism verdict =
      verify_import_batch_worker_determinism(reports,
                                            {1, 2, 4});
  CHECK(verdict.ok());
  CHECK(verdict.deterministic);
  CHECK(verdict.formal_assets_present == 0);
  CHECK(verdict.summaries.size() == 3);
  CHECK(verdict.summaries[1].canonical_hash ==
        verdict.canonical_hash);
  CHECK(verdict.summaries[2].canonical_hash ==
        verdict.canonical_hash);
  CHECK(verdict.summaries[1].terminal_by_item ==
        verdict.summaries[0].terminal_by_item);
  CHECK(verdict.summaries[2].terminal_detail_by_item ==
        verdict.summaries[0].terminal_detail_by_item);
  // Live kind counts are also worker-invariant on this
  // outcome path, so the advance18 report hash matches
  // too (canonical hash does not rely on that).
  CHECK(verdict.summaries[1].report_summary_hash ==
        verdict.summaries[0].report_summary_hash);
  CHECK(verdict.summaries[2].report_summary_hash ==
        verdict.summaries[0].report_summary_hash);
  CHECK(any_contains(verdict.lines,
                     "M11_BATCH_DETERMINISM workers=1,2,4 "
                     "deterministic=true"));
  CHECK(any_contains(verdict.lines,
                     "formal_assets_present=0"));
  for (const std::string& line : verdict.lines)
    std::printf("%s\n", line.c_str());

  // A repeat 4-worker run lands on the same canonical
  // hash (interleaving varies, summary does not).
  const ImportBatchProgressReport repeat =
      run_batch(files, 4);
  const ImportBatchCanonicalSummary repeat_summary =
      summarize_import_batch_canonical(repeat);
  CHECK(repeat_summary.ok());
  CHECK(repeat_summary.canonical_hash ==
        verdict.canonical_hash);
  CHECK(repeat_summary.terminal_by_item ==
        verdict.summaries[0].terminal_by_item);
}

void test_m11_worker_determinism_refusals() {
  ToyFiles files("wf_adv21_worker_refusals");
  const ImportBatchProgressReport serial =
      run_batch(files, 1);

  CHECK(contains(verify_import_batch_worker_determinism(
                     {}, {})
                     .error,
                 "IMPORT_BATCH_DETERMINISM_NO_RUNS"));
  CHECK(contains(verify_import_batch_worker_determinism(
                     {serial}, {1, 2})
                     .error,
                 "IMPORT_BATCH_DETERMINISM_SIZE_MISMATCH:"
                 "reports=1:workers=2"));
  CHECK(contains(verify_import_batch_worker_determinism(
                     {serial}, {0})
                     .error,
                 "IMPORT_BATCH_DETERMINISM_WORKERS_INVALID:0"));
  CHECK(contains(verify_import_batch_worker_determinism(
                     {serial}, {33})
                     .error,
                 "IMPORT_BATCH_DETERMINISM_WORKERS_INVALID:"
                 "33"));
  CHECK(contains(verify_import_batch_worker_determinism(
                     {serial, serial}, {2, 2})
                     .error,
                 "IMPORT_BATCH_DETERMINISM_DUPLICATE_"
                 "WORKERS:2"));

  // Formal assets present: run refused by name.
  ImportBatchProgressReport formal = serial;
  formal.formal_assets_present = 1;
  const ImportBatchWorkerDeterminism formal_v =
      verify_import_batch_worker_determinism(
          {serial, formal}, {1, 2});
  CHECK(!formal_v.ok());
  CHECK(formal_v.lines.empty());
  CHECK(contains(formal_v.error,
                 "IMPORT_BATCH_DETERMINISM_RUN_REFUSED:"
                 "index=1:workers=2:"
                 "IMPORT_BATCH_CANONICAL_FORMAL_ASSETS_"
                 "PRESENT:1:expected=0"));
  // ...unless the caller explicitly allows it.
  ImportBatchCanonicalConfig allow_formal;
  allow_formal.expect_formal_assets_zero = false;
  CHECK(summarize_import_batch_canonical(formal,
                                         allow_formal)
            .ok());

  // Canonical shape refusals.
  CHECK(contains(summarize_import_batch_canonical(
                     ImportBatchProgressReport{})
                     .error,
                 "IMPORT_BATCH_CANONICAL_EMPTY"));
  ImportBatchProgressReport refused_batch = serial;
  refused_batch.error = "IMPORT_BATCH_EMPTY";
  CHECK(contains(
      summarize_import_batch_canonical(refused_batch).error,
      "IMPORT_BATCH_CANONICAL_BATCH_REFUSED:"
      "IMPORT_BATCH_EMPTY"));
  ImportBatchProgressReport bad_stream = serial;
  bad_stream.stream_validation_error =
      "IMPORT_BATCH_EVENT_MISSING_TERMINAL:item0";
  CHECK(contains(
      summarize_import_batch_canonical(bad_stream).error,
      "IMPORT_BATCH_CANONICAL_STREAM_INVALID:"));
  ImportBatchProgressReport bad_kind = serial;
  bad_kind.terminal_by_item[0].second = "EXPLODED";
  CHECK(contains(
      summarize_import_batch_canonical(bad_kind).error,
      "IMPORT_BATCH_CANONICAL_KIND_INVALID:item0:EXPLODED"));
  ImportBatchProgressReport dup_item = serial;
  dup_item.terminal_by_item[1].first = "item0";
  CHECK(contains(
      summarize_import_batch_canonical(dup_item).error,
      "IMPORT_BATCH_CANONICAL_DUPLICATE_ITEM:item0"));
  ImportBatchProgressReport no_detail = serial;
  no_detail.events.erase(
      std::remove_if(
          no_detail.events.begin(), no_detail.events.end(),
          [](const ImportBatchProgressEvent& e) {
            return e.item_id == "item1" &&
                   import_batch_progress_is_terminal(e.kind);
          }),
      no_detail.events.end());
  CHECK(contains(
      summarize_import_batch_canonical(no_detail).error,
      "IMPORT_BATCH_CANONICAL_TERMINAL_DETAIL_MISSING:"
      "item1"));

  // Mismatch is a verdict, not a refusal.
  ImportBatchProgressReport mutated = serial;
  mutated.terminal_by_item[0].second = "FAILED";
  const ImportBatchWorkerDeterminism mismatch =
      verify_import_batch_worker_determinism(
          {serial, mutated}, {1, 2});
  CHECK(mismatch.ok());
  CHECK(!mismatch.deterministic);
  CHECK(any_contains(mismatch.lines, "deterministic=false"));
  CHECK(any_contains(mismatch.lines, "first_diff_index=1"));
  CHECK(any_contains(mismatch.lines,
                     "first_diff_workers=2"));
}

}  // namespace

int main() {
  test_m9_peak_anchor_reencode_verdict();
  test_m9_peak_anchor_reencode_refusals();
  test_m10_fullfilm_peak_annotated();
  test_m10_fullfilm_peak_refusals();
  test_aicl_panel_cursor_exact();
  test_aicl_panel_cursor_nav_and_refusals();
  test_m11_worker_determinism();
  test_m11_worker_determinism_refusals();
  std::printf("advance21 checks=%d failures=%d\n", g_checks,
              g_failures);
  if (g_failures == 0)
    std::printf("ADVANCE21_TESTS_OK\n");
  return g_failures == 0 ? 0 : 1;
}
