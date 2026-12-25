// Shuttleforge M10 multi-localized audit x index
// cross-check demo (advance32, 2026-12-26): five
// 65s full-film peak-annotated documents through
// the advance30 two-document tamper localization
// chain (export -> index -> verify_clean -> tamper
// x2 -> verify_refused -> localize both -> restore
// x2 -> verify_restored -> reverify), the advance31
// multi-localized audit JSON render, then
// cross_check_av_offset_svg_batch_multi_localized_
// audit_index() cross-checks that audit JSON
// against the batch export index JSON and entries
// document by document (advance28/29 cross-check
// link): identity, hash, bytes, peak vs entry vs
// label tail, match-flag consistency, exactly the
// two localized rows (drift_plus300 at 0,
// drift_zero at 2) mismatched with tamper offsets
// inside their documents, neighbours unaffected,
// mismatched=2, unaffected=3. Probes: forged
// localized id / tamper offset / match flag /
// counts / schema / real_gpu claim inside the audit
// JSON, a stale audit struct hash, a forged peak /
// total_bytes inside the index JSON and a forged
// entry hash must refuse by name with no rows and
// no lines (no half-finished cross-check). Any
// stage outside its expected named outcome exits
// nonzero (2 refusal, 3 self-check). Simulation
// model only: no real vsync / GPU / audio device
// (NOT_VERIFIED), carrier 0/4, template 0/7, READY
// NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_multi_localized_audit_cross_check_demo.cpp
//   -pthread
//   -o /tmp/m10_multi_localized_audit_cross_check_demo
// Usage: m10_multi_localized_audit_cross_check_demo
//   [temp-dir] (default: fresh temp dir, removed
//   on exit; explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance32.h"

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
               "M10_MULTI_LOCALIZED_CROSS_CHECK_DEMO_FAILED:"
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
bool replace_once(std::string& text, const std::string& from,
                  const std::string& to) {
  const std::size_t at = text.find(from);
  if (at == std::string::npos) return false;
  text.replace(at, from.size(), to);
  return true;
}
}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_adv32_multi_cross_demo";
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
  const bool want_match[5] = {false, true, false, true,
                              true};
  if (chain.audit.size() != 5)
    return check_failed("audit row count drift");
  for (std::size_t i = 0; i < chain.audit.size(); ++i)
    if (chain.audit[i].matches != want_match[i])
      return check_failed("audit match pattern drift");
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(dir);
  if (!after.ok() || after.hash != chain.clean.hash)
    return check_failed("restored directory not clean");

  // Advance31 multi-localized audit JSON.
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
      audit.mismatched != 2 || audit.unaffected != 3)
    return check_failed("audit json shape drift");

  // Full-chain cross-check (audit render + index
  // cross-check in one call) and the explicit
  // audit+export overload must agree exactly.
  const AvOffsetSvgBatchMultiLocalizedCrossCheck cross =
      cross_check_av_offset_svg_batch_multi_localized_audit_index(
          chain);
  if (!cross.ok()) return refuse(cross.error);
  const AvOffsetSvgBatchMultiLocalizedCrossCheck cross2 =
      cross_check_av_offset_svg_batch_multi_localized_audit_index(
          audit, chain.exported);
  if (!cross2.ok()) return refuse(cross2.error);
  for (const std::string& line : cross.lines)
    std::printf("%s\n", line.c_str());
  if (cross.document_count != 5 || cross.rows.size() != 5 ||
      cross.hash_checked != 5 || cross.peak_checked != 5 ||
      cross.mismatched != 2 || cross.unaffected != 3 ||
      cross.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero"}) ||
      cross.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2}) ||
      cross.tamper_offsets != chain.tamper_offsets ||
      cross.total_bytes != chain.exported.total_bytes ||
      cross.verify_hash != chain.clean.hash ||
      cross2.hash != cross.hash ||
      cross2.lines != cross.lines)
    return check_failed("cross-check shape drift");
  const bool want_localized[5] = {true, false, true, false,
                                  false};
  for (std::size_t i = 0; i < cross.rows.size(); ++i) {
    const auto& row = cross.rows[i];
    if (row.index_position != static_cast<std::int64_t>(i) ||
        row.audit_match != want_match[i] ||
        row.localized != want_localized[i] ||
        row.hash != chain.exported.entries[i].hash ||
        row.bytes != chain.exported.entries[i].bytes ||
        row.peak_bucket_index !=
            chain.exported.entries[i].peak_bucket_index ||
        (row.localized &&
         row.tamper_offset !=
             chain.tamper_offsets[i == 0 ? 0 : 1]) ||
        (!row.localized && row.tamper_offset != -1))
      return check_failed("cross-check row drift");
  }

  // Forgery probes: each must refuse by name with
  // no rows and no lines.
  auto forged_audit =
      [&chain](const AvOffsetSvgBatchTwoTamperAuditJson& a,
               const char* needle, const char* what) {
        const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
            cross_check_av_offset_svg_batch_multi_localized_audit_index(
                a, chain.exported);
        if (c.ok() || !c.rows.empty() || !c.lines.empty() ||
            !contains(c.error, needle))
          return check_failed(what);
        std::printf("forged_refused: %s\n", c.error.c_str());
        return 0;
      };
  auto forged_export =
      [&audit](const AvOffsetSvgBatchExport& e,
               const char* needle, const char* what) {
        const AvOffsetSvgBatchMultiLocalizedCrossCheck c =
            cross_check_av_offset_svg_batch_multi_localized_audit_index(
                audit, e);
        if (c.ok() || !c.rows.empty() || !c.lines.empty() ||
            !contains(c.error, needle))
          return check_failed(what);
        std::printf("forged_refused: %s\n", c.error.c_str());
        return 0;
      };
  {
    auto a = audit;
    if (!replace_once(a.json,
                      "\"localized\":[{\"id\":"
                      "\"drift_plus300\"",
                      "\"localized\":[{\"id\":"
                      "\"drift_forged\""))
      return check_failed("probe setup: localized id");
    if (int rc = forged_audit(a, "LOCALIZED_MISMATCH",
                              "forged localized id"))
      return rc;
  }
  {
    auto a = audit;
    if (!replace_once(
            a.json,
            "\"tamper_offset\":" +
                std::to_string(chain.tamper_offsets[0]),
            "\"tamper_offset\":999999999"))
      return check_failed("probe setup: tamper offset");
    if (int rc = forged_audit(a, "LOCALIZED_MISMATCH",
                              "forged tamper offset"))
      return rc;
  }
  {
    auto a = audit;
    if (!replace_once(a.json, "\"match\":false",
                      "\"match\":true"))
      return check_failed("probe setup: match flag");
    if (int rc = forged_audit(
            a, "AUDIT_MATCH_FLAG_INCONSISTENT",
            "forged match flag"))
      return rc;
  }
  {
    auto a = audit;
    if (!replace_once(a.json, "\"mismatched\":2",
                      "\"mismatched\":1"))
      return check_failed("probe setup: counts");
    if (int rc = forged_audit(a, "MISMATCH_COUNT_MISMATCH",
                              "forged counts"))
      return rc;
  }
  {
    auto a = audit;
    if (!replace_once(a.json, "\"real_gpu\":"
                              "\"NOT_VERIFIED\"}",
                      "\"real_gpu\":\"VERIFIED\"}"))
      return check_failed("probe setup: real_gpu");
    if (int rc = forged_audit(a, "REAL_GPU_CLAIM",
                              "forged real_gpu claim"))
      return rc;
  }
  {
    auto a = audit;
    a.hash ^= 1u;
    if (int rc = forged_audit(a, "AUDIT_HASH_DRIFT",
                              "stale audit hash"))
      return rc;
  }
  {
    auto e = chain.exported;
    const std::size_t at = e.index_json.find("\"peak_ms\":");
    if (at == std::string::npos)
      return check_failed("probe setup: peak_ms");
    std::size_t digit = e.index_json.find('.', at);
    if (digit == std::string::npos)
      return check_failed("probe setup: peak digit");
    ++digit;
    e.index_json[digit] =
        e.index_json[digit] == '9'
            ? '0'
            : static_cast<char>(e.index_json[digit] + 1);
    if (int rc = forged_export(e, "PEAK_MISMATCH",
                               "forged index peak"))
      return rc;
  }
  {
    auto e = chain.exported;
    if (!replace_once(
            e.index_json,
            "\"total_bytes\":" +
                std::to_string(chain.exported.total_bytes),
            "\"total_bytes\":1"))
      return check_failed("probe setup: total_bytes");
    if (int rc = forged_export(e, "TOTAL_BYTES_MISMATCH",
                               "forged total_bytes"))
      return rc;
  }
  {
    auto e = chain.exported;
    e.entries[1].hash ^= 1u;
    if (int rc = forged_export(e, "HASH_MISMATCH",
                               "forged entry hash"))
      return rc;
  }

  std::printf(
      "M10_MULTI_LOCALIZED_CROSS_CHECK_DEMO_OK documents=5 "
      "stages=9 localized_count=2 "
      "localized_ids=drift_plus300,drift_zero "
      "localized_index_positions=0,2 "
      "tamper_offsets=%lld,%lld mismatched=2 unaffected=3 "
      "hash_checked=5 peak_checked=5 total_bytes=%lld "
      "json_bytes=%zu audit_hash=%016llx "
      "cross_hash=%016llx forgery_probes=9 "
      "peak_bucket_index_rederived=false "
      "real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(cross.tamper_offsets[0]),
      static_cast<long long>(cross.tamper_offsets[1]),
      static_cast<long long>(cross.total_bytes),
      audit.json.size(),
      static_cast<unsigned long long>(audit.hash),
      static_cast<unsigned long long>(cross.hash));
  return 0;
}
