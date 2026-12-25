// M11 three-in-one report, deterministic-hash
// edition demo (advance27, 2026-12-26): runs the
// real toy-fixture import batch (8 items, item2
// corrupt, item5 checkpoint observer throws,
// reverse-sleep job-start observer so completion
// order interleaves) at workers=1/4 through the real
// std::thread worker pool, then renders the
// advance26 verdict+progress+determinism report
// through render_import_batch_deterministic_report():
// deterministic_hash covers ONLY deterministic
// content ([2/3 PROGRESS] live order replaced by a
// fixed exclusion marker), per-run deterministic
// hashes at workers=1/4 must be identical, and a
// partial QUEUED-block checkpoint (8 events) must
// keep the same deterministic_hash while its live
// progress section differs. formal_assets_present=0
// footer stays last line of both texts; forged
// nonzero formal and workers!=1,4 refuse by name
// with no text. DONE=6 / FAILED=2 both worker
// counts. Exit 0 with M11_DETERMINISTIC_REPORT_
// DEMO_OK, 2 named refusal, 3 failed self-check.
// CPU software layer only; real GPU NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_deterministic_report_demo.cpp -pthread
//   -o /tmp/m11_deterministic_report_demo
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance27.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

// ---- toy import fixtures (same shape as advance18) ----
std::vector<std::uint8_t> make_wmfproj(
    const std::string& manifest, const std::string& project) {
  std::vector<std::uint8_t> out;
  auto put16 = [&out](std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
  };
  auto put32 = [&out](std::uint32_t v) {
    for (int i = 0; i < 4; ++i)
      out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
  };
  auto entry = [&](const std::string& name,
                   const std::string& body) {
    put32(0x04034b50u);
    put16(20); put16(0); put16(0);
    put16(0); put16(0x21);
    put32(0);
    put32(static_cast<std::uint32_t>(body.size()));
    put32(static_cast<std::uint32_t>(body.size()));
    put16(static_cast<std::uint16_t>(name.size()));
    put16(0);
    out.insert(out.end(), name.begin(), name.end());
    out.insert(out.end(), body.begin(), body.end());
  };
  entry("manifest.json", manifest);
  entry("project.json", project);
  return out;
}

std::vector<std::uint8_t> toy_wmfproj() {
  const std::string project =
      "{\"schema_version\":\"wmf.project.v1\","
      "\"name\":\"toy_rock\","
      "\"license\":{\"spdx\":\"CC0-1.0\","
      "\"commercial_use\":\"allowed\"},\"meshes\":[],"
      "\"materials\":[]}";
  const std::string manifest =
      "{\"format\":\"wmfproj\",\"schema_version\":"
      "\"wmf.project.v1\",\"project_name\":\"toy_rock\","
      "\"content_sha256\":\"" +
      formal_asset_sha256_hex(project) +
      "\",\"producer\":{\"name\":\"WEFT MODEL FORGE\","
      "\"version\":\"0.1.0\"},\"versions\":{"
      "\"knowledge_version\":\"kb-2026-12-10.1\","
      "\"skill_version\":\"1\","
      "\"validation_rules_version\":\"1\"}}";
  return make_wmfproj(manifest, project);
}

LodMesh make_sphere(int rings, int segs, double radius) {
  LodMesh m;
  for (int r = 0; r <= rings; ++r) {
    const double phi = 3.141592653589793 * r / rings;
    for (int s = 0; s < segs; ++s) {
      const double th = 2 * 3.141592653589793 * s / segs;
      m.positions.push_back(
          {radius * std::sin(phi) * std::cos(th),
           radius * std::cos(phi),
           radius * std::sin(phi) * std::sin(th)});
    }
  }
  auto idx = [&](int r, int s) {
    return static_cast<std::uint32_t>(
        r * segs + ((s % segs + segs) % segs));
  };
  for (int r = 0; r < rings; ++r)
    for (int s = 0; s < segs; ++s) {
      m.faces.push_back({idx(r, s), idx(r + 1, s), idx(r, s + 1)});
      m.faces.push_back(
          {idx(r, s + 1), idx(r + 1, s), idx(r + 1, s + 1)});
    }
  return m;
}

struct ToyFiles {
  fs::path dir;
  std::string asset_bytes = "toy-glb-bytes-not-formal";
  explicit ToyFiles(const std::string& name) {
    dir = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    std::ofstream(dir / "toy.glb", std::ios::binary)
        << asset_bytes;
    std::ofstream(dir / "toy.LICENCE.txt")
        << "CC0 toy fixture licence (not a formal asset)\n";
  }
  ~ToyFiles() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  FormalAssetCandidate candidate(
      const std::string& requirement_id) const {
    FormalAssetCandidate c;
    c.requirement_id = requirement_id;
    c.asset_path = (dir / "toy.glb").string();
    c.licence_path = (dir / "toy.LICENCE.txt").string();
    c.declared_sha256_hex =
        formal_asset_sha256_hex(asset_bytes);
    c.format = "glb";
    c.triangles = 256;
    c.texture_px = 256;
    c.lod_levels = 3;
    c.route = AssetLicenceRoute::DownloadCc0;
    c.synthetic = false;  // toy requirement, not formal
    return c;
  }
};

std::vector<FormalAssetRequirement> toy_requirements(
    const std::vector<std::string>& ids) {
  std::vector<FormalAssetRequirement> out;
  for (const std::string& id : ids)
    out.push_back({id, "pipeline fixture (not formal)",
                   "glb", 1000, 512, 3,
                   AssetLicenceRoute::DownloadCc0, true,
                   "REQUIRED_NOT_PRESENT",
                   "test fixture only"});
  return out;
}

ImportBatchItem make_item(const ToyFiles& files,
                          const std::string& item_id,
                          const std::string& requirement_id,
                          int priority,
                          std::vector<LodLevelStats>* sink,
                          bool toy = true) {
  ImportBatchItem item;
  item.item_id = item_id;
  item.input.wmfproj_bytes = toy_wmfproj();
  item.input.task.task_id = item_id;
  item.input.task.candidate = files.candidate(requirement_id);
  item.input.qem_source_mesh = make_sphere(8, 16, 1.0);
  if (sink != nullptr)
    item.input.qem_stats_sink =
        [sink](const LodGenerationJob&,
               const std::vector<LodLevelStats>& levels) {
          *sink = levels;
        };
  item.input.toy_fixture_not_formal = toy;
  item.input.priority = priority;
  return item;
}

constexpr int kBatchItems = 8;

std::vector<ImportBatchItem> make_batch(
    const ToyFiles& files) {
  std::vector<ImportBatchItem> items;
  for (int i = 0; i < kBatchItems; ++i) {
    const std::string id = "item" + std::to_string(i);
    ImportBatchItem item =
        make_item(files, id, "req_" + id, 100 - i, nullptr);
    item.input.qem_stats_sink =
        [](const LodGenerationJob&,
           const std::vector<LodLevelStats>&) {};
    items.push_back(std::move(item));
  }
  items[2].input.wmfproj_bytes = {0x00, 0x01, 0x02};
  return items;
}

ImportBatchProgressReport run_batch(const ToyFiles& files,
                                    int workers) {
  std::vector<ImportBatchItem> items = make_batch(files);
  std::vector<std::string> req_ids;
  for (int i = 0; i < kBatchItems; ++i)
    req_ids.push_back("req_item" + std::to_string(i));
  ImportBatchProgressConfig cfg;
  cfg.batch.workers = workers;
  cfg.batch.job_start_observer =
      [](const std::string& item_id) {
        const int i = item_id.back() - '0';
        std::this_thread::sleep_for(
            std::chrono::milliseconds((kBatchItems - i) *
                                      3));
      };
  cfg.batch.checkpoint_observer =
      [](const std::string& item_id, const char* phase) {
        if (item_id == "item5" &&
            std::string(phase) == "PRE_IMPORT")
          throw std::runtime_error(
              "toy checkpoint boom item5");
      };
  return run_import_batch_with_progress(
      items, cfg, toy_requirements(req_ids));
}




int refuse(const std::string& error) {
  std::fprintf(
      stderr,
      "M11_DETERMINISTIC_REPORT_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "M11_DETERMINISTIC_REPORT_DEMO_CHECK_FAILED:%s\n",
      what);
  return 3;
}

std::vector<std::string> split_lines(const std::string& s) {
  std::vector<std::string> out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t nl = s.find('\n', pos);
    if (nl == std::string::npos) {
      out.push_back(s.substr(pos));
      break;
    }
    out.push_back(s.substr(pos, nl - pos));
    pos = nl + 1;
  }
  return out;
}

// Every report line exactly width=100, three sections
// in order, footer last line carrying
// formal_assets_present=0 verbatim, per-worker
// canonical hashes identical.
int check_report(const ImportBatchDeterministicReport& det,
                 bool expect_terminal_counts) {
  if (!det.ok()) return refuse(det.error);
  const ImportBatchVerdictProgressDeterminismReport& report =
      det.report;
  if (!report.deterministic || !report.hashes_equal)
    return check_failed(
        "canonical hash differs across workers=1/4");
  if (report.formal_assets_present != 0 ||
      report.run_count != 2 || report.width != 100)
    return check_failed("report shape drift");
  if (report.canonical_hashes.size() != 2 ||
      report.canonical_hashes[0] !=
          report.canonical_hashes[1] ||
      report.canonical_hash != report.canonical_hashes[0])
    return check_failed("workers=1/4 canonical hash drift");
  const std::vector<std::string> lines =
      split_lines(report.text);
  if (static_cast<std::int64_t>(lines.size()) !=
      report.line_count)
    return check_failed("report split line count drift");
  for (const std::string& line : lines)
    if (line.size() != 100)
      return check_failed("report line not width=100");
  if (lines.front().find(
          "M11 VERDICT+PROGRESS+DETERMINISM REPORT") != 0)
    return check_failed("report header drift");
  if (lines.back().rfind("formal_assets_present=0 ", 0) != 0)
    return check_failed("report footer drift");
  auto find_line = [&lines](const char* needle) {
    for (std::size_t i = 0; i < lines.size(); ++i)
      if (lines[i].find(needle) != std::string::npos)
        return static_cast<std::int64_t>(i);
    return std::int64_t{-1};
  };
  const std::int64_t verdict_at = find_line("[1/3 VERDICT]");
  const std::int64_t progress_at = find_line("[2/3 PROGRESS]");
  const std::int64_t determ_at =
      find_line("[3/3 DETERMINISM]");
  if (verdict_at <= 0 || progress_at <= verdict_at ||
      determ_at <= progress_at)
    return check_failed("report section order drift");
  if (report.text.find("VERDICT deterministic=true") ==
          std::string::npos ||
      report.text.find("RUN 0 workers=1 PROGRESS") ==
          std::string::npos ||
      report.text.find("RUN 1 workers=4 PROGRESS") ==
          std::string::npos ||
      report.text.find("workers=1 canonical_hash=") ==
          std::string::npos ||
      report.text.find("workers=4 canonical_hash=") ==
          std::string::npos ||
      report.text.find("hashes_equal=true") ==
          std::string::npos ||
      report.text.find("first_diff=none") ==
          std::string::npos)
    return check_failed("report text content drift");
  // Terminal counts only in the final snapshot; the
  // partial QUEUED-block checkpoint has none yet.
  if (expect_terminal_counts &&
      (report.text.find("DONE=6") == std::string::npos ||
       report.text.find("FAILED=2") == std::string::npos))
    return check_failed("report terminal counts drift");
  // Deterministic text: live progress excluded,
  // footer retained, per-run hashes identical.
  if (!det.per_run_hashes_equal ||
      det.per_run_deterministic_hashes.size() != 2 ||
      det.per_run_deterministic_hashes[0] !=
          det.per_run_deterministic_hashes[1] ||
      det.deterministic_hash == 0 ||
      det.formal_assets_present != 0)
    return check_failed("deterministic hash shape drift");
  if (det.deterministic_text.find(
          "[2/3 PROGRESS] excluded_from_deterministic_"
          "hash live_order=true") == std::string::npos ||
      det.deterministic_text.find("RUN 0 workers=1") !=
          std::string::npos ||
      det.deterministic_text.find("RUN 1 workers=4") !=
          std::string::npos)
    return check_failed("deterministic text live-order leak");
  const std::vector<std::string> det_lines =
      split_lines(det.deterministic_text);
  if (static_cast<std::int64_t>(det_lines.size()) !=
          det.deterministic_line_count ||
      det.deterministic_line_count >= report.line_count)
    return check_failed("deterministic line count drift");
  for (const std::string& line : det_lines)
    if (line.size() != 100)
      return check_failed("deterministic line not width=100");
  if (det_lines.back().rfind("formal_assets_present=0 ",
                             0) != 0)
    return check_failed("deterministic footer drift");
  for (const std::string& line : det.lines)
    std::printf("%s\n", line.c_str());
  std::printf("report_header: %s\n", lines.front().c_str());
  std::printf("report_footer: %s\n", lines.back().c_str());
  std::printf("deterministic_hash=%016llx "
              "per_run_hash_workers1=%016llx "
              "per_run_hash_workers4=%016llx\n",
              static_cast<unsigned long long>(
                  det.deterministic_hash),
              static_cast<unsigned long long>(
                  det.per_run_deterministic_hashes[0]),
              static_cast<unsigned long long>(
                  det.per_run_deterministic_hashes[1]));
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);

  ToyFiles files(
      "wf_adv27_deterministic_report_demo");
  std::vector<ImportBatchProgressReport> reports;
  for (const int workers : {1, 4}) {
    reports.push_back(run_batch(files, workers));
    const ImportBatchProgressReport& report = reports.back();
    if (!report.ok()) return refuse(report.error);
    if (!report.stream_validation_error.empty())
      return refuse("STREAM_INVALID:" +
                    report.stream_validation_error);
    if (report.formal_assets_present != 0)
      return check_failed("formal_assets_present != 0");
    if (report.terminal_by_item.size() != kBatchItems)
      return check_failed("terminal table size != 8");
    for (int i = 0; i < kBatchItems; ++i) {
      const auto& [id, kind] =
          report.terminal_by_item[static_cast<std::size_t>(i)];
      if (id != "item" + std::to_string(i))
        return check_failed("terminal table not schedule "
                            "order");
      if (kind != ((i == 2 || i == 5) ? "FAILED" : "DONE"))
        return check_failed(
            "failure isolation broken: expected DONE=6 "
            "FAILED=2 (item2 corrupt, item5 checkpoint)");
    }
    std::printf(
        "run workers=%d formal_assets_present=0 done=6 "
        "failed=2 events=%zu summary_hash=%016llx\n",
        workers, report.events.size(),
        static_cast<unsigned long long>(report.summary_hash));
  }

  // Final snapshot three-section report, printed whole.
  const ImportBatchDeterministicReport report =
      render_import_batch_deterministic_report(reports,
                                               {1, 4});
  if (int rc = check_report(report, true)) return rc;
  if (report.report.snapshot_partial)
    return check_failed("final report marked partial");
  std::fputs(report.report.text.c_str(), stdout);
  std::printf("DETERMINISTIC_TEXT_BEGIN\n%s"
              "DETERMINISTIC_TEXT_END\n",
              report.deterministic_text.c_str());

  // Partial checkpoint of the same runs (QUEUED block
  // only, 8 events): progress section labelled
  // partial, determinism section unchanged.
  ImportBatchVerdictProgressDeterminismReportConfig
      partial_cfg;
  partial_cfg.snapshot_event_count = kBatchItems;
  const ImportBatchDeterministicReport partial =
      render_import_batch_deterministic_report(
          reports, {1, 4}, partial_cfg);
  if (int rc = check_report(partial, false)) return rc;
  if (!partial.report.snapshot_partial ||
      partial.report.text.find("PARTIAL events=8/") ==
          std::string::npos)
    return check_failed("partial report drift");
  if (partial.report.canonical_hash !=
      report.report.canonical_hash)
    return check_failed("partial canonical hash drift");
  // The point of this cut: live progress differs
  // (partial checkpoint), deterministic hash does not.
  if (partial.report.text == report.report.text ||
      partial.deterministic_hash !=
          report.deterministic_hash ||
      partial.deterministic_text !=
          report.deterministic_text)
    return check_failed(
        "deterministic hash moved with live progress");
  std::printf(
      "partial_live_progress_differs=true "
      "deterministic_hash_unchanged=%016llx\n",
      static_cast<unsigned long long>(
          report.deterministic_hash));
  // Wrong worker set refuses by name, no text.
  const ImportBatchDeterministicReport wrong_workers =
      render_import_batch_deterministic_report(reports,
                                               {1, 2});
  if (wrong_workers.ok() ||
      !wrong_workers.deterministic_text.empty() ||
      wrong_workers.error.find("WORKERS_1_4_REQUIRED") ==
          std::string::npos)
    return check_failed("wrong workers not refused");
  std::printf("wrong_workers_refused: %s\n",
              wrong_workers.error.c_str());

  // Forged nonzero formal count: named refusal, no
  // report text (the footer never prints a lie).
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(reports,
                                                 {1, 4});
  if (!merged.ok()) return refuse(merged.error);
  ImportBatchVerdictProgressMerged forged = merged;
  forged.formal_assets_present = 1;
  const ImportBatchDeterministicReport formal_r =
      render_import_batch_deterministic_report(forged,
                                               {1, 4});
  if (formal_r.ok() || !formal_r.deterministic_text.empty() ||
      !formal_r.report.text.empty() ||
      formal_r.error.find("FORMAL_ASSETS_PRESENT:merged=1:"
                          "expected=0") == std::string::npos)
    return check_failed("formal nonzero not refused by name");
  std::printf("formal_nonzero_refused: %s\n",
              formal_r.error.c_str());

  std::printf(
      "M11_DETERMINISTIC_REPORT_DEMO_OK "
      "items=8 done=6 failed=2 workers=1,4 "
      "deterministic=true hashes_equal=true "
      "per_run_hashes_equal=true "
      "canonical_hash=%016llx deterministic_hash=%016llx "
      "formal_assets_present=0 report_width=100 "
      "report_lines=%lld deterministic_lines=%lld "
      "partial_deterministic_hash_unchanged=true "
      "partial_snapshot_events=8 "
      "formal_nonzero_refused=true "
      "wrong_workers_refused=true "
      "toy_fixture=true real_thread_batch=true\n",
      static_cast<unsigned long long>(
          report.report.canonical_hash),
      static_cast<unsigned long long>(
          report.deterministic_hash),
      static_cast<long long>(report.report.line_count),
      static_cast<long long>(
          report.deterministic_line_count));
  return 0;
}
