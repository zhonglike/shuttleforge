// Shuttleforge M10 batch two-document tamper
// localization demo (advance30, 2026-12-26): five
// 65s full-film peak-annotated documents through
// run_av_offset_svg_batch_two_tamper_localization_
// chain(): batch export -> index JSON (on disk
// byte-identical, never touched) -> verify_clean ->
// one byte flipped in EACH of two documents
// (drift_plus300 at index_position=0, drift_zero at
// index_position=2; cfg order reversed on purpose)
// -> verify_refused (named HASH_MISMATCH of the
// first tampered document in index order) ->
// per-document audit scan localizing BOTH ids with
// index positions (mismatched=2, unaffected=3) ->
// restore both -> verify_restored -> fresh reverify
// with hash equal to the clean hash. The advance27
// audit JSON / advance28 cross-check layers are
// single-localized-id shaped and are not reused or
// faked here (audit_json_single_id_layer_reused=
// false). Probes: a duplicate tamper id, an unknown
// tamper id and a single tamper id must refuse by
// name with no lines and nothing written. Any stage
// outside its expected named outcome exits nonzero
// (2 refusal, 3 self-check). Simulation model only:
// no real vsync / GPU / audio device (NOT_VERIFIED),
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_batch_two_tamper_localize_demo.cpp
//   -pthread -o /tmp/m10_batch_two_tamper_localize_demo
// Usage: m10_batch_two_tamper_localize_demo [temp-dir]
//   (default: fresh temp dir, removed on exit;
//   explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance30.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// 65 s document, same shape as advance22-29 demos.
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
               "M10_BATCH_TWO_TAMPER_LOCALIZE_DEMO_FAILED:"
               "%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_BATCH_TWO_TAMPER_LOCALIZE_DEMO_CHECK_"
               "FAILED:%s\n",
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
          "wf_adv30_two_tamper_demo";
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

  AvOffsetSvgBatchTwoTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_plus300"};
  const AvOffsetSvgBatchTwoTamperChain chain =
      run_av_offset_svg_batch_two_tamper_localization_chain(
          chain_items(), dir, cfg);
  if (!chain.ok()) return refuse(chain.error);
  for (const std::string& line : chain.lines)
    std::printf("%s\n", line.c_str());
  if (chain.document_count != 5 ||
      chain.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero"}) ||
      chain.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2}) ||
      chain.mismatched != 2 || chain.unaffected != 3 ||
      chain.stages.size() != 9 || !chain.reverified.ok() ||
      chain.reverified.hash != chain.clean.hash ||
      chain.reverified.hash != chain.restored.hash ||
      !contains(chain.tamper_error,
                "HASH_MISMATCH:drift_plus300"))
    return check_failed("two-tamper chain shape drift");
  const std::vector<std::string> want_stages = {
      "export",          "index",
      "verify_clean",    "document_tamper_x2",
      "verify_refused",  "tamper_localized_x2",
      "document_restore_x2", "verify_restored",
      "reverify"};
  if (chain.stages != want_stages)
    return check_failed("two-tamper stage order drift");
  const bool want_match[5] = {false, true, false, true,
                              true};
  if (chain.audit.size() != 5)
    return check_failed("audit row count drift");
  for (std::size_t i = 0; i < chain.audit.size(); ++i)
    if (chain.audit[i].matches != want_match[i])
      return check_failed("audit match pattern drift");
  // Restored directory verifies clean afterwards.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(dir);
  if (!after.ok() || after.hash != chain.clean.hash)
    return check_failed("restored directory not clean");

  // Probe 1: duplicate tamper id refuses pre-write.
  AvOffsetSvgBatchTwoTamperConfig dup_cfg;
  dup_cfg.tamper_ids = {"drift_zero", "drift_zero"};
  const AvOffsetSvgBatchTwoTamperChain dup =
      run_av_offset_svg_batch_two_tamper_localization_chain(
          chain_items(), dir / "probe_dup", dup_cfg);
  if (dup.ok() || !dup.lines.empty() ||
      !contains(dup.error, "TAMPER_ID_DUPLICATE") ||
      fs::exists(dir / "probe_dup" / "index.json"))
    return check_failed("duplicate tamper id not refused");
  std::printf("duplicate_tamper_id_refused: %s\n",
              dup.error.c_str());
  // Probe 2: unknown tamper id refuses pre-write.
  AvOffsetSvgBatchTwoTamperConfig bad_cfg;
  bad_cfg.tamper_ids = {"drift_zero", "no_such_doc"};
  const AvOffsetSvgBatchTwoTamperChain bad =
      run_av_offset_svg_batch_two_tamper_localization_chain(
          chain_items(), dir / "probe_unknown", bad_cfg);
  if (bad.ok() || !bad.lines.empty() ||
      !contains(bad.error, "TAMPER_ID_UNKNOWN:no_such_doc") ||
      fs::exists(dir / "probe_unknown" / "index.json"))
    return check_failed("unknown tamper id not refused");
  std::printf("unknown_tamper_id_refused: %s\n",
              bad.error.c_str());
  // Probe 3: a single tamper id is the advance29
  // shape, not this chain: refuses by name.
  AvOffsetSvgBatchTwoTamperConfig one_cfg;
  one_cfg.tamper_ids = {"drift_zero"};
  const AvOffsetSvgBatchTwoTamperChain one =
      run_av_offset_svg_batch_two_tamper_localization_chain(
          chain_items(), dir / "probe_one", one_cfg);
  if (one.ok() || !one.lines.empty() ||
      !contains(one.error, "TAMPER_COUNT_INVALID"))
    return check_failed("single tamper id not refused");
  std::printf("single_tamper_id_refused: %s\n",
              one.error.c_str());

  std::printf(
      "M10_BATCH_TWO_TAMPER_LOCALIZE_DEMO_OK documents=5 "
      "stages=9 localized_ids=drift_plus300,drift_zero "
      "localized_index_positions=0,2 mismatched=2 "
      "unaffected=3 restore=true reverify=true "
      "verify_hash_matches_clean=true "
      "audit_json_single_id_layer_reused=false "
      "peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED\n");
  return 0;
}
