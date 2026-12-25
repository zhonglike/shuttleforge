// Shuttleforge M10 batch two-tamper audit JSON
// demo (advance31, 2026-12-26): five 65s full-film
// peak-annotated documents through the advance30
// two-document tamper localization chain (export
// -> index -> verify_clean -> tamper x2 ->
// verify_refused -> localize both -> restore x2 ->
// verify_restored -> reverify), then
// render_av_offset_svg_batch_two_tamper_audit_json()
// renders the multi-localized audit JSON: fixed key
// order, localized[2] entries (id/file/path/
// index_position/tamper_offset) in index order
// (drift_plus300 at 0, drift_zero at 2),
// mismatched=2, unaffected=3. The chain is
// re-validated strictly before any byte is
// emitted. Probes: forged localized match flag,
// forged neighbour mismatch, duplicate localized
// id, out-of-range tamper offset and a forged
// verify hash must refuse by name with empty JSON
// (no half-finished audit). Any stage outside its
// expected named outcome exits nonzero (2 refusal,
// 3 self-check). Simulation model only: no real
// vsync / GPU / audio device (NOT_VERIFIED),
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_batch_two_tamper_audit_json_demo.cpp
//   -pthread
//   -o /tmp/m10_batch_two_tamper_audit_json_demo
// Usage: m10_batch_two_tamper_audit_json_demo
//   [temp-dir] (default: fresh temp dir, removed
//   on exit; explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance31.h"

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
               "M10_BATCH_TWO_TAMPER_AUDIT_JSON_DEMO_FAILED:"
               "%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_BATCH_TWO_TAMPER_AUDIT_JSON_DEMO_CHECK_"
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
          "wf_adv31_two_tamper_audit_demo";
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

  // Multi-localized audit JSON over the chain.
  const AvOffsetSvgBatchTwoTamperAuditJson audit =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  if (!audit.ok()) return refuse(audit.error);
  std::printf("%s", audit.json.c_str());
  for (const std::string& line : audit.lines)
    std::printf("%s\n", line.c_str());
  if (audit.document_count != 5 ||
      audit.localized.size() != 2 ||
      audit.localized[0].id != "drift_plus300" ||
      audit.localized[0].index_position != 0 ||
      audit.localized[1].id != "drift_zero" ||
      audit.localized[1].index_position != 2 ||
      audit.localized[0].tamper_offset !=
          chain.tamper_offsets[0] ||
      audit.localized[1].tamper_offset !=
          chain.tamper_offsets[1] ||
      audit.mismatched != 2 || audit.unaffected != 3 ||
      audit.json.empty() || audit.json.back() != '\n' ||
      !contains(audit.json,
                "\"localized_count\":2,\"localized\":[{\"id\":") ||
      !contains(audit.json, "\"mismatched\":2") ||
      !contains(audit.json, "\"unaffected\":3") ||
      !contains(audit.json,
                "\"real_gpu\":\"NOT_VERIFIED\"}"))
    return check_failed("audit json shape drift");
  // Fixed key order: schema first, real_gpu last.
  {
    const char* keys[] = {"\"schema\":",
                          "\"document_count\":",
                          "\"localized_count\":",
                          "\"localized\":",
                          "\"mismatched\":",
                          "\"unaffected\":",
                          "\"tamper_error\":",
                          "\"stages\":",
                          "\"audit\":",
                          "\"verify_hash\":",
                          "\"peak_bucket_index_rederived\":",
                          "\"real_gpu\":"};
    std::size_t at = 0;
    for (const char* key : keys) {
      const std::size_t found = audit.json.find(key, at);
      if (found == std::string::npos)
        return check_failed("audit json key order drift");
      at = found + std::string(key).size();
    }
  }
  // Re-render: identical JSON + hash.
  const AvOffsetSvgBatchTwoTamperAuditJson again =
      render_av_offset_svg_batch_two_tamper_audit_json(chain);
  if (!again.ok() || again.json != audit.json ||
      again.hash != audit.hash)
    return check_failed("audit json re-render drift");

  // Forgery probes: each must refuse by name with
  // empty JSON and no lines.
  auto forged = [](const AvOffsetSvgBatchTwoTamperChain& c,
                   const char* needle, const char* what) {
    const AvOffsetSvgBatchTwoTamperAuditJson a =
        render_av_offset_svg_batch_two_tamper_audit_json(c);
    if (a.ok() || !a.json.empty() || !a.lines.empty() ||
        !contains(a.error, needle))
      return check_failed(what);
    std::printf("forged_refused: %s\n", a.error.c_str());
    return 0;
  };
  {
    auto c = chain;
    c.audit[0].matches = true;
    if (int rc = forged(c, "AUDIT_MATCH_FLAG_INCONSISTENT",
                        "forged match flag not refused"))
      return rc;
  }
  {
    auto c = chain;
    c.audit[1].actual_hash ^= 1u;
    c.audit[1].matches = false;
    if (int rc = forged(c, "NEIGHBOUR_MISMATCHED",
                        "forged neighbour not refused"))
      return rc;
  }
  {
    auto c = chain;
    c.localized_ids = {"drift_zero", "drift_zero"};
    c.mismatched_ids = c.localized_ids;
    if (int rc = forged(c, "LOCALIZED_ID_INVALID",
                        "duplicate localized not refused"))
      return rc;
  }
  {
    auto c = chain;
    c.tamper_offsets[0] = c.audit[0].expected_bytes;
    if (int rc = forged(c, "TAMPER_OFFSET_INVALID",
                        "forged offset not refused"))
      return rc;
  }
  {
    auto c = chain;
    c.reverified.hash ^= 1u;
    if (int rc = forged(c, "VERIFY_HASH_DRIFT",
                        "forged verify hash not refused"))
      return rc;
  }

  std::printf(
      "M10_BATCH_TWO_TAMPER_AUDIT_JSON_DEMO_OK documents=5 "
      "stages=9 localized_count=2 "
      "localized_ids=drift_plus300,drift_zero "
      "localized_index_positions=0,2 mismatched=2 "
      "unaffected=3 json_bytes=%zu audit_hash=%016llx "
      "key_order=fixed forgery_probes=5 "
      "peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED\n",
      audit.json.size(),
      static_cast<unsigned long long>(audit.hash));
  return 0;
}
