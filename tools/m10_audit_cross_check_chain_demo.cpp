// Shuttleforge M10 audit cross-check full-chain demo
// (advance29, 2026-12-26): five 65s full-film
// peak-annotated documents through
// run_av_offset_svg_batch_audit_cross_check_chain():
// batch export -> index JSON (on disk byte-identical
// to the export report) -> verify_clean -> document
// tamper -> verify_refused (named HASH_MISMATCH) ->
// tamper localization (drift_zero at
// index_position=2, mismatched=1, unaffected=4) ->
// document restore -> verify_restored -> audit JSON
// -> audit x index cross-check (hash/bytes/peak per
// document, peak_bucket_index_rederived=false) ->
// fresh re-verify of the directory, agreeing with
// the restored verification and cross-check rows.
// Probes: an unknown tamper id and an empty tamper
// id must refuse by name with no lines. Any stage
// outside its expected named outcome exits nonzero
// (2 refusal, 3 self-check). Simulation model only:
// no real vsync / GPU / audio device
// (NOT_VERIFIED), carrier 0/4, template 0/7, READY
// NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_audit_cross_check_chain_demo.cpp
//   -pthread -o /tmp/m10_audit_cross_check_chain_demo
// Usage: m10_audit_cross_check_chain_demo [temp-dir]
//   (default: fresh temp dir, removed on exit;
//   explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance29.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance22-28 demos.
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
std::vector<AvOffsetSvgBatchItem> chain_items() {
  return {make_item("drift_plus300", 300.0, "peak-plus300"),
          make_item("drift_minus200", -200.0,
                    "peak-minus200"),
          make_item("drift_zero", 0.0, "peak-zero"),
          make_item("drift_plus150", 150.0, "peak-plus150"),
          make_item("drift_minus75", -75.0,
                    "peak-minus75")};
}

int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M10_AUDIT_CROSS_CHECK_CHAIN_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "M10_AUDIT_CROSS_CHECK_CHAIN_DEMO_CHECK_FAILED:%s\n",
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
          "wf_adv29_audit_cross_chain_demo";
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
  const AvOffsetSvgBatchAuditCrossCheckChain chain =
      run_av_offset_svg_batch_audit_cross_check_chain(
          chain_items(), dir, cfg);
  if (!chain.ok()) return refuse(chain.error);
  std::printf("M10_AUDIT_JSON %s", chain.audit.json.c_str());
  for (const std::string& line : chain.lines)
    std::printf("%s\n", line.c_str());
  if (chain.document_count != 5 ||
      chain.localized_id != "drift_zero" ||
      chain.localized_index_position != 2 ||
      chain.stages.size() != 11 ||
      chain.cross.mismatched != 1 ||
      chain.cross.unaffected != 4 ||
      chain.cross.hash_checked != 5 ||
      chain.cross.peak_checked != 5 ||
      !chain.reverified.ok() ||
      chain.reverified.hash != chain.sequence.clean.hash ||
      chain.reverified.hash !=
          chain.sequence.restored.hash ||
      !contains(chain.sequence.tamper_error,
                "HASH_MISMATCH:drift_zero"))
    return check_failed("chain shape drift");
  const std::vector<std::string> want_stages = {
      "export",       "index",        "verify_clean",
      "document_tamper", "verify_refused",
      "tamper_localized", "document_restore",
      "verify_restored", "audit_json", "cross_check",
      "reverify"};
  if (chain.stages != want_stages)
    return check_failed("chain stage order drift");

  // Probe 1: unknown tamper id refuses by name
  // (fresh subdir; nothing exported there).
  AvOffsetSvgBatchTamperLocalizationConfig bad_cfg;
  bad_cfg.tamper_id = "no_such_doc";
  const AvOffsetSvgBatchAuditCrossCheckChain bad =
      run_av_offset_svg_batch_audit_cross_check_chain(
          chain_items(), dir / "probe_unknown", bad_cfg);
  if (bad.ok() || !bad.lines.empty() ||
      !contains(bad.error, "SEQUENCE_REFUSED"))
    return check_failed("unknown tamper id not refused");
  std::printf("unknown_tamper_id_refused: %s\n",
              bad.error.c_str());
  // Probe 2: empty tamper id refuses by name.
  const AvOffsetSvgBatchAuditCrossCheckChain empty =
      run_av_offset_svg_batch_audit_cross_check_chain(
          chain_items(), dir / "probe_empty",
          AvOffsetSvgBatchTamperLocalizationConfig{});
  if (empty.ok() || !empty.lines.empty() ||
      !contains(empty.error, "TAMPER_ID_EMPTY"))
    return check_failed("empty tamper id not refused");
  std::printf("empty_tamper_id_refused: %s\n",
              empty.error.c_str());
  // Probe 3: forged cross-check input still refuses
  // by name inside the chain's cross-check layer.
  AvOffsetSvgBatchExport forged = chain.sequence.exported;
  forged.entries[0].hash ^= 1;
  const AvOffsetSvgBatchAuditIndexCrossCheck forged_r =
      cross_check_av_offset_svg_batch_audit_index(
          chain.audit, forged);
  if (forged_r.ok() || !forged_r.rows.empty() ||
      !contains(forged_r.error, "HASH_MISMATCH"))
    return check_failed("forged entry hash not refused");
  std::printf("forged_entry_hash_refused: %s\n",
              forged_r.error.c_str());

  std::printf(
      "M10_AUDIT_CROSS_CHECK_CHAIN_DEMO_OK documents=5 "
      "stages=11 export=true index=true audit_json=true "
      "cross_check=true tamper_localized=drift_zero "
      "localized_index_position=2 mismatched=1 "
      "unaffected=4 restore=true reverify=true "
      "peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED\n");
  return 0;
}
