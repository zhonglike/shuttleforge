// Shuttleforge M10 multi3 cross full-chain demo
// (advance36, 2026-12-26): five 65s full-film
// peak-annotated documents through
// run_av_offset_svg_batch_multi3_cross_fullchain():
// export -> index -> verify_clean -> tamper_x3 ->
// verify_refused -> localized_x3 -> restore_x3 ->
// verify_restored -> audit_multi ->
// cross_check_artifacts -> reverify. The cross
// step is the advance35 raw-artifact cross-check
// (audit_multi(3) JSON schema
// wf.m10.svg_batch_tamper_audit_multi3.v1 x export
// index JSON x entries, no struct trusted,
// exactly drift_plus300 at 0, drift_zero at 2 and
// drift_minus75 at 4 mismatched, neighbours
// matching, mismatched=3, unaffected=2), joined
// to the advance34 full chain with cross/full
// agreement checked field by field and a final
// on-disk reverify after the cross. Probes:
// forged audit count, forged index total_bytes,
// forged entry hash/bucket and a disagreeing
// expected verify hash refuse by name through the
// from-full overload with no lines and no stages
// (no half chain) and the directory left restored;
// duplicate/two tamper ids refuse through the
// one-call chain. Any stage outside its expected
// named outcome exits nonzero (2 refusal, 3
// self-check). Simulation model only: no real
// vsync / GPU / audio device (NOT_VERIFIED),
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m10_multi3_cross_fullchain_demo.cpp
//   -pthread -o /tmp/m10_multi3_cross_fullchain_demo
// Usage: m10_multi3_cross_fullchain_demo [temp-dir]
//   (default: fresh temp dir, removed on exit;
//   explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance36.h"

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
               "M10_MULTI3_CROSS_FULLCHAIN_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M10_MULTI3_CROSS_FULLCHAIN_DEMO_CHECK_"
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
AvOffsetSvgBatchMulti3AuditArtifacts artifacts_of(
    const AvOffsetSvgBatchFullChainMultiLocalized& full) {
  AvOffsetSvgBatchMulti3AuditArtifacts artifacts;
  artifacts.audit_json = full.audit.json;
  artifacts.index_json = full.chain.exported.index_json;
  artifacts.entries = full.chain.exported.entries;
  artifacts.expected_verify_hash = full.verify_hash;
  return artifacts;
}
}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_adv36_multi3_cross_fullchain_demo";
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
  const AvOffsetSvgBatchMulti3CrossFullChain r =
      run_av_offset_svg_batch_multi3_cross_fullchain(
          chain_items(), dir, cfg);
  if (!r.ok()) return refuse(r.error);
  for (const std::string& line : r.lines)
    std::printf("%s\n", line.c_str());
  std::printf("%s", r.full.audit.json.c_str());
  if (r.stages !=
          av_offset_svg_batch_multi3_cross_fullchain_stages() ||
      r.stages.size() != 11 || r.document_count != 5 ||
      r.localized_ids !=
          (std::vector<std::string>{"drift_plus300",
                                    "drift_zero",
                                    "drift_minus75"}) ||
      r.localized_index_positions !=
          (std::vector<std::int64_t>{0, 2, 4}) ||
      r.mismatched != 3 || r.unaffected != 2 ||
      !r.full.ok() || !r.cross.ok() || !r.reverified.ok() ||
      r.cross.mismatched != 3 ||
      r.cross.hash_checked != 5 ||
      r.cross.peak_checked != 5 ||
      r.cross.rows.size() != 5 ||
      r.total_bytes != r.cross.total_bytes ||
      r.verify_hash != r.cross.verify_hash ||
      r.reverified.hash != r.verify_hash ||
      r.reverified.total_bytes != r.total_bytes)
    return check_failed("multi3 cross fullchain drift");
  const bool want_match[5] = {false, true, false, true,
                              false};
  for (std::size_t i = 0; i < r.cross.rows.size(); ++i) {
    const auto& row = r.cross.rows[i];
    if (row.index_position != static_cast<std::int64_t>(i) ||
        row.audit_match != want_match[i] ||
        row.localized != !want_match[i])
      return check_failed("multi3 cross row drift");
  }
  // Directory restored/clean; from-full overload
  // over the same artifacts agrees exactly.
  const AvOffsetSvgBatchVerification after =
      verify_av_offset_svg_batch(dir);
  if (!after.ok() || after.hash != r.verify_hash)
    return check_failed("restored directory not clean");
  const AvOffsetSvgBatchMulti3CrossFullChain again =
      cross_av_offset_svg_batch_multi3_fullchain_from_full(
          r.full, artifacts_of(r.full), dir,
          AvOffsetSvgBatchVerifyConfig{});
  if (!again.ok() || again.hash != r.hash ||
      again.lines != r.lines || again.stages != r.stages)
    return check_failed("from-full overload drift");
  std::printf(
      "from_full_overload_agrees hash=%016llx stages=11\n",
      static_cast<unsigned long long>(again.hash));

  // Forgery probes through the from-full overload:
  // named refusal, no lines, no stages, directory
  // still restored (probes never touch disk).
  auto forged = [&r, &dir](
                    const AvOffsetSvgBatchMulti3AuditArtifacts&
                        artifacts,
                    const char* needle, const char* what) {
    const AvOffsetSvgBatchMulti3CrossFullChain bad =
        cross_av_offset_svg_batch_multi3_fullchain_from_full(
            r.full, artifacts, dir,
            AvOffsetSvgBatchVerifyConfig{});
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() || bad.hash != 0 ||
        !contains(bad.error, needle))
      return check_failed(what);
    const AvOffsetSvgBatchVerification clean =
        verify_av_offset_svg_batch(dir);
    if (!clean.ok() || clean.hash != r.verify_hash)
      return check_failed("directory touched by probe");
    std::printf("forged_refused: %s\n", bad.error.c_str());
    return 0;
  };
  {
    auto artifacts = artifacts_of(r.full);
    if (!replace_once(artifacts.audit_json,
                      "\"mismatched\":3", "\"mismatched\":2"))
      return check_failed("probe setup: audit count");
    if (int rc = forged(artifacts, "CROSS_REFUSED",
                        "forged audit count"))
      return rc;
  }
  {
    auto artifacts = artifacts_of(r.full);
    const std::string from =
        "\"total_bytes\":" + std::to_string(r.total_bytes);
    const std::string to = "\"total_bytes\":" +
        std::to_string(r.total_bytes + 1);
    if (!replace_once(artifacts.index_json, from, to))
      return check_failed("probe setup: total_bytes");
    if (int rc = forged(artifacts, "TOTAL_BYTES_MISMATCH",
                        "forged index total_bytes"))
      return rc;
  }
  {
    auto artifacts = artifacts_of(r.full);
    artifacts.entries[1].hash ^= 1u;
    if (int rc = forged(artifacts, "HASH_MISMATCH",
                        "forged entry hash"))
      return rc;
    auto artifacts2 = artifacts_of(r.full);
    artifacts2.entries[3].peak_bucket_index += 1;
    if (int rc = forged(artifacts2, "PEAK_BUCKET_MISMATCH",
                        "forged entry bucket"))
      return rc;
    auto artifacts3 = artifacts_of(r.full);
    artifacts3.expected_verify_hash ^= 1u;
    if (int rc = forged(artifacts3,
                        "EXPECTED_VERIFY_HASH_DISAGREE",
                        "disagreeing expected hash"))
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
        ("wf_adv36_multi3_probe_" +
         std::to_string(ids.size()) + "_" + ids[1]);
    std::error_code ec;
    fs::remove_all(probe_dir, ec);
    AvOffsetSvgBatchThreeTamperConfig bad_cfg;
    bad_cfg.tamper_ids = ids;
    const AvOffsetSvgBatchMulti3CrossFullChain bad =
        run_av_offset_svg_batch_multi3_cross_fullchain(
            chain_items(), probe_dir, bad_cfg);
    fs::remove_all(probe_dir, ec);
    if (bad.ok() || !bad.lines.empty() ||
        !bad.stages.empty() ||
        !contains(bad.error, "FULL_CHAIN_REFUSED"))
      return check_failed("tamper config not refused");
    std::printf("tamper_config_refused: %s\n",
                bad.error.c_str());
  }

  std::printf(
      "M10_MULTI3_CROSS_FULLCHAIN_DEMO_OK documents=5 "
      "stages=11 stage_list=export,index,verify_clean,"
      "tamper_x3,verify_refused,localized_x3,restore_x3,"
      "verify_restored,audit_multi,cross_check_artifacts,"
      "reverify localized_ids=drift_plus300,drift_zero,"
      "drift_minus75 localized_index_positions=0,2,4 "
      "mismatched=3 unaffected=2 neighbours_match=true "
      "hash_checked=5 peak_checked=5 total_bytes=%lld "
      "verify_hash=%016llx audit_hash=%016llx "
      "index_hash=%016llx cross_hash=%016llx "
      "artifacts_trusted_structs=false reverified=true "
      "post_cross_reverify=true "
      "peak_bucket_index_rederived=false "
      "real_vsync=NOT_VERIFIED real_audio=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(r.total_bytes),
      static_cast<unsigned long long>(r.verify_hash),
      static_cast<unsigned long long>(r.cross.audit_hash),
      static_cast<unsigned long long>(r.cross.index_hash),
      static_cast<unsigned long long>(r.cross.hash));
  return 0;
}
