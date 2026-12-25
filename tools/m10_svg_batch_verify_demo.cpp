// Shuttleforge M10 SVG batch index verify demo
// (advance23, 2026-12-26): self-produces a temp
// advance22 batch (three 65s full-film peak-annotated
// documents at audio drift +300 / -200 / 0 ppm), then
// re-verifies it read-only with
// verify_av_offset_svg_batch() -- per document bytes /
// FNV-1a hash / peak label vs index -- then tampers
// one document byte (same size) and expects the named
// HASH_MISMATCH refusal, restores it, adds an extra
// file and expects the named EXTRA_FILE refusal,
// removes it and verifies clean again. Any step
// landing outside its expected named outcome exits
// nonzero (2 refusal, 3 self-check). Simulation model
// only: no real vsync / GPU / audio device
// (NOT_VERIFIED), carrier 0/4, template 0/7,
// READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_svg_batch_verify_demo.cpp -pthread
//   -o /tmp/m10_svg_batch_verify_demo
// Usage: m10_svg_batch_verify_demo [temp-dir]
//   (default: a fresh directory under the system temp
//   dir, removed on exit; an explicit dir is created
//   if needed, must not already hold batch targets,
//   and is left in place for inspection)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance23.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance22 batch demo.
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
      std::string("Full-film AV offset 65s (advance23 "
                  "verify) ") +
      id;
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
bool write_file(const fs::path& path,
                const std::string& bytes) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << bytes;
  return out.good();
}
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M10_SVG_BATCH_VERIFY_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const std::string& what) {
  std::fprintf(stderr,
               "M10_SVG_BATCH_VERIFY_DEMO_CHECK_FAILED:%s\n",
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
          "wf_m10_svg_batch_verify_demo";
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
  const AvOffsetSvgBatchExport exported =
      export_av_offset_svg_batch(items, dir);
  if (!exported.ok()) return refuse(exported.error);
  for (const std::string& line : exported.lines)
    std::printf("%s\n", line.c_str());
  std::printf("M10_SVG_BATCH_INDEX %s",
              exported.index_json.c_str());

  // 1. Clean batch verifies whole.
  const AvOffsetSvgBatchVerification clean =
      verify_av_offset_svg_batch(dir);
  if (!clean.ok()) return refuse(clean.error);
  for (const std::string& line : clean.lines)
    std::printf("%s\n", line.c_str());
  if (clean.documents.size() != 3 ||
      clean.total_bytes != exported.total_bytes)
    return check_failed("clean verify shape drift");
  for (std::size_t i = 0; i < items.size(); ++i)
    if (clean.documents[i].hash != exported.entries[i].hash ||
        clean.documents[i].bytes != exported.entries[i].bytes)
      return check_failed("clean verify entry drift:" +
                          items[i].id);

  // 2. Tamper one byte (same size): named hash refusal.
  const fs::path victim = dir / "drift_zero.svg";
  const std::string original = read_file(victim);
  std::string tampered = original;
  tampered[tampered.size() / 2] =
      tampered[tampered.size() / 2] == '0' ? '1' : '0';
  if (!write_file(victim, tampered))
    return refuse("DEMO_TAMPER_WRITE_FAILED");
  const AvOffsetSvgBatchVerification tamper =
      verify_av_offset_svg_batch(dir);
  if (tamper.ok())
    return check_failed("tampered document verified clean");
  std::printf("tamper_refused: %s\n", tamper.error.c_str());
  if (tamper.error.find("M10_SVG_BATCH_VERIFY_HASH_"
                        "MISMATCH:drift_zero") != 0)
    return check_failed("wrong tamper refusal:" +
                        tamper.error);
  if (!write_file(victim, original))
    return refuse("DEMO_RESTORE_WRITE_FAILED");

  // 3. Extra file: named extra refusal.
  if (!write_file(dir / "stray.txt", "stray\n"))
    return refuse("DEMO_EXTRA_WRITE_FAILED");
  const AvOffsetSvgBatchVerification extra =
      verify_av_offset_svg_batch(dir);
  if (extra.ok())
    return check_failed("extra file verified clean");
  std::printf("extra_refused: %s\n", extra.error.c_str());
  if (extra.error.find("M10_SVG_BATCH_VERIFY_EXTRA_FILE:"
                       "stray.txt") != 0)
    return check_failed("wrong extra refusal:" + extra.error);
  std::error_code ec;
  fs::remove(dir / "stray.txt", ec);

  // 4. Restored batch verifies clean again, same hash.
  const AvOffsetSvgBatchVerification restored =
      verify_av_offset_svg_batch(dir);
  if (!restored.ok()) return refuse(restored.error);
  if (restored.hash != clean.hash)
    return check_failed("restored verify hash drift");

  if (!keep_dir) fs::remove_all(dir, ec);
  std::printf(
      "M10_SVG_BATCH_VERIFY_DEMO_OK documents=3 "
      "total_bytes=%lld tamper=HASH_MISMATCH:drift_zero "
      "extra=EXTRA_FILE:stray.txt restored=verified "
      "real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(clean.total_bytes));
  return 0;
}
