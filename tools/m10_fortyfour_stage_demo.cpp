// Shuttleforge M10 multi3 forty-four-stage batch
// index audit export-full demo (advance52 B group,
// 2026-12-26): five 65s full-film peak-annotated
// documents through
// run_av_offset_svg_batch_multi3_fortytwo_stage_
// batch_index_audit_export_full_export(): the
// advance51 forty-two stages, then
// batch_index_audit_export_full_readback (the batch
// index audit export-full manifest JSON exported to
// its own directory and read back from disk) and
// batch_index_audit_export_full_cross_check
// (read-back manifest x prev-chain/audit/index/
// entries: handed manifest byte-equal to the
// manifest rebuilt from the held advance51 result,
// handed prev-chain bytes byte-equal to the
// advance51 chain manifest, handed audit/index
// bytes byte-equal to the audit/batch index
// exports, entries field by field, and the
// raw-artifacts cross-check with no struct trusted
// for the JSON side; forty-four stages,
// mismatched=3, unaffected=2). Probes: forged
// manifest count/stage-count, forged prev-chain,
// forged audit count/schema, forged index entry,
// empty artifacts, forged/swapped/dropped entries,
// an existing manifest target and bad tamper
// configs refuse by name with no lines, no stages
// and no JSON (no half product; the one-call run
// removes its own manifest on cross-check refusal).
// Simulation model only: no real vsync / GPU /
// audio device (NOT_VERIFIED), carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_fortyfour_stage_demo.cpp
//   -pthread -o /tmp/m10_fortyfour_demo
// Usage: m10_fortyfour_stage_demo [temp-dir]
//   (default: fresh temp dir, removed on exit;
//   explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance52_m9m10.h"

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
               "M10_FORTYTWO_STAGE_BATCH_INDEX_AUDIT_EXPORT_FULL_EXPORT_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_FORTYTWO_STAGE_BATCH_INDEX_AUDIT_EXPORT_FULL_EXPORT_DEMO_CHECK_"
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
          "wf_adv52_multi3_fortytwo_stage_batch_index_audit_export_full_demo";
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

  const fs::path chain_dir = dir / "chain";
  const fs::path batch_dir = dir / "batch";
  const fs::path audit_dir = dir / "audit";
  const fs::path index_dir = dir / "index";
  const fs::path export_dir = dir / "audit_export";
  const fs::path index_export_dir = dir / "index_export";
  const fs::path chain_export_dir = dir / "chain_export";
  const fs::path full_chain_export_dir =
      dir / "full_chain_export";
  const fs::path audit_full_chain_export_dir =
      dir / "audit_full_chain_export";
  const fs::path batch_index_chain_full_export_dir =
      dir / "batch_index_chain_full_export";
  const fs::path audit_chain_full_export_dir =
      dir / "audit_chain_full_export";
  const fs::path batch_index_export_chain_full_export_dir =
      dir / "batch_index_export_chain_full_export";
  const fs::path audit_export_chain_full_export_dir =
      dir / "audit_export_chain_full_export";
  const fs::path batch_index_chain_export_full_export_dir =
      dir / "batch_index_chain_export_full_export";
  const fs::path audit_chain_export_full_export_dir =
      dir / "audit_chain_export_full_export";
  const fs::path batch_index_audit_export_full_export_dir =
      dir / "batch_index_audit_export_full_export";
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport r =
      run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
          chain_items(), chain_dir, batch_dir, audit_dir,
          index_dir, export_dir, index_export_dir,
          chain_export_dir, full_chain_export_dir,
          audit_full_chain_export_dir,
          batch_index_chain_full_export_dir,
          audit_chain_full_export_dir,
          batch_index_export_chain_full_export_dir,
          audit_export_chain_full_export_dir,
          batch_index_chain_export_full_export_dir,
          audit_chain_export_full_export_dir,
          batch_index_audit_export_full_export_dir, cfg);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.audit_json.c_str());
  std::printf("%s", r.index_json.c_str());
  std::printf("%s", r.chain_json.c_str());
  if (r.stages !=
          av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export_stages() ||
      r.stages.size() != 44 || r.base.stages.size() != 42 ||
      r.stages[24] != "audit_chain_export_readback" ||
      r.stages[25] != "audit_chain_export_cross_check" ||
      r.stages[26] !=
          "batch_index_full_chain_export_readback" ||
      r.stages[27] !=
          "batch_index_full_chain_export_cross_check" ||
      r.stages[28] !=
          "audit_full_chain_export_readback" ||
      r.stages[29] !=
          "audit_full_chain_export_cross_check" ||
      r.stages[30] !=
          "batch_index_chain_full_export_readback" ||
      r.stages[31] !=
          "batch_index_chain_full_export_cross_check" ||
      r.stages[32] != "audit_chain_full_export_readback" ||
      r.stages[33] !=
          "audit_chain_full_export_cross_check" ||
      r.stages[34] !=
          "batch_index_export_chain_full_readback" ||
      r.stages[35] !=
          "batch_index_export_chain_full_cross_check" ||
      r.stages[36] != "audit_export_chain_full_readback" ||
      r.stages[37] !=
          "audit_export_chain_full_cross_check" ||
      r.stages[38] !=
          "batch_index_chain_export_full_readback" ||
      r.stages[39] !=
          "batch_index_chain_export_full_cross_check" ||
      r.stages[40] !=
          "audit_chain_export_full_readback" ||
      r.stages[41] !=
          "audit_chain_export_full_cross_check" ||
      r.stages[42] !=
          "batch_index_audit_export_full_readback" ||
      r.stages.back() !=
          "batch_index_audit_export_full_cross_check" ||
      r.document_count != 5 ||
      r.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero",
                                    "drift_minus75"}) ||
      r.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2, 4}) ||
      r.mismatched != 3 || r.unaffected != 2 ||
      r.hash_checked != 5 || r.peak_checked != 5 ||
      !r.base.ok() || !r.cross.ok() ||
      r.prev_chain_json != r.base.chain_json ||
      r.prev_chain_hash != r.base.chain_hash ||
      r.audit_json != r.base.audit_json ||
      r.index_json != r.base.index_json ||
      r.audit_hash != advance20_detail::fnv1a(r.audit_json) ||
      r.chain_hash != advance20_detail::fnv1a(r.chain_json) ||
      r.chain_json !=
          build_av_offset_svg_batch_multi3_batch_index_audit_export_full_manifest(
              r.base) ||
      r.index_hash != r.base.index_hash ||
      r.batch_hash != r.base.batch_hash ||
      r.verify_hash != r.base.verify_hash ||
      r.total_bytes != r.base.total_bytes ||
      !contains(r.tamper_error,
                "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                "drift_plus300") ||
      !fs::exists(audit_dir / "audit.json") ||
      !fs::exists(batch_dir / "index.json") ||
      !fs::exists(index_dir / "index.json") ||
      !fs::exists(export_dir / "audit.json") ||
      !fs::exists(index_export_dir / "index.json") ||
      !fs::exists(chain_export_dir / "chain.json") ||
      !fs::exists(full_chain_export_dir /
                  "full_chain.json") ||
      !fs::exists(audit_full_chain_export_dir /
                  "audit_full_chain.json") ||
      !fs::exists(batch_index_chain_full_export_dir /
                  "batch_index_chain_full.json") ||
      !fs::exists(audit_chain_full_export_dir /
                  "audit_chain_full.json") ||
      !fs::exists(batch_index_export_chain_full_export_dir /
                  "batch_index_export_chain_full.json") ||
      !fs::exists(audit_export_chain_full_export_dir /
                  "audit_export_chain_full.json") ||
      !fs::exists(batch_index_chain_export_full_export_dir /
                  "batch_index_chain_export_full.json") ||
      !fs::exists(audit_chain_export_full_export_dir /
                  "audit_chain_export_full.json") ||
      !fs::exists(batch_index_audit_export_full_export_dir /
                  "batch_index_audit_export_full.json"))
    return check_failed("fortyfour-stage batch index audit export-full "
                        "full chain drift");
  for (const AvOffsetSvgBatchEntry& e :
       r.base.base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries)
    if (!fs::exists(batch_dir / e.file_name))
      return check_failed("batch entry file missing");
  const AvOffsetSvgBatchVerification chain_after =
      verify_av_offset_svg_batch(chain_dir);
  if (!chain_after.ok() || chain_after.hash != r.verify_hash)
    return check_failed("chain directory not restored");
  const AvOffsetSvgBatchVerification batch_after =
      verify_av_offset_svg_batch(batch_dir);
  if (!batch_after.ok() || batch_after.hash != r.verify_hash)
    return check_failed("batch directory not clean");
  const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport again =
      cross_check_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
          r.base, r.chain_json, r.prev_chain_json,
          r.audit_json, r.index_json,
          r.base.base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries);
  if (!again.ok() || again.hash != r.hash ||
      again.lines != r.lines || again.stages != r.stages ||
      again.chain_json != r.chain_json ||
      again.prev_chain_json != r.prev_chain_json ||
      again.audit_json != r.audit_json ||
      again.index_json != r.index_json)
    return check_failed("cross-check overload drift");
  std::printf(
      "cross_check_overload_agrees hash=%016llx stages=44\n",
      static_cast<unsigned long long>(again.hash));

  // Forgery probes through the cross-check overload:
  // named refusal, no lines, no stages, no JSON (no
  // half product), directories untouched.
  auto forged = [&r, &chain_dir](
                    const std::string& chain_json,
                    const std::string& prev_chain_json,
                    const std::string& audit_json,
                    const std::string& index_json,
                    const std::vector<AvOffsetSvgBatchEntry>&
                        entries,
                    const char* needle, const char* what) {
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport bad =
        cross_check_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
            r.base, chain_json, prev_chain_json,
            audit_json, index_json, entries);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.chain_json.empty() ||
        !bad.prev_chain_json.empty() ||
        !bad.audit_json.empty() ||
        !bad.index_json.empty() || bad.hash != 0 ||
        !contains(bad.error, needle))
      return check_failed(what);
    const AvOffsetSvgBatchVerification clean =
        verify_av_offset_svg_batch(chain_dir);
    if (!clean.ok() || clean.hash != r.verify_hash)
      return check_failed("directory touched by probe");
    std::printf("forged_refused: %s\n", bad.error.c_str());
    return 0;
  };
  const std::vector<AvOffsetSvgBatchEntry> entries =
      r.base.base.base.base.base.base.base.base.base.base.base.base.base.base.batch.entries;
  {
    std::string json = r.chain_json;  // forged count
    if (!replace_once(json, "\"document_count\": 5",
                      "\"document_count\": 4"))
      return check_failed("probe setup: chain count");
    if (int rc = forged(json, r.prev_chain_json, r.audit_json,
                        r.index_json,
                        entries, "CHAIN_BYTES_DISAGREE",
                        "forged chain count"))
      return rc;
  }
  {
    std::string json = r.chain_json;  // forged stages
    if (!replace_once(json, "\"stage_count\": 44",
                      "\"stage_count\": 40"))
      return check_failed("probe setup: chain stages");
    if (int rc = forged(json, r.prev_chain_json, r.audit_json,
                        r.index_json,
                        entries, "CHAIN_BYTES_DISAGREE",
                        "forged chain stage count"))
      return rc;
  }
  {
    std::string json = r.prev_chain_json;  // forged prev
    if (!replace_once(json, "\"stage_count\": 42",
                      "\"stage_count\": 38"))
      return check_failed("probe setup: prev stages");
    if (int rc = forged(r.chain_json, json, r.audit_json,
                        r.index_json, entries,
                        "PREV_CHAIN_BYTES_DISAGREE",
                        "forged prev chain"))
      return rc;
  }
  if (int rc = forged(r.chain_json, "", r.audit_json,
                      r.index_json, entries,
                      "ARTIFACT_EMPTY", "empty prev chain"))
    return rc;
  if (int rc = forged("", r.prev_chain_json, r.audit_json,
                      r.index_json,
                      entries, "ARTIFACT_EMPTY",
                      "empty chain"))
    return rc;
  {
    std::string json = r.audit_json;  // forged count
    if (!replace_once(json, "\"document_count\":5",
                      "\"document_count\":4"))
      return check_failed("probe setup: audit count");
    if (int rc = forged(r.chain_json, r.prev_chain_json, json,
                        r.index_json, entries,
                        "AUDIT_BYTES_DISAGREE",
                        "forged audit count"))
      return rc;
  }
  {
    std::string json = r.audit_json;  // forged schema
    if (!replace_once(json, "multi3", "multi9"))
      return check_failed("probe setup: audit schema");
    if (int rc = forged(r.chain_json, r.prev_chain_json, json,
                        r.index_json, entries,
                        "AUDIT_BYTES_DISAGREE",
                        "forged audit schema"))
      return rc;
  }
  {
    std::string json = r.index_json;  // forged entry id
    if (!replace_once(json, "\"id\":\"drift_zero\"",
                      "\"id\":\"drift_zer0\""))
      return check_failed("probe setup: index entry");
    if (int rc = forged(r.chain_json, r.prev_chain_json,
                        r.audit_json, json, entries,
                        "INDEX_BYTES_DISAGREE",
                        "forged index entry"))
      return rc;
  }
  if (int rc = forged(r.chain_json, r.prev_chain_json, "",
                      r.index_json, entries,
                      "ARTIFACT_EMPTY", "empty audit"))
    return rc;
  {
    std::vector<AvOffsetSvgBatchEntry> bad_entries = entries;
    bad_entries[2].bytes += 1;  // forged entry struct
    if (int rc = forged(r.chain_json, r.prev_chain_json,
                        r.audit_json, r.index_json,
                        bad_entries, "ENTRY_DISAGREE",
                        "forged entry"))
      return rc;
  }
  {
    std::vector<AvOffsetSvgBatchEntry> bad_entries = entries;
    std::swap(bad_entries[0], bad_entries[2]);
    if (int rc = forged(r.chain_json, r.prev_chain_json,
                        r.audit_json, r.index_json,
                        bad_entries, "ENTRY_DISAGREE",
                        "swapped entries"))
      return rc;
  }
  {
    std::vector<AvOffsetSvgBatchEntry> bad_entries = entries;
    bad_entries.pop_back();  // dropped entry
    if (int rc = forged(r.chain_json, r.prev_chain_json,
                        r.audit_json, r.index_json,
                        bad_entries, "ENTRIES_SHAPE",
                        "dropped entry"))
      return rc;
  }
  // One-call probes: existing manifest target (no
  // clobber) and tamper-config forgeries refuse with
  // no half product.
  {
    const fs::path probe = fs::temp_directory_path() /
                           "wf_adv52_multi3_batch_index_chain_export_full_exists";
    std::error_code ec;
    fs::remove_all(probe, ec);
    fs::create_directories(probe / "full_chain_export", ec);
    fs::create_directories(
        probe / "audit_full_chain_export", ec);
    fs::create_directories(
        probe / "batch_index_chain_full_export", ec);
    fs::create_directories(
        probe / "audit_chain_full_export", ec);
    fs::create_directories(
        probe / "audit_export_chain_full_export", ec);
    fs::create_directories(
        probe / "batch_index_chain_export_full_export", ec);
    fs::create_directories(
        probe / "audit_chain_export_full_export", ec);
    fs::create_directories(
        probe / "batch_index_audit_export_full_export", ec);
    {
      std::ofstream pre(probe / "batch_index_audit_export_full_export" /
                        "batch_index_audit_export_full.json");
      pre << "{}\n";
    }
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport bad =
        run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
            chain_items(), probe / "chain", probe / "batch",
            probe / "audit", probe / "index",
            probe / "audit_export", probe / "index_export",
            probe / "chain_export",
            probe / "full_chain_export",
            probe / "audit_full_chain_export",
            probe / "batch_index_chain_full_export",
            probe / "audit_chain_full_export",
            probe / "batch_index_export_chain_full_export",
            probe / "audit_export_chain_full_export",
            probe / "batch_index_chain_export_full_export",
            probe / "audit_chain_export_full_export",
            probe / "batch_index_audit_export_full_export", cfg);
    const bool pre_left =
        fs::exists(probe / "batch_index_audit_export_full_export" /
                   "batch_index_audit_export_full.json");
    fs::remove_all(probe, ec);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.chain_json.empty() ||
        !contains(bad.error, "CHAIN_EXPORT_TARGET_EXISTS") ||
        !pre_left)
      return check_failed("existing manifest target not refused");
    std::printf("chain_target_exists_refused: %s\n",
                bad.error.c_str());
  }
  for (const auto& ids :
       {std::vector<std::string>{"drift_zero",
                                 "drift_plus300"},
        std::vector<std::string>{"drift_zero", "drift_zero",
                                 "drift_plus300"},
        std::vector<std::string>{"drift_zero", "drift_nope",
                                 "drift_plus300"}}) {
    const fs::path probe_chain =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_chain_" + ids[1]);
    const fs::path probe_batch =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_batch_" + ids[1]);
    const fs::path probe_audit =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_audit_" + ids[1]);
    const fs::path probe_index =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_index_" + ids[1]);
    const fs::path probe_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_export_" + ids[1]);
    const fs::path probe_index_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_index_export_" + ids[1]);
    const fs::path probe_chain_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_chain_export_" + ids[1]);
    const fs::path probe_full_chain_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_full_chain_export_" +
         ids[1]);
    const fs::path probe_audit_full_chain_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_audit_full_chain_export_" +
         ids[1]);
    const fs::path probe_batch_index_chain_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_batch_index_chain_full_"
         "export_" +
         ids[1]);
    const fs::path probe_audit_chain_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_audit_chain_full_export_" +
         ids[1]);
    const fs::path probe_batch_index_export_chain_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_batch_index_export_chain_"
         "full_export_" +
         ids[1]);
    const fs::path probe_audit_export_chain_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_audit_export_chain_full_"
         "export_" +
         ids[1]);
    const fs::path probe_batch_index_chain_export_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_batch_index_chain_export_"
         "full_export_" +
         ids[1]);
    const fs::path probe_audit_chain_export_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_audit_chain_export_full_"
         "export_" +
         ids[1]);
    const fs::path probe_batch_index_audit_export_full_export =
        fs::temp_directory_path() /
        ("wf_adv52_multi3_probe_batch_index_audit_export_"
         "full_export_" +
         ids[1]);
    std::error_code ec;
    fs::remove_all(probe_chain, ec);
    fs::remove_all(probe_batch, ec);
    fs::remove_all(probe_audit, ec);
    fs::remove_all(probe_index, ec);
    fs::remove_all(probe_export, ec);
    fs::remove_all(probe_index_export, ec);
    fs::remove_all(probe_chain_export, ec);
    fs::remove_all(probe_full_chain_export, ec);
    fs::remove_all(probe_audit_full_chain_export, ec);
    fs::remove_all(probe_batch_index_chain_full_export, ec);
    fs::remove_all(probe_audit_chain_full_export, ec);
    fs::remove_all(probe_batch_index_export_chain_full_export, ec);
    fs::remove_all(probe_audit_export_chain_full_export, ec);
    fs::remove_all(probe_batch_index_chain_export_full_export, ec);
    fs::remove_all(probe_audit_chain_export_full_export, ec);
    fs::remove_all(probe_batch_index_audit_export_full_export, ec);
    AvOffsetSvgBatchThreeTamperConfig bad_cfg;
    bad_cfg.tamper_ids = ids;
    const AvOffsetSvgBatchMulti3FortyTwoStageBatchIndexAuditExportFullExport bad =
        run_av_offset_svg_batch_multi3_fortytwo_stage_batch_index_audit_export_full_export(
            chain_items(), probe_chain, probe_batch,
            probe_audit, probe_index, probe_export,
            probe_index_export, probe_chain_export,
            probe_full_chain_export,
            probe_audit_full_chain_export,
            probe_batch_index_chain_full_export,
            probe_audit_chain_full_export,
            probe_batch_index_export_chain_full_export,
            probe_audit_export_chain_full_export,
            probe_batch_index_chain_export_full_export,
            probe_audit_chain_export_full_export,
            probe_batch_index_audit_export_full_export, bad_cfg);
    const bool audit_left =
        fs::exists(probe_export / "audit.json") ||
        fs::exists(probe_index_export / "index.json") ||
        fs::exists(probe_chain_export / "chain.json") ||
        fs::exists(probe_full_chain_export /
                   "full_chain.json") ||
        fs::exists(probe_audit_full_chain_export /
                   "audit_full_chain.json") ||
        fs::exists(probe_batch_index_chain_full_export /
                   "batch_index_chain_full.json") ||
        fs::exists(probe_audit_chain_full_export /
                   "audit_chain_full.json") ||
        fs::exists(probe_batch_index_export_chain_full_export /
                   "batch_index_export_chain_full.json") ||
        fs::exists(probe_audit_export_chain_full_export /
                   "audit_export_chain_full.json") ||
        fs::exists(probe_batch_index_chain_export_full_export /
                   "batch_index_chain_export_full.json") ||
        fs::exists(probe_audit_chain_export_full_export /
                   "audit_chain_export_full.json") ||
        fs::exists(probe_batch_index_audit_export_full_export /
                   "batch_index_audit_export_full.json");
    fs::remove_all(probe_chain, ec);
    fs::remove_all(probe_batch, ec);
    fs::remove_all(probe_audit, ec);
    fs::remove_all(probe_index, ec);
    fs::remove_all(probe_export, ec);
    fs::remove_all(probe_index_export, ec);
    fs::remove_all(probe_chain_export, ec);
    fs::remove_all(probe_full_chain_export, ec);
    fs::remove_all(probe_audit_full_chain_export, ec);
    fs::remove_all(probe_batch_index_chain_full_export, ec);
    fs::remove_all(probe_audit_chain_full_export, ec);
    fs::remove_all(probe_batch_index_export_chain_full_export, ec);
    fs::remove_all(probe_audit_export_chain_full_export, ec);
    fs::remove_all(probe_batch_index_chain_export_full_export, ec);
    fs::remove_all(probe_audit_chain_export_full_export, ec);
    fs::remove_all(probe_batch_index_audit_export_full_export, ec);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.chain_json.empty() ||
        audit_left ||
        !contains(bad.error, "BATCH_INDEX_AUDIT_EXPORT_REFUSED"))
      return check_failed("tamper config not refused");
    std::printf("tamper_config_refused: %s\n",
                bad.error.c_str());
  }

  std::printf(
      "M10_FORTYTWO_STAGE_BATCH_INDEX_AUDIT_EXPORT_FULL_EXPORT_DEMO_OK documents=5 "
      "stages=44 base_stages=42 stage_list=export,index,verify_clean,"
      "tamper_x3,verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check,"
      "batch_export,batch_index_json,"
      "batch_index_cross_check,audit_export,"
      "audit_index_entries_cross_check,batch_index_export,"
      "batch_index_audit_cross_check,audit_export_readback,"
      "audit_export_chain_cross_check,"
      "batch_index_export_readback,"
      "batch_index_export_chain_cross_check,"
      "audit_chain_export_readback,"
      "audit_chain_export_cross_check,"
      "batch_index_full_chain_export_readback,"
      "batch_index_full_chain_export_cross_check,"
      "audit_full_chain_export_readback,"
      "audit_full_chain_export_cross_check,"
      "batch_index_chain_full_export_readback,"
      "batch_index_chain_full_export_cross_check,"
      "audit_chain_full_export_readback,"
      "audit_chain_full_export_cross_check,"
      "batch_index_export_chain_full_readback,"
      "batch_index_export_chain_full_cross_check,"
      "audit_export_chain_full_readback,"
      "audit_export_chain_full_cross_check,"
      "batch_index_chain_export_full_readback,"
      "batch_index_chain_export_full_cross_check,"
      "audit_chain_export_full_readback,"
      "audit_chain_export_full_cross_check,"
      "batch_index_audit_export_full_readback,"
      "batch_index_audit_export_full_cross_check "
      "document_ids=drift_plus300,drift_minus200,"
      "drift_zero,drift_plus150,drift_minus75 "
      "chain_bytes=%zu chain_export_readback=true "
      "chain_bytes_equal_manifest=true "
      "prev_chain_bytes=%zu "
      "prev_chain_bytes_equal_advance51=true "
      "audit_bytes=%zu audit_export_readback=true "
      "audit_bytes_equal_export=true "
      "index_bytes=%zu index_bytes_equal_batch=true "
      "index_export_readback=true "
      "index_bytes_equal_export=true "
      "entries_checked=5 hash_checked=5 peak_checked=5 "
      "localized_ids=drift_plus300,drift_zero,"
      "drift_minus75 localized_index_positions=0,2,4 "
      "tamper_offsets=%lld,%lld,%lld mismatched=3 "
      "unaffected=2 total_bytes=%lld verify_hash=%016llx "
      "audit_hash=%016llx index_hash=%016llx "
      "batch_hash=%016llx chain_hash=%016llx "
      "prev_chain_hash=%016llx "
      "artifacts_trusted_structs=false "
      "peak_bucket_index_rederived=false "
      "real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      r.chain_json.size(), r.prev_chain_json.size(),
      r.audit_json.size(),
      r.index_json.size(),
      static_cast<long long>(r.tamper_offsets[0]),
      static_cast<long long>(r.tamper_offsets[1]),
      static_cast<long long>(r.tamper_offsets[2]),
      static_cast<long long>(r.total_bytes),
      static_cast<unsigned long long>(r.verify_hash),
      static_cast<unsigned long long>(r.audit_hash),
      static_cast<unsigned long long>(r.index_hash),
      static_cast<unsigned long long>(r.batch_hash),
      static_cast<unsigned long long>(r.chain_hash),
      static_cast<unsigned long long>(r.prev_chain_hash));
  return 0;
}
