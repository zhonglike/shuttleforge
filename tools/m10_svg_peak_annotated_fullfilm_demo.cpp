// M10 full-film multi-track peak-annotated SVG demo
// (advance21, 2026-12-26): advance14/15 full-film
// Sequencer document simulation (65 s, hard cuts +
// dissolves, +300 ppm audio drift, same document shape
// as the advance19 demo) -> advance21
// build_full_film_multitrack_peak_annotated_svg() ->
// advance18 multi-track SVG (dissolve-span bands +
// hard-cut markers + legend) with the advance20
// peak-annotation layer (ring + leader + "peak
// <value>ms @ <t>s" label over the largest-|peak|
// bucket) in the same document. Writes docs/reports/
// m8-m11-advance21-20261225/
// m10_fullfilm_multitrack_peak_annotated_offset.svg by
// default (argv[1] overrides the path, argv[2] the
// peak label prefix) and prints the film/peak summary
// the SVG was drawn from. An illegal label prefix
// (empty/blank/overlong/control-char) or any builder
// refusal exits 2 by name and writes no file. XML
// well-formedness is proven externally (python3
// xml.etree.ElementTree parse, see the evidence txt
// beside the SVG); this tool self-checks the layer
// shape before writing. The document is a simulation
// model: no real vsync / GPU / audio device
// (NOT_VERIFIED beyond the advance14 model), carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_svg_peak_annotated_fullfilm_demo.cpp
//   -pthread -o /tmp/m10_svg_peak_annotated_fullfilm_demo
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "weftforge/render/m8_m11_advance21.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance14/15/17/19.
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

int fail(const std::string& error) {
  std::fprintf(
      stderr,
      "M10_SVG_PEAK_ANNOTATED_FULLFILM_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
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

}  // namespace

int main(int argc, char** argv) {
  if (argc > 3)
    return fail(std::string("M10_DEMO_UNEXPECTED_ARG:") +
                argv[3]);
  const std::string out_path =
      argc > 1 ? argv[1]
               : "docs/reports/"
                 "m8-m11-advance21-20261225/"
                 "m10_fullfilm_multitrack_peak_"
                 "annotated_offset.svg";
  const std::string label_prefix = argc > 2 ? argv[2] : "peak";

  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = 300.0;
  const int target_points = 260;

  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title =
      "Full-film AV offset 65s drift +300ppm (advance14 "
      "simulation, advance15 downsample, advance18 "
      "dissolve/cut tracks, advance20 peak annotation, "
      "advance21 wiring)";
  const FullFilmMultitrackPeakAnnotatedSvg r =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), cfg, target_points, base, label_prefix);
  if (!r.ok()) return fail(r.error);
  const std::string& svg = r.annotated.svg;

  // Self-check the document shape before writing: XML
  // declaration first, closing tag last, one band per
  // dissolve track, one marker per hard cut, legend +
  // exactly one peak-annotation layer, no script /
  // external reference.
  if (svg.rfind("<?xml version=\"1.0\"", 0) != 0)
    return fail("SVG_XML_DECLARATION_MISSING");
  const std::string tail = "</svg>\n";
  if (svg.size() < tail.size() ||
      svg.compare(svg.size() - tail.size(), tail.size(),
                  tail) != 0)
    return fail("SVG_CLOSING_TAG_MISSING");
  if (count_occurrences(svg, "class=\"dissolve-span\"") !=
      r.film.dissolve_spans.size())
    return fail("SVG_DISSOLVE_SPAN_COUNT_MISMATCH");
  if (count_occurrences(svg, "class=\"cut-marker\"") !=
      r.film.cut_points.size())
    return fail("SVG_CUT_MARKER_COUNT_MISMATCH");
  if (svg.find("id=\"multitrack-legend\"") ==
      std::string::npos)
    return fail("SVG_LEGEND_MISSING");
  if (count_occurrences(svg, "id=\"peak-annotation\"") != 1)
    return fail("SVG_PEAK_ANNOTATION_COUNT_MISMATCH");
  if (svg.find("class=\"peak-annotation-ring\"") ==
          std::string::npos ||
      svg.find("class=\"peak-annotation-label\"") ==
          std::string::npos)
    return fail("SVG_PEAK_ANNOTATION_LAYER_INCOMPLETE");
  if (svg.find("<script") != std::string::npos ||
      svg.find("href") != std::string::npos)
    return fail("SVG_EXTERNAL_REFERENCE_PRESENT");

  std::error_code ec;
  const fs::path parent = fs::path(out_path).parent_path();
  if (!parent.empty()) fs::create_directories(parent, ec);
  std::ofstream out(out_path, std::ios::binary);
  if (!out) return fail("SVG_WRITE_OPEN_FAILED:" + out_path);
  out << svg;
  out.close();
  if (!out) return fail("SVG_WRITE_FAILED:" + out_path);

  std::printf(
      "m10_fullfilm_multitrack_peak_annotated_offset.svg "
      "written: %s\n",
      out_path.c_str());
  std::printf(
      "film duration_s=%.1f drift_ppm=%.0f samples=%lld "
      "points=%lld hard_cuts=%lld dissolves=%lld\n",
      r.film.duration_s, r.film.drift_ppm,
      static_cast<long long>(r.film.sample_count),
      static_cast<long long>(r.film.point_count),
      static_cast<long long>(r.film.hard_cuts),
      static_cast<long long>(r.film.dissolve_transitions));
  for (const AvDissolveSpan& s : r.film.dissolve_spans)
    std::printf("dissolve_span %.3f..%.3fs label=%s\n",
                s.t_start_s, s.t_end_s, s.label.c_str());
  for (const AvCutPoint& c : r.film.cut_points)
    std::printf("cut_point %.3fs label=%s\n", c.t_s,
                c.label.c_str());
  std::printf(
      "peak bucket=%lld window=%.3f..%.3fs peak_ms=%.2f "
      "peak_t_s=%.3f label=\"%s\"\n",
      static_cast<long long>(r.annotated.peak_bucket_index),
      r.annotated.peak_bucket_t_start_s,
      r.annotated.peak_bucket_t_end_s, r.annotated.peak_ms,
      r.annotated.peak_t_s, r.annotated.label.c_str());
  std::printf(
      "offset overall_p95_abs_ms=%.3f "
      "dissolve_p95_abs_ms=%.3f cut_p95_abs_ms=%.3f\n",
      r.film.overall_p95_abs_ms, r.film.dissolve_p95_abs_ms,
      r.film.cut_p95_abs_ms);
  std::printf(
      "series_hash=%016llx svg_hash=%016llx "
      "combined_hash=%016llx svg_bytes=%zu "
      "clipped_spans=%lld\n",
      static_cast<unsigned long long>(r.film.series_hash),
      static_cast<unsigned long long>(r.annotated.hash),
      static_cast<unsigned long long>(r.hash), svg.size(),
      static_cast<long long>(
          r.annotated.clipped_span_count));
  std::printf(
      "model only: real vsync/GPU/audio NOT_VERIFIED, "
      "carrier 0/4, template 0/7, READY NONE, "
      "formal_assets=0\n");
  std::printf("M10_SVG_PEAK_ANNOTATED_FULLFILM_DEMO_OK\n");
  return 0;
}
