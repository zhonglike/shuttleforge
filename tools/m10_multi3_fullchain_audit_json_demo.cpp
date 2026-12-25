// Shuttleforge M10 multi3 full-chain audit JSON
// demo (advance37, 2026-12-26): five 65s full-film
// peak-annotated documents through
// run_av_offset_svg_batch_multi3_fullchain_audit_
// json(): the advance36 eleven-stage chain (export
// -> index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 -> restore_x3 ->
// verify_restored -> audit_multi ->
// cross_check_artifacts -> reverify), then
// audit_json_export (re-export the audit_multi(3)
// JSON, schema wf.m10.svg_batch_tamper_audit_
// multi3.v1, from the three-tamper chain) and
// audit_json_cross_check (the JSON bytes crossed
// against the full-chain result with no struct
// trusted for the JSON side: schema, fixed key
// order, the three localized entries drift_plus300
// at 0 / drift_zero at 2 / drift_minus75 at 4 with
// their tamper offsets, document/localized/
// mismatched/unaffected counts, tamper_error,
// verify_hash, byte equality with the re-export;
// thirteen stages, mismatched=3, unaffected=2).
// Probes: forged schema, swapped key order, forged
// localized offset, forged counts, forged
// tamper_error and forged verify_hash refuse by
// name through the cross-check overload with no
// lines, no stages and no JSON (no half chain) and
// the directory left restored; duplicate/two
// tamper ids refuse through the one-call chain.
// Any stage outside its expected named outcome
// exits nonzero (2 refusal, 3 self-check).
// Simulation model only: no real vsync / GPU /
// audio device (NOT_VERIFIED), carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_multi3_fullchain_audit_json_demo.cpp
//   -pthread -o /tmp/m10_multi3_fullchain_audit_json_demo
// Usage: m10_multi3_fullchain_audit_json_demo
//   [temp-dir] (default: fresh temp dir, removed on
//   exit; explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance37.h"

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
               "M10_MULTI3_FULLCHAIN_AUDIT_JSON_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_MULTI3_FULLCHAIN_AUDIT_JSON_DEMO_CHECK_"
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
          "wf_adv37_multi3_fullchain_audit_json_demo";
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

  AvOffsetSvgBatchThreeTamperConfig cfg;
  cfg.tamper_ids = {"drift_zero", "drift_minus75",
                    "drift_plus300"};
  const AvOffsetSvgBatchMulti3FullChainAuditJson r =
      run_av_offset_svg_batch_multi3_fullchain_audit_json(
          chain_items(), dir, cfg);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.json.c_str());
  if (r.stages !=
          av_offset_svg_batch_multi3_fullchain_audit_json_stages() ||
      r.stages.size() != 13 || r.chain.stages.size() != 11 ||
      r.document_count != 5 ||
      r.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero",
                                    "drift_minus75"}) ||
      r.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2, 4}) ||
      r.mismatched != 3 || r.unaffected != 2 ||
      !r.chain.ok() || !r.audit.ok() ||
      r.json != r.chain.full.audit.json ||
      r.json != r.audit.json ||
      r.audit_hash != r.chain.cross.audit_hash ||
      r.verify_hash != r.chain.verify_hash ||
      r.total_bytes != r.chain.total_bytes ||
      !contains(r.tamper_error,
                "M10_SVG_BATCH_VERIFY_HASH_MISMATCH:"
                "drift_plus300") ||
      r.json.rfind("{\"schema\":\"wf.m10.svg_batch_"
                   "tamper_audit_multi3.v1\",",
                   0) != 0 ||
      !contains(r.json, "\"document_count\":5,") ||
      !contains(r.json, "\"localized_count\":3,") ||
      !contains(r.json, "\"mismatched\":3,") ||
      !contains(r.json, "\"unaffected\":2,") ||
      !contains(r.json, "\"tamper_error\":\"" +
                            r.tamper_error + "\""))
    return check_failed("multi3 fullchain audit json drift");
  // Fixed key order read from the exported bytes.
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
      const std::size_t found = r.json.find(key, at);
      if (found == std::string::npos)
        return check_failed("audit json key order drift");
      at = found + std::string(key).size();
    }
  }
  for (std::size_t k = 0; k < 3; ++k) {
    if (!contains(r.json,
                  "\"index_position\":" +
                      std::to_string(
                          r.localized_index_positions[k]) +
                      ",\"tamper_offset\":" +
                      std::to_string(r.tamper_offsets[k]) +
                      "}"))
      return check_failed("localized entry drift");
  }
  // Directory restored/clean; cross-check overload
  // over the same handed JSON agrees exactly.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(dir);
  if (!after.ok() || after.hash != r.verify_hash)
    return check_failed("restored directory not clean");
  const AvOffsetSvgBatchMulti3FullChainAuditJson again =
      cross_check_av_offset_svg_batch_multi3_fullchain_audit_json(
          r.chain, r.json);
  if (!again.ok() || again.hash != r.hash ||
      again.lines != r.lines || again.stages != r.stages ||
      again.json != r.json)
    return check_failed("cross-check overload drift");
  std::printf(
      "cross_check_overload_agrees hash=%016llx stages=13\n",
      static_cast<unsigned long long>(again.hash));

  // Forgery probes through the cross-check overload:
  // named refusal, no lines, no stages, no JSON,
  // directory still restored (probes never touch
  // disk).
  auto forged = [&r, &dir](const std::string& json,
                           const char* needle,
                           const char* what) {
    const AvOffsetSvgBatchMulti3FullChainAuditJson bad =
        cross_check_av_offset_svg_batch_multi3_fullchain_audit_json(
            r.chain, json);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.json.empty() ||
        bad.hash != 0 || !contains(bad.error, needle))
      return check_failed(what);
    const AvOffsetSvgBatchVerification clean =
        verify_av_offset_svg_batch(dir);
    if (!clean.ok() || clean.hash != r.verify_hash)
      return check_failed("directory touched by probe");
    std::printf("forged_refused: %s\n", bad.error.c_str());
    return 0;
  };
  {
    std::string json = r.json;  // forged schema
    if (!replace_once(json, "tamper_audit_multi3.v1",
                      "tamper_audit_multi3.v2"))
      return check_failed("probe setup: schema");
    if (int rc = forged(json, "SCHEMA_MISMATCH",
                        "forged schema"))
      return rc;
  }
  {
    std::string json = r.json;  // swapped key order
    if (!replace_once(json,
                      "\"mismatched\":3,\"unaffected\":2",
                      "\"unaffected\":2,\"mismatched\":3"))
      return check_failed("probe setup: key order");
    if (int rc = forged(json, "KEY_ORDER_DRIFT",
                        "swapped key order"))
      return rc;
  }
  {
    std::string json = r.json;  // forged localized offset
    const std::string from = "\"tamper_offset\":" +
        std::to_string(r.tamper_offsets[0]) + "}";
    const std::string to = "\"tamper_offset\":" +
        std::to_string(r.tamper_offsets[0] + 1) + "}";
    if (!replace_once(json, from, to))
      return check_failed("probe setup: localized offset");
    if (int rc = forged(json, "LOCALIZED_ENTRY_MISMATCH",
                        "forged localized offset"))
      return rc;
  }
  {
    std::string json = r.json;  // forged counts
    if (!replace_once(json, "\"mismatched\":3",
                      "\"mismatched\":2"))
      return check_failed("probe setup: counts");
    if (int rc = forged(json, "COUNTS_MISMATCH",
                        "forged counts"))
      return rc;
  }
  {
    std::string json = r.json;  // forged tamper_error
    if (!replace_once(
            json,
            "\"tamper_error\":\"M10_SVG_BATCH_VERIFY_HASH_"
            "MISMATCH:drift_plus300",
            "\"tamper_error\":\"M10_SVG_BATCH_VERIFY_HASH_"
            "MISMATCH:drift_zero"))
      return check_failed("probe setup: tamper_error");
    if (int rc = forged(json, "TAMPER_ERROR_MISMATCH",
                        "forged tamper_error"))
      return rc;
  }
  {
    std::string json = r.json;  // forged verify_hash
    const std::size_t at = json.find("\"verify_hash\":\"");
    if (at == std::string::npos)
      return check_failed("probe setup: verify_hash");
    json[at + 15] = json[at + 15] == '0' ? '1' : '0';
    if (int rc = forged(json, "VERIFY_HASH_MISMATCH",
                        "forged verify_hash"))
      return rc;
  }
  // Tamper-config probes through the one-call chain
  // (separate temp dirs, left untouched on refusal).
  for (const auto& ids :
       {std::vector<std::string>{"drift_zero",
                                 "drift_plus300"},
        std::vector<std::string>{"drift_zero", "drift_zero",
                                 "drift_plus300"},
        std::vector<std::string>{"drift_zero", "drift_nope",
                                 "drift_plus300"}}) {
    const fs::path probe_dir =
        fs::temp_directory_path() /
        ("wf_adv37_multi3_probe_" +
         std::to_string(ids.size()) + "_" + ids[1]);
    std::error_code ec;
    fs::remove_all(probe_dir, ec);
    AvOffsetSvgBatchThreeTamperConfig bad_cfg;
    bad_cfg.tamper_ids = ids;
    const AvOffsetSvgBatchMulti3FullChainAuditJson bad =
        run_av_offset_svg_batch_multi3_fullchain_audit_json(
            chain_items(), probe_dir, bad_cfg);
    fs::remove_all(probe_dir, ec);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || !bad.json.empty() ||
        !contains(bad.error, "FULLCHAIN_REFUSED"))
      return check_failed("tamper config not refused");
    std::printf("tamper_config_refused: %s\n",
                bad.error.c_str());
  }

  std::printf(
      "M10_MULTI3_FULLCHAIN_AUDIT_JSON_DEMO_OK documents=5 "
      "stages=13 stage_list=export,index,verify_clean,"
      "tamper_x3,verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify,audit_json_export,audit_json_cross_check "
      "schema=wf.m10.svg_batch_tamper_audit_multi3.v1 "
      "key_order=fixed localized_ids=drift_plus300,"
      "drift_zero,drift_minus75 "
      "localized_index_positions=0,2,4 tamper_offsets="
      "%lld,%lld,%lld mismatched=3 unaffected=2 "
      "counts_match=true tamper_error_match=true "
      "json_bytes=%zu json_bytes_equal_export=true "
      "total_bytes=%lld verify_hash=%016llx "
      "audit_hash=%016llx artifacts_trusted_structs=false "
      "peak_bucket_index_rederived=false "
      "real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(r.tamper_offsets[0]),
      static_cast<long long>(r.tamper_offsets[1]),
      static_cast<long long>(r.tamper_offsets[2]),
      r.json.size(),
      static_cast<long long>(r.total_bytes),
      static_cast<unsigned long long>(r.verify_hash),
      static_cast<unsigned long long>(r.audit_hash));
  return 0;
}
