// M10 full-film SVG report demo (advance17, 2026-12-26):
// advance14 full-film Sequencer document simulation ->
// advance15 offset series + peak-preserving downsample ->
// advance16 standalone SVG export, end to end on the same
// 65 s document shape the advance14/15 tests use (hard
// cuts + dissolves, +300 ppm audio drift). Writes
// docs/reports/m8-m11-advance17-20261225/
// m10_fullfilm_offset.svg by default (argv[1] overrides
// the output path) and prints the report summary the SVG
// was drawn from. The document is a simulation model:
// no real vsync / GPU / audio device (NOT_VERIFIED
// beyond the advance14 model), carrier 0/4, template
// 0/7, READY NONE.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_svg_fullfilm_demo.cpp -pthread
//   -o /tmp/m10_svg_fullfilm_demo
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "weftforge/render/m8_m11_advance16.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance14/15 tests:
// establishing hard cut, two dissolves, three hard cuts.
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

FullFilmAlignConfig film_cfg(double drift_ppm) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  return cfg;
}

int fail(const std::string& error) {
  std::printf("M10_SVG_FULLFILM_DEMO_FAILED:%s\n",
              error.c_str());
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  const std::string out_path =
      argc > 1 ? argv[1]
               : "docs/reports/"
                 "m8-m11-advance17-20261225/"
                 "m10_fullfilm_offset.svg";
  const double drift_ppm = 300.0;
  const int target_points = 260;

  const FullFilmOffsetSeries series =
      build_full_film_offset_series(doc_65s(),
                                    film_cfg(drift_ppm));
  if (!series.ok()) return fail(series.error);
  const AvOffsetSeriesViz viz = downsample_av_offset_series(
      series.samples, target_points);
  if (!viz.ok()) return fail(viz.error);

  AvOffsetSvgConfig svg_cfg;
  svg_cfg.width = 1280;
  svg_cfg.height = 480;
  svg_cfg.title =
      "Full-film AV offset 65s drift +300ppm (advance14 "
      "simulation, advance15 downsample, advance16 SVG)";
  const AvOffsetSvg svg = av_offset_series_svg(viz, svg_cfg);
  if (!svg.ok()) return fail(svg.error);

  // Self-check the document shape before writing: XML
  // declaration first, closing tag last, one peak point
  // per plotted bucket, no script / external reference.
  if (svg.svg.rfind("<?xml version=\"1.0\"", 0) != 0)
    return fail("SVG_XML_DECLARATION_MISSING");
  const std::string tail = "</svg>\n";
  if (svg.svg.size() < tail.size() ||
      svg.svg.compare(svg.svg.size() - tail.size(),
                      tail.size(), tail) != 0)
    return fail("SVG_CLOSING_TAG_MISSING");
  std::size_t peak_points = 0;
  for (std::size_t pos = svg.svg.find("class=\"peak-point\"");
       pos != std::string::npos;
       pos = svg.svg.find("class=\"peak-point\"", pos + 1))
    ++peak_points;
  if (static_cast<std::int64_t>(peak_points) !=
      svg.point_count)
    return fail("SVG_PEAK_POINT_COUNT_MISMATCH");
  if (svg.svg.find("<script") != std::string::npos ||
      svg.svg.find("href") != std::string::npos)
    return fail("SVG_EXTERNAL_REFERENCE_PRESENT");

  std::error_code ec;
  const fs::path parent = fs::path(out_path).parent_path();
  if (!parent.empty()) fs::create_directories(parent, ec);
  std::ofstream out(out_path, std::ios::binary);
  if (!out) return fail("SVG_WRITE_OPEN_FAILED:" + out_path);
  out << svg.svg;
  out.close();
  if (!out) return fail("SVG_WRITE_FAILED:" + out_path);

  const FullFilmAlignReport& r = series.report;
  std::printf("m10_fullfilm_offset.svg written: %s\n",
              out_path.c_str());
  std::printf(
      "film duration_s=%.1f drift_ppm=%.0f frames=%lld "
      "hard_cuts=%lld dissolves=%lld\n",
      r.duration_s, r.drift_ppm,
      static_cast<long long>(r.frame_count),
      static_cast<long long>(r.hard_cuts),
      static_cast<long long>(r.dissolve_transitions));
  std::printf(
      "offset overall_p95_abs_ms=%.3f dissolve_p95_abs_ms="
      "%.3f cut_p95_abs_ms=%.3f frames_skipped=%lld "
      "frames_repeated=%lld\n",
      r.presentation.overall.p95_abs_ms,
      r.presentation.dissolve.p95_abs_ms,
      r.cut.p95_abs_ms,
      static_cast<long long>(r.frames_skipped),
      static_cast<long long>(r.frames_repeated));
  std::printf(
      "series samples=%zu downsample_target=%d points=%lld "
      "source_peak_ms=%.3f svg_peak_ms=%.3f\n",
      series.samples.size(), target_points,
      static_cast<long long>(svg.point_count),
      viz.source_peak_ms, svg.peak_ms);
  std::printf("report_hash=%016llx series_hash=%016llx "
              "svg_hash=%016llx svg_bytes=%zu\n",
              static_cast<unsigned long long>(r.hash),
              static_cast<unsigned long long>(series.hash),
              static_cast<unsigned long long>(svg.hash),
              svg.svg.size());
  std::printf(
      "model only: real vsync/GPU/audio NOT_VERIFIED, "
      "carrier 0/4, template 0/7, READY NONE\n");
  return 0;
}
