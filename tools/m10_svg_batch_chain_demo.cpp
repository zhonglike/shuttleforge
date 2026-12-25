// Shuttleforge M10 SVG batch full-chain demo
// (advance24, 2026-12-26): three 65s full-film
// peak-annotated documents (audio drift +300 / -200 /
// 0 ppm) through run_av_offset_svg_batch_export_
// verify_chain() in one gated call: batch export ->
// index bytes re-read from disk -> clean index
// verification cross-checked against the export
// entries -> one byte of drift_zero.svg flipped (same
// size) requiring the named HASH_MISMATCH refusal ->
// original bytes restored -> clean verification with
// the identical hash. Any stage landing outside its
// expected named outcome exits nonzero (2 refusal,
// 3 self-check). Simulation model only: no real
// vsync / GPU / audio device (NOT_VERIFIED), carrier
// 0/4, template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_svg_batch_chain_demo.cpp -pthread
//   -o /tmp/m10_svg_batch_chain_demo
// Usage: m10_svg_batch_chain_demo [temp-dir]
//   (default: a fresh directory under the system temp
//   dir, removed on exit; an explicit dir is created
//   if needed, must not already hold batch targets,
//   and is left in place for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance24.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance22/23 demos.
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
  base.title =
      std::string("Full-film AV offset 65s (advance24 "
                  "chain) ") +
      id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document = build_full_film_multitrack_peak_annotated_svg(
      doc_65s(), cfg, 260, base, label);
  return item;
}

int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M10_SVG_BATCH_CHAIN_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const std::string& what) {
  std::fprintf(stderr,
               "M10_SVG_BATCH_CHAIN_DEMO_CHECK_FAILED:%s\n",
               what.c_str());
  return 3;
}

}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_m10_svg_batch_chain_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }

  const std::vector<AvOffsetSvgBatchItem> items = {
      make_item("drift_plus300", 300.0, "peak-plus300"),
      make_item("drift_minus200", -200.0, "peak-minus200"),
      make_item("drift_zero", 0.0, "peak-zero"),
  };
  for (const AvOffsetSvgBatchItem& item : items)
    if (!item.document.ok())
      return refuse(item.id + ":" + item.document.error);

  AvOffsetSvgBatchChainConfig cfg;
  cfg.tamper_id = "drift_zero";
  const AvOffsetSvgBatchExportVerifyChain chain =
      run_av_offset_svg_batch_export_verify_chain(items, dir,
                                                 cfg);
  if (!chain.ok()) return refuse(chain.error);
  for (const std::string& line : chain.exported.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M10_SVG_BATCH_INDEX %s",
              chain.exported.index_json.c_str());
  for (const std::string& line : chain.clean.lines)
    std::printf("%s\n", line.c_str());
  std::printf("tamper_refused: %s\n",
              chain.tamper_error.c_str());
  for (const std::string& line : chain.lines)
    std::printf("%s\n", line.c_str());

  if (chain.clean.documents.size() != 3 ||
      chain.restored.hash != chain.clean.hash ||
      chain.tamper_error.find(
          "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:drift_zero") !=
          0)
    return check_failed("chain shape drift");
  // Restored batch verifies clean standalone too.
  const AvOffsetSvgBatchVerification standalone =
      verify_av_offset_svg_batch(dir);
  if (!standalone.ok()) return refuse(standalone.error);
  if (standalone.hash != chain.clean.hash)
    return check_failed("standalone verify hash drift");

  if (!keep_dir) {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::printf(
      "M10_SVG_BATCH_CHAIN_DEMO_OK documents=3 "
      "total_bytes=%lld stages=export,index,verify,"
      "tamper_refused,restored "
      "tamper=HASH_MISMATCH:drift_zero "
      "restored_hash_matches_clean=true "
      "chain_hash=%016llx real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(chain.clean.total_bytes),
      static_cast<unsigned long long>(chain.hash));
  return 0;
}
