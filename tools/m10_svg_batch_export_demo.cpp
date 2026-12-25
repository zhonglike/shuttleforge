// Shuttleforge M10 SVG batch export demo (advance22,
// 2026-12-26): three advance21 full-film multi-track
// peak-annotated SVG documents (65 s simulation
// document at audio drift +300 / -200 / 0 ppm) exported
// in one batch through export_av_offset_svg_batch()
// with the fixed-key-order summary index JSON (per
// document hash / bytes / peak). Writes to
// docs/reports/m8-m11-advance22-20261225/m10_svg_batch/
// by default (argv[1] overrides the output directory);
// targets must not pre-exist, so a second run into the
// same directory exits 2 by name
// (M10_SVG_BATCH_TARGET_EXISTS) and clobbers nothing.
// Any builder/export refusal exits 2 by name and writes
// no half-finished batch; a failed self-check exits 3.
// XML well-formedness is proven externally (python3
// xml.etree ElementTree parse, see the evidence txt
// beside the batch). Simulation model only: no real
// vsync / GPU / audio device (NOT_VERIFIED), carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_svg_batch_export_demo.cpp -pthread
//   -o /tmp/m10_svg_batch_export_demo
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance22.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance14/15/17/19/21.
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

AvOffsetSvgBatchItem make_item(const char* id,
                               double drift_ppm,
                               const char* title,
                               const char* label) {
  FullFilmAlignConfig cfg;
  cfg.dissolve.initial_shot = "shot_a";
  cfg.dissolve.align.refresh_hz = 60.0;
  cfg.dissolve.align.fps = 24.0;
  cfg.dissolve.align.duration_s = 65.0;
  cfg.dissolve.align.drift_ppm = drift_ppm;
  AvOffsetSvgConfig base;
  base.width = 1280;
  base.height = 480;
  base.title = title;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document = build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
  return item;
}

std::string read_file(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

}  // namespace

int main(int argc, char** argv) {
  const fs::path output_dir =
      argc > 1 ? fs::path(argv[1])
               : fs::path("docs/reports/"
                          "m8-m11-advance22-20261225/"
                          "m10_svg_batch");
  const std::vector<AvOffsetSvgBatchItem> items = {
      make_item("drift_plus300", 300.0,
                "Full-film AV offset 65s drift +300ppm "
                "(advance22 batch)",
                "peak-plus300"),
      make_item("drift_minus200", -200.0,
                "Full-film AV offset 65s drift -200ppm "
                "(advance22 batch)",
                "peak-minus200"),
      make_item("drift_zero", 0.0,
                "Full-film AV offset 65s drift 0ppm "
                "(advance22 batch)",
                "peak-zero"),
  };
  for (const AvOffsetSvgBatchItem& item : items) {
    if (!item.document.ok()) {
      std::fprintf(stderr,
                   "M10_SVG_BATCH_DEMO_REFUSED:%s:%s\n",
                   item.id.c_str(),
                   item.document.error.c_str());
      return 2;
    }
  }
  const AvOffsetSvgBatchExport result =
      export_av_offset_svg_batch(items, output_dir);
  if (!result.ok()) {
    std::fprintf(stderr, "M10_SVG_BATCH_DEMO_REFUSED:%s\n",
                 result.error.c_str());
    return 2;
  }
  for (const std::string& line : result.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M10_SVG_BATCH_INDEX %s",
              result.index_json.c_str());

  // Self-check: every document and the index on disk
  // byte-equal what the export reported.
  for (std::size_t i = 0; i < items.size(); ++i) {
    if (read_file(output_dir / result.entries[i].file_name) !=
        items[i].document.annotated.svg) {
      std::fprintf(stderr,
                   "M10_SVG_BATCH_DEMO_SELF_CHECK_FAILED:%s\n",
                   items[i].id.c_str());
      return 3;
    }
  }
  if (read_file(output_dir / "index.json") !=
      result.index_json) {
    std::fprintf(
        stderr,
        "M10_SVG_BATCH_DEMO_SELF_CHECK_FAILED:index\n");
    return 3;
  }
  std::printf("M10_SVG_BATCH_EXPORT_DEMO_OK documents=%zu "
              "total_bytes=%lld\n",
              result.entries.size(),
              static_cast<long long>(result.total_bytes));
  return 0;
}
