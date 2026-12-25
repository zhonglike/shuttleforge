// Shuttleforge M10 audit JSON x batch export index
// cross-check demo (advance28, 2026-12-26): five 65s
// full-film peak-annotated documents through the
// advance26 tamper localization sequence (drift_zero
// localized at index_position=2, mismatched=1,
// unaffected=4), the advance27 audit JSON, then
// cross_check_av_offset_svg_batch_audit_index()
// parses both artifacts and cross-checks them
// document by document: hash/bytes audit-vs-index-
// vs-entry, peak index-vs-entry-vs-label
// (peak_bucket_index_rederived=false). Probes: a
// forged entry peak bucket, a forged entry hash and
// a stale audit artifact hash must refuse by name
// with empty rows. Any stage outside its expected
// named outcome exits nonzero (2 refusal, 3
// self-check). Simulation model only: no real
// vsync / GPU / audio device (NOT_VERIFIED),
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_svg_batch_audit_index_cross_check_demo.cpp
//   -pthread
//   -o /tmp/m10_svg_batch_audit_index_cross_check_demo
// Usage: m10_svg_batch_audit_index_cross_check_demo
//   [temp-dir] (default: fresh temp dir, removed on
//   exit; explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance28.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance22-27 demos.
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
  base.title = std::string("audit batch ") + id;
  AvOffsetSvgBatchItem item;
  item.id = id;
  item.file_name = std::string(id) + ".svg";
  item.document =
      build_full_film_multitrack_peak_annotated_svg(
          doc_65s(), cfg, 260, base, label);
  return item;
}

int refuse(const std::string& error) {
  std::fprintf(
      stderr,
      "M10_SVG_BATCH_AUDIT_INDEX_CROSS_CHECK_DEMO_FAILED:"
      "%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_SVG_BATCH_AUDIT_INDEX_CROSS_CHECK_DEMO_"
               "CHECK_FAILED:%s\n",
               what);
  return 3;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_adv28_audit_index_cross_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  struct Cleanup {
    fs::path dir;
    bool keep;
    ~Cleanup() {
      if (!keep) {
        std::error_code ec;
        fs::remove_all(dir, ec);
      }
    }
  } cleanup{dir, keep_dir};

  AvOffsetSvgBatchTamperLocalizationConfig cfg;
  cfg.tamper_id = "drift_zero";
  const AvOffsetSvgBatchTamperLocalizationSequence seq =
      run_av_offset_svg_batch_tamper_localization_sequence(
          {make_item("drift_plus300", 300.0, "peak-plus300"),
           make_item("drift_minus200", -200.0,
                     "peak-minus200"),
           make_item("drift_zero", 0.0, "peak-zero"),
           make_item("drift_plus150", 150.0, "peak-plus150"),
           make_item("drift_minus75", -75.0,
                     "peak-minus75")},
          dir, cfg);
  if (!seq.ok()) return refuse(seq.error);
  const AvOffsetSvgBatchTamperAuditJson audit =
      render_av_offset_svg_batch_tamper_localization_audit_json(
          seq);
  if (!audit.ok()) return refuse(audit.error);
  std::printf("M10_AUDIT_JSON %s", audit.json.c_str());

  const AvOffsetSvgBatchAuditIndexCrossCheck cross =
      cross_check_av_offset_svg_batch_audit_index(
          audit, seq.exported);
  if (!cross.ok()) return refuse(cross.error);
  for (const std::string& line : cross.lines)
    std::printf("%s\n", line.c_str());
  if (cross.document_count != 5 || cross.hash_checked != 5 ||
      cross.peak_checked != 5 || cross.mismatched != 1 ||
      cross.unaffected != 4 ||
      cross.localized_id != "drift_zero" ||
      cross.localized_index_position != 2 ||
      cross.rows.size() != 5 || !cross.rows[2].localized ||
      cross.rows[2].audit_match)
    return check_failed("cross-check shape drift");
  const AvOffsetSvgBatchAuditIndexCrossCheck via_seq =
      cross_check_av_offset_svg_batch_audit_index(seq);
  if (!via_seq.ok() || via_seq.hash != cross.hash)
    return check_failed("sequence overload drift");

  // Probe 1: forged entry peak bucket.
  AvOffsetSvgBatchExport forged_peak = seq.exported;
  forged_peak.entries[0].peak_bucket_index += 1;
  const AvOffsetSvgBatchAuditIndexCrossCheck peak_r =
      cross_check_av_offset_svg_batch_audit_index(
          audit, forged_peak);
  if (peak_r.ok() || !peak_r.rows.empty() ||
      !contains(peak_r.error, "PEAK_BUCKET_MISMATCH"))
    return check_failed("forged peak bucket not refused");
  std::printf("forged_peak_bucket_refused: %s\n",
              peak_r.error.c_str());
  // Probe 2: forged entry hash.
  AvOffsetSvgBatchExport forged_hash = seq.exported;
  forged_hash.entries[0].hash ^= 1;
  const AvOffsetSvgBatchAuditIndexCrossCheck hash_r =
      cross_check_av_offset_svg_batch_audit_index(
          audit, forged_hash);
  if (hash_r.ok() || !hash_r.rows.empty() ||
      !contains(hash_r.error, "HASH_MISMATCH"))
    return check_failed("forged entry hash not refused");
  std::printf("forged_entry_hash_refused: %s\n",
              hash_r.error.c_str());
  // Probe 3: stale audit artifact hash.
  AvOffsetSvgBatchTamperAuditJson stale = audit;
  stale.hash ^= 1;
  const AvOffsetSvgBatchAuditIndexCrossCheck stale_r =
      cross_check_av_offset_svg_batch_audit_index(
          stale, seq.exported);
  if (stale_r.ok() || !stale_r.rows.empty() ||
      !contains(stale_r.error, "AUDIT_HASH_DRIFT"))
    return check_failed("stale audit hash not refused");
  std::printf("stale_audit_hash_refused: %s\n",
              stale_r.error.c_str());

  std::printf(
      "M10_SVG_BATCH_AUDIT_INDEX_CROSS_CHECK_DEMO_OK "
      "documents=5 hash_checked=5 peak_checked=5 "
      "mismatched=1 unaffected=4 localized_id=drift_zero "
      "localized_index_position=2 "
      "peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED\n");
  return 0;
}
