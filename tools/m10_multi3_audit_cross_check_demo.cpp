// Shuttleforge M10 multi3 audit cross-check demo
// (advance35, 2026-12-26): five 65s full-film
// peak-annotated documents through the advance34
// full chain (three localized tampers, eleven
// stages, audit_multi(3) JSON schema
// wf.m10.svg_batch_tamper_audit_multi3.v1), then
// the advance35 raw-artifact cross-check
// cross_check_av_offset_svg_batch_multi3_audit_
// artifacts(): audit JSON x export index JSON x
// entries crossed document by document with no
// struct trusted (identity, hash, bytes, peak vs
// entry vs label tail, match-flag consistency,
// exactly drift_plus300 at 0, drift_zero at 2 and
// drift_minus75 at 4 mismatched, neighbours
// matching, mismatched=3, unaffected=2, counts /
// stages / tamper_error / verify_hash /
// total_bytes agreement). Probes: duplicate/
// unknown/two/four tamper ids refuse through the
// chain wrapper with the directory untouched;
// forged fields inside the raw audit/index JSON
// or the entries (localized id, tamper offset,
// match flag, counts, stages, tamper_error,
// verify_hash, real_gpu claim, peak, total_bytes,
// entry hash/bytes/bucket/label) refuse by name
// through the artifact cross-check with no rows
// and no lines. Any stage outside its expected
// named outcome exits nonzero (2 refusal, 3
// self-check). Simulation model only: no real
// vsync / GPU / audio device (NOT_VERIFIED),
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_multi3_audit_cross_check_demo.cpp
//   -pthread -o /tmp/m10_multi3_audit_cross_check_demo
// Usage: m10_multi3_audit_cross_check_demo [temp-dir]
//   (default: fresh temp dir, removed on exit;
//   explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance35.h"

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
               "M10_MULTI3_AUDIT_CROSS_CHECK_DEMO_FAILED:"
               "%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_MULTI3_AUDIT_CROSS_CHECK_DEMO_CHECK_"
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
          "wf_adv35_multi3_cross_demo";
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
  const AvOffsetSvgBatchFullChainMultiLocalized full =
      run_av_offset_svg_batch_full_chain_multi_localized(
          chain_items(), dir, cfg);
  if (!full.ok()) return refuse(full.error);
  for (const std::string& line : full.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", full.audit.json.c_str());
  const std::vector<std::string> want_stages = {
      "export",        "index",
      "verify_clean",  "tamper_x3",
      "verify_refused", "localized_x3",
      "restore_x3",    "verify_restored",
      "audit_multi",   "cross_check",
      "reverify"};
  if (full.stages != want_stages ||
      full.document_count != 5 ||
      full.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero",
                                    "drift_minus75"}) ||
      full.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2, 4}) ||
      full.tamper_offsets != full.chain.tamper_offsets ||
      full.tamper_offsets.size() != 3 ||
      full.mismatched != 3 || full.unaffected != 2 ||
      full.total_bytes != full.chain.exported.total_bytes ||
      full.verify_hash != full.chain.clean.hash ||
      !full.chain.ok() || !full.audit.ok() ||
      !full.cross.ok() ||
      full.cross.rows.size() != 5 ||
      full.cross.hash_checked != 5 ||
      full.cross.peak_checked != 5 ||
      !full.reverified.ok() ||
      full.reverified.hash != full.chain.clean.hash ||
      full.reverified.hash != full.chain.restored.hash ||
      !contains(full.chain.tamper_error,
                "HASH_MISMATCH:drift_plus300"))
    return check_failed("full chain shape drift");
  const bool want_match[5] = {false, true, false, true,
                              false};
  const bool want_localized[5] = {true, false, true, false,
                                  true};
  for (std::size_t i = 0; i < full.cross.rows.size(); ++i) {
    const auto& row = full.cross.rows[i];
    if (row.index_position != static_cast<std::int64_t>(i) ||
        row.audit_match != want_match[i] ||
        row.localized != want_localized[i] ||
        row.hash != full.chain.exported.entries[i].hash ||
        row.bytes != full.chain.exported.entries[i].bytes ||
        row.peak_bucket_index !=
            full.chain.exported.entries[i]
                .peak_bucket_index ||
        (row.localized &&
         row.tamper_offset !=
             full.tamper_offsets[i / 2]) ||
        (!row.localized && row.tamper_offset != -1))
      return check_failed("cross-check row drift");
  }
  // Directory left restored/clean after the chain.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(dir);
  if (!after.ok() || after.hash != full.verify_hash)
    return check_failed("restored directory not clean");

  // Advance35: raw-artifact cross-check (no struct
  // trusted) over the same audit/index/entries.
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = full.audit.json;
  artifacts.index_json = full.chain.exported.index_json;
  artifacts.entries = full.chain.exported.entries;
  artifacts.expected_verify_hash = full.verify_hash;
  const AvOffsetSvgBatchMulti3AuditCrossCheck cross35 =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          artifacts);
  if (!cross35.ok()) return refuse(cross35.error);
  for (const std::string& line : cross35.lines)
    std::printf("%s\n", line.c_str());
  if (cross35.document_count != 5 ||
      cross35.rows.size() != 5 ||
      cross35.hash_checked != 5 ||
      cross35.peak_checked != 5 ||
      cross35.mismatched != 3 || cross35.unaffected != 2 ||
      cross35.localized_ids != full.localized_ids ||
      cross35.localized_index_positions !=
          full.localized_index_positions ||
      cross35.tamper_offsets != full.tamper_offsets ||
      cross35.total_bytes != full.total_bytes ||
      cross35.verify_hash != full.verify_hash ||
      cross35.hash == 0)
    return check_failed("multi3 artifact cross-check drift");
  for (std::size_t i = 0; i < cross35.rows.size(); ++i)
    if (cross35.rows[i].audit_match != want_match[i] ||
        cross35.rows[i].localized != want_localized[i] ||
        cross35.rows[i].hash !=
            full.chain.exported.entries[i].hash ||
        cross35.rows[i].bytes !=
            full.chain.exported.entries[i].bytes)
      return check_failed("multi3 cross-check row drift");
  const AvOffsetSvgBatchMulti3AuditCrossCheck cross35_full =
      cross_check_av_offset_svg_batch_multi3_audit_artifacts(
          full);
  if (!cross35_full.ok() || cross35_full.hash != cross35.hash)
    return check_failed("multi3 full-chain overload drift");

  // Wrapper shape probes: duplicate / unknown /
  // two / four tamper ids refuse by name, no lines or
  // stages, probe directory untouched (never
  // created).
  auto shape_probe = [](const std::vector<std::string>& ids,
                        const char* needle,
                        const char* what) {
    const fs::path probe_dir =
        fs::temp_directory_path() /
        "wf_adv35_multi3_cross_probe";
    std::error_code ec;
    fs::remove_all(probe_dir, ec);
    AvOffsetSvgBatchThreeTamperConfig probe_cfg;
    probe_cfg.tamper_ids = ids;
    const AvOffsetSvgBatchFullChainMultiLocalized probe =
        run_av_offset_svg_batch_full_chain_multi_localized(
            chain_items(), probe_dir, probe_cfg);
    const bool untouched = !fs::exists(probe_dir);
    if (probe.ok() || !probe.lines.empty() ||
        !probe.stages.empty() || probe.hash != 0 ||
        !contains(probe.error, needle) || !untouched)
      return check_failed(what);
    std::printf("shape_refused: %s\n", probe.error.c_str());
    return 0;
  };
  if (int rc = shape_probe(
          {"drift_zero", "drift_zero", "drift_plus300"},
          "TAMPER_ID_DUPLICATE", "duplicate tamper id"))
    return rc;
  if (int rc = shape_probe(
          {"drift_zero", "drift_nope", "drift_plus300"},
          "TAMPER_ID_UNKNOWN", "unknown tamper id"))
    return rc;
  if (int rc = shape_probe({"drift_zero", "drift_plus300"},
                           "TAMPER_COUNT_INVALID",
                           "two tamper ids"))
    return rc;
  if (int rc = shape_probe(
          {"drift_zero", "drift_plus300", "drift_minus75",
           "drift_minus200"},
          "TAMPER_COUNT_INVALID", "four tamper ids"))
    return rc;

  // Forgery probes: each must refuse by name with
  // no rows and no lines through the cross-check
  // the chain joins.
  const AvOffsetSvgBatchThreeTamperAuditJson& audit =
      full.audit;
  auto forged_audit =
      [&full](const AvOffsetSvgBatchThreeTamperAuditJson& a,
              const char* needle, const char* what) {
        const AvOffsetSvgBatchThreeLocalizedCrossCheck c =
            cross_check_av_offset_svg_batch_three_localized_audit_index(
                a, full.chain.exported);
        if (c.ok() || !c.rows.empty() || !c.lines.empty() ||
            !contains(c.error, needle))
          return check_failed(what);
        std::printf("forged_refused: %s\n", c.error.c_str());
        return 0;
      };
  auto forged_export =
      [&audit](const AvOffsetSvgBatchExport& e,
               const char* needle, const char* what) {
        const AvOffsetSvgBatchThreeLocalizedCrossCheck c =
            cross_check_av_offset_svg_batch_three_localized_audit_index(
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
                std::to_string(full.tamper_offsets[0]),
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
    if (!replace_once(a.json, "\"localized_count\":3",
                      "\"localized_count\":2"))
      return check_failed("probe setup: counts");
    if (int rc = forged_audit(a, "MISMATCH_COUNT_MISMATCH",
                              "forged localized_count"))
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
    auto e = full.chain.exported;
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
    auto e = full.chain.exported;
    if (!replace_once(
            e.index_json,
            "\"total_bytes\":" +
                std::to_string(full.total_bytes),
            "\"total_bytes\":1"))
      return check_failed("probe setup: total_bytes");
    if (int rc = forged_export(e, "TOTAL_BYTES_MISMATCH",
                               "forged total_bytes"))
      return rc;
  }
  {
    auto e = full.chain.exported;
    e.entries[1].hash ^= 1u;
    if (int rc = forged_export(e, "HASH_MISMATCH",
                               "forged entry hash"))
      return rc;
  }

  // Advance35 raw-artifact forgery probes: forged
  // fields in the handed-in bytes/entries refuse
  // by name with no rows and no lines.
  auto forged_artifacts =
      [&artifacts](
          const AvOffsetSvgBatchMulti3AuditArtifacts& a,
          const char* needle, const char* what) {
        const AvOffsetSvgBatchMulti3AuditCrossCheck c =
            cross_check_av_offset_svg_batch_multi3_audit_artifacts(
                a);
        if (c.ok() || !c.rows.empty() || !c.lines.empty() ||
            c.hash != 0 || !contains(c.error, needle))
          return check_failed(what);
        std::printf("forged_artifacts_refused: %s\n",
                    c.error.c_str());
        (void)artifacts;
        return 0;
      };
  {
    auto a = artifacts;
    if (!replace_once(a.audit_json, "\"id\":\"drift_zero\"",
                      "\"id\":\"drift_forged\""))
      return check_failed("probe setup: localized id");
    if (int rc = forged_artifacts(a, "LOCALIZED_ROW_MISMATCH",
                                  "raw forged localized id"))
      return rc;
    auto b = artifacts;
    if (!replace_once(
            b.audit_json,
            "\"tamper_offset\":" +
                std::to_string(full.tamper_offsets[0]),
            "\"tamper_offset\":999999999"))
      return check_failed("probe setup: tamper offset");
    if (int rc = forged_artifacts(b, "TAMPER_OFFSET_INVALID",
                                  "raw forged tamper offset"))
      return rc;
    auto c = artifacts;
    if (!replace_once(c.audit_json, "\"tamper_x3\"",
                      "\"tamper_x2\""))
      return check_failed("probe setup: stages");
    if (int rc = forged_artifacts(c, "STAGES_UNEXPECTED",
                                  "raw forged stages"))
      return rc;
    auto d = artifacts;
    d.expected_verify_hash ^= 1u;
    if (int rc = forged_artifacts(d, "VERIFY_HASH_MISMATCH",
                                  "raw forged verify hash"))
      return rc;
    auto e = artifacts;
    e.entries[2].peak_bucket_index += 1;
    if (int rc = forged_artifacts(e, "PEAK_BUCKET_MISMATCH",
                                  "raw forged entry bucket"))
      return rc;
    auto f = artifacts;
    if (!replace_once(f.audit_json, "\"mismatched\":3",
                      "\"mismatched\":2"))
      return check_failed("probe setup: mismatched");
    if (int rc = forged_artifacts(f, "MISMATCH_COUNT_MISMATCH",
                                  "raw forged mismatched"))
      return rc;
  }

  std::printf(
      "M10_MULTI3_AUDIT_CROSS_CHECK_DEMO_OK documents=5 "
      "stages=11 stage_order=export,index,verify_clean,"
      "tamper_x3,verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check,reverify "
      "localized_count=3 "
      "localized_ids=drift_plus300,drift_zero,"
      "drift_minus75 "
      "localized_index_positions=0,2,4 "
      "tamper_offsets=%lld,%lld,%lld mismatched=3 "
      "unaffected=2 "
      "hash_checked=5 peak_checked=5 total_bytes=%lld "
      "json_bytes=%zu audit_hash=%016llx "
      "cross_hash=%016llx chain_hash=%016llx "
      "verify_hash=%016llx "
      "reverified=true "
      "shape_probes=4 forgery_probes=9 raw_artifact_probes=6 "
      "multi3_cross_hash=%016llx "
      "peak_bucket_index_rederived=false "
      "real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(full.tamper_offsets[0]),
      static_cast<long long>(full.tamper_offsets[1]),
      static_cast<long long>(full.tamper_offsets[2]),
      static_cast<long long>(full.total_bytes),
      audit.json.size(),
      static_cast<unsigned long long>(audit.hash),
      static_cast<unsigned long long>(full.cross.hash),
      static_cast<unsigned long long>(full.hash),
      static_cast<unsigned long long>(full.verify_hash),
      static_cast<unsigned long long>(cross35.hash));
  return 0;
}
