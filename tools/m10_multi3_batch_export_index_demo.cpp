// Shuttleforge M10 multi3 batch export index demo
// (advance38, 2026-12-26): five 65s full-film
// peak-annotated documents through
// run_av_offset_svg_batch_multi3_batch_export_
// index(): the advance37 thirteen-stage chain
// (export -> index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 -> restore_x3 ->
// verify_restored -> audit_multi ->
// cross_check_artifacts -> reverify ->
// audit_json_export -> audit_json_cross_check),
// then batch_export (the same multi-document batch
// exported to a second directory), batch_index_
// json (its index JSON, schema weftforge.m10_svg_
// batch_index.v1, read back from disk) and
// batch_index_cross_check (every batch entry
// against the chain's exported entries, localized
// ids at their index positions, and the index
// bytes field by field with no struct trusted for
// the JSON side: schema, fixed key order,
// document_count/total_bytes, every document entry
// in order, NOT_VERIFIED tail, byte equality with
// the batch export and the chain index; sixteen
// stages, mismatched=3, unaffected=2). Probes:
// forged index schema, swapped key order, forged
// counts, forged entry id/hash, forged tail and a
// forged batch entry refuse by name through the
// cross-check overload with no lines, no stages
// and no index JSON (no half product); exporting
// into the chain directory and duplicate/two
// tamper ids refuse through the one-call chain.
// Any stage outside its expected named outcome
// exits nonzero (2 refusal, 3 self-check).
// Simulation model only: no real vsync / GPU /
// audio device (NOT_VERIFIED), carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_multi3_batch_export_index_demo.cpp
//   -pthread -o /tmp/m10_multi3_batch_export_index_demo
// Usage: m10_multi3_batch_export_index_demo
//   [temp-dir] (default: fresh temp dir, removed on
//   exit; explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance38.h"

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
               "M10_MULTI3_BATCH_EXPORT_INDEX_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_MULTI3_BATCH_EXPORT_INDEX_DEMO_CHECK_"
               "FAILED:%s\n",
               what);
  return 3;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
bool contains(const std::string& hay,
              const std::string& needle) {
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
          "wf_adv38_multi3_batch_export_index_demo";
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
  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchMulti3BatchExportIndex r =
      run_av_offset_svg_batch_multi3_batch_export_index(
          chain_items(), chain_dir, batch_dir, cfg);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.index_json.c_str());
  if (r.stages !=
          av_offset_svg_batch_multi3_batch_export_index_stages() ||
      r.stages.size() != 16 || r.full.stages.size() != 13 ||
      r.document_count != 5 ||
      r.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero",
                                    "drift_minus75"}) ||
      r.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2, 4}) ||
      r.mismatched != 3 || r.unaffected != 2 ||
      !r.full.ok() || !r.batch.ok() ||
      r.index_json != r.batch.index_json ||
      r.index_json !=
          r.full.chain.full.chain.exported.index_json ||
      r.index_hash !=
          advance20_detail::fnv1a(r.index_json) ||
      r.batch_hash != r.batch.hash ||
      r.audit_hash != r.full.audit_hash ||
      r.verify_hash != r.full.verify_hash ||
      r.total_bytes != r.full.total_bytes ||
      r.total_bytes != r.batch.total_bytes ||
      !contains(r.tamper_error,
                "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                "drift_plus300") ||
      r.index_json.rfind(
          "{\"schema\":\"weftforge.m10_svg_batch_index."
          "v1\",",
          0) != 0 ||
      !contains(r.index_json, "\"document_count\":5,") ||
      !contains(r.index_json,
                "\"total_bytes\":" +
                    std::to_string(r.total_bytes) + ",") ||
      !contains(r.index_json,
                "],\"real_gpu\":\"NOT_VERIFIED\"}\n"))
    return check_failed("multi3 batch export index drift");
  // Fixed key order + every document entry, read
  // from the exported index bytes.
  {
    const char* keys[] = {"\"schema\":",
                          "\"document_count\":",
                          "\"total_bytes\":",
                          "\"documents\":",
                          "\"real_gpu\":"};
    std::size_t at = 0;
    for (const char* key : keys) {
      const std::size_t found = r.index_json.find(key, at);
      if (found == std::string::npos)
        return check_failed("index json key order drift");
      at = found + std::string(key).size();
    }
  }
  for (std::size_t i = 0; i < r.batch.entries.size(); ++i) {
    const AvOffsetSvgBatchEntry& e = r.batch.entries[i];
    if (!contains(r.index_json,
                  "{\"id\":\"" + e.id + "\",\"file\":\"" +
                      e.file_name + "\",\"bytes\":" +
                      std::to_string(e.bytes) + ",") ||
        !fs::exists(batch_dir / e.file_name))
      return check_failed("batch entry/index drift");
  }
  for (std::size_t k = 0; k < 3; ++k)
    if (r.batch
            .entries[static_cast<std::size_t>(
                r.localized_index_positions[k])]
            .id != r.localized_ids[k])
      return check_failed("localized index position drift");
  if (!fs::exists(batch_dir / "index.json"))
    return check_failed("batch index file missing");
  // Chain directory restored; batch directory
  // verifies clean; cross-check overload agrees.
  const AvOffsetSvgBatchVerification chain_after =
      verify_av_offset_svg_batch(chain_dir);
  if (!chain_after.ok() || chain_after.hash != r.verify_hash)
    return check_failed("chain directory not restored");
  const AvOffsetSvgBatchVerification batch_after =
      verify_av_offset_svg_batch(batch_dir);
  if (!batch_after.ok() || batch_after.hash != r.verify_hash)
    return check_failed("batch directory not clean");
  const AvOffsetSvgBatchMulti3BatchExportIndex again =
      cross_check_av_offset_svg_batch_multi3_batch_export_index(
          r.full, r.batch, r.index_json);
  if (!again.ok() || again.hash != r.hash ||
      again.lines != r.lines || again.stages != r.stages ||
      again.index_json != r.index_json)
    return check_failed("cross-check overload drift");
  std::printf(
      "cross_check_overload_agrees hash=%016llx stages=16\n",
      static_cast<unsigned long long>(again.hash));

  // Forgery probes through the cross-check overload:
  // named refusal, no lines, no stages, no index
  // JSON (no half product), directories untouched.
  auto forged = [&r, &chain_dir](
                    const AvOffsetSvgBatchExport& batch,
                    const std::string& json,
                    const char* needle, const char* what) {
    const AvOffsetSvgBatchMulti3BatchExportIndex bad =
        cross_check_av_offset_svg_batch_multi3_batch_export_index(
            r.full, batch, json);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.index_json.empty() ||
        bad.hash != 0 || !contains(bad.error, needle))
      return check_failed(what);
    const AvOffsetSvgBatchVerification clean =
        verify_av_offset_svg_batch(chain_dir);
    if (!clean.ok() || clean.hash != r.verify_hash)
      return check_failed("directory touched by probe");
    std::printf("forged_refused: %s\n", bad.error.c_str());
    return 0;
  };
  {
    std::string json = r.index_json;  // forged schema
    if (!replace_once(json, "m10_svg_batch_index.v1",
                      "m10_svg_batch_index.v2"))
      return check_failed("probe setup: schema");
    if (int rc = forged(r.batch, json, "INDEX_SCHEMA_MISMATCH",
                        "forged schema"))
      return rc;
  }
  {
    std::string json = r.index_json;  // swapped key order
    const std::string from =
        "\"document_count\":5,\"total_bytes\":" +
        std::to_string(r.total_bytes);
    const std::string to =
        "\"total_bytes\":" + std::to_string(r.total_bytes) +
        ",\"document_count\":5";
    if (!replace_once(json, from, to))
      return check_failed("probe setup: key order");
    if (int rc = forged(r.batch, json, "INDEX_KEY_ORDER_DRIFT",
                        "swapped key order"))
      return rc;
  }
  {
    std::string json = r.index_json;  // forged counts
    if (!replace_once(json, "\"document_count\":5",
                      "\"document_count\":4"))
      return check_failed("probe setup: counts");
    if (int rc = forged(r.batch, json, "INDEX_COUNTS_MISMATCH",
                        "forged counts"))
      return rc;
  }
  {
    std::string json = r.index_json;  // forged entry id
    if (!replace_once(json, "\"id\":\"drift_zero\"",
                      "\"id\":\"drift_zer0\""))
      return check_failed("probe setup: entry id");
    if (int rc = forged(r.batch, json, "INDEX_ENTRY_MISMATCH",
                        "forged entry id"))
      return rc;
  }
  {
    std::string json = r.index_json;  // forged entry hash
    const std::size_t at = json.find("\"hash\":\"");
    if (at == std::string::npos)
      return check_failed("probe setup: entry hash");
    json[at + 8] = json[at + 8] == '0' ? '1' : '0';
    if (int rc = forged(r.batch, json, "INDEX_ENTRY_MISMATCH",
                        "forged entry hash"))
      return rc;
  }
  {
    std::string json = r.index_json;  // forged tail
    if (!replace_once(json, "\"real_gpu\":\"NOT_VERIFIED\"",
                      "\"real_gpu\":\"VERIFIED\""))
      return check_failed("probe setup: tail");
    if (int rc = forged(r.batch, json, "INDEX_TAIL_MISMATCH",
                        "forged tail"))
      return rc;
  }
  {
    AvOffsetSvgBatchExport batch = r.batch;  // forged entry
    batch.entries[2].bytes += 1;
    if (int rc = forged(batch, r.index_json,
                        "BATCH_ENTRY_DISAGREE",
                        "forged batch entry"))
      return rc;
  }
  // One-call probes: batch export into the chain
  // directory (no clobber) and tamper-config
  // forgeries refuse with no half product.
  {
    const fs::path probe_dir =
        fs::temp_directory_path() / "wf_adv38_multi3_same_dir";
    std::error_code ec;
    fs::remove_all(probe_dir, ec);
    const AvOffsetSvgBatchMulti3BatchExportIndex bad =
        run_av_offset_svg_batch_multi3_batch_export_index(
            chain_items(), probe_dir, probe_dir, cfg);
    const AvOffsetSvgBatchVerification clean =
        verify_av_offset_svg_batch(probe_dir);
    fs::remove_all(probe_dir, ec);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.index_json.empty() ||
        !contains(bad.error, "BATCH_EXPORT_REFUSED") ||
        !contains(bad.error, "TARGET_EXISTS") || !clean.ok())
      return check_failed("same-dir batch not refused");
    std::printf("same_dir_refused: %s\n", bad.error.c_str());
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
        ("wf_adv38_multi3_probe_chain_" + ids[1]);
    const fs::path probe_batch =
        fs::temp_directory_path() /
        ("wf_adv38_multi3_probe_batch_" + ids[1]);
    std::error_code ec;
    fs::remove_all(probe_chain, ec);
    fs::remove_all(probe_batch, ec);
    AvOffsetSvgBatchThreeTamperConfig bad_cfg;
    bad_cfg.tamper_ids = ids;
    const AvOffsetSvgBatchMulti3BatchExportIndex bad =
        run_av_offset_svg_batch_multi3_batch_export_index(
            chain_items(), probe_chain, probe_batch, bad_cfg);
    const bool batch_index_left =
        fs::exists(probe_batch / "index.json");
    fs::remove_all(probe_chain, ec);
    fs::remove_all(probe_batch, ec);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.index_json.empty() ||
        batch_index_left ||
        !contains(bad.error, "FULLCHAIN_AUDIT_JSON_REFUSED"))
      return check_failed("tamper config not refused");
    std::printf("tamper_config_refused: %s\n",
                bad.error.c_str());
  }

  std::printf(
      "M10_MULTI3_BATCH_EXPORT_INDEX_DEMO_OK documents=5 "
      "stages=16 stage_list=export,index,verify_clean,"
      "tamper_x3,verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check,"
      "batch_export,batch_index_json,"
      "batch_index_cross_check "
      "document_ids=drift_plus300,drift_minus200,"
      "drift_zero,drift_plus150,drift_minus75 "
      "index_schema=weftforge.m10_svg_batch_index.v1 "
      "index_key_order=fixed index_bytes=%zu "
      "index_bytes_equal_batch=true "
      "index_bytes_equal_chain=true "
      "localized_ids=drift_plus300,drift_zero,"
      "drift_minus75 localized_index_positions=0,2,4 "
      "tamper_offsets=%lld,%lld,%lld mismatched=3 "
      "unaffected=2 total_bytes=%lld verify_hash=%016llx "
      "audit_hash=%016llx index_hash=%016llx "
      "batch_hash=%016llx artifacts_trusted_structs=false "
      "peak_bucket_index_rederived=false "
      "real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      r.index_json.size(),
      static_cast<long long>(r.tamper_offsets[0]),
      static_cast<long long>(r.tamper_offsets[1]),
      static_cast<long long>(r.tamper_offsets[2]),
      static_cast<long long>(r.total_bytes),
      static_cast<unsigned long long>(r.verify_hash),
      static_cast<unsigned long long>(r.audit_hash),
      static_cast<unsigned long long>(r.index_hash),
      static_cast<unsigned long long>(r.batch_hash));
  return 0;
}
