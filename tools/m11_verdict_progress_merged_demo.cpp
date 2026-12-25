// M11 verdict+progress merged snapshot demo
// (advance24, 2026-12-26): runs a real toy-fixture
// import batch (8 items, item2 deliberately corrupt,
// item5 checkpoint observer throws, reverse-sleep
// job-start observer so completion order interleaves
// against schedule order) at workers=1/4 through the
// real std::thread worker pool (advance16/18 progress
// event stream), asserts formal_assets_present == 0
// on every run (toy fixture, never formal), then
// render_import_batch_verdict_progress_merged()
// merges the advance23 verdict console text with one
// advance20 progress snapshot per run into a single
// fixed-width console snapshot -- first the final
// snapshot, then a partial QUEUED-block checkpoint
// (8 events) of the same runs. Progress snapshots
// carry live event order (labelled in the text);
// determinism is the verdict canonical claim only.
// Failure isolation is part of the check: DONE=6 /
// FAILED=2 (item2 + item5) at both worker counts.
// Exit 0 with M11_VERDICT_PROGRESS_MERGED_DEMO_OK on
// success, 2 on a named refusal, 3 on a failed
// self-check (including deterministic=false). CPU
// software layer only; real GPU NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_verdict_progress_merged_demo.cpp
//   -pthread -o /tmp/m11_verdict_progress_merged_demo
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

#include "weftforge/render/m8_m11_advance24.h"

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
      "M11_VERDICT_PROGRESS_MERGED_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M11_VERDICT_PROGRESS_MERGED_DEMO_CHECK_"
               "FAILED:%s\n",
               what);
  return 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);

  ToyFiles files("wf_adv24_verdict_progress_merged_demo");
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
        "failed=2 events=%zu\n",
        workers, report.events.size());
  }

  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(reports,
                                                 {1, 4});
  if (!merged.ok()) return refuse(merged.error);
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  std::fputs(merged.text.c_str(), stdout);
  if (!merged.deterministic)
    return check_failed(
        "canonical summary differs across workers=1/4");
  if (merged.formal_assets_present != 0 ||
      merged.verdict_render.console.formal_assets_present !=
          0)
    return check_failed("formal_assets_present != 0");
  if (merged.progress_snapshots.size() != 2 ||
      merged.snapshot_partial)
    return check_failed("merged snapshot shape drift");
  for (const ImportBatchProgressPrefixText& snap :
       merged.progress_snapshots)
    if (!snap.ok() || snap.partial ||
        snap.formal_assets_present != 0 ||
        snap.event_count != snap.total_event_count)
      return check_failed("final progress snapshot drift");
  if (merged.text.find("VERDICT deterministic=true") ==
          std::string::npos ||
      merged.text.find("DONE=6") == std::string::npos ||
      merged.text.find("FAILED=2") == std::string::npos ||
      merged.text.find("formal_assets_present=0") ==
          std::string::npos)
    return check_failed("merged text content drift");
  const auto& summaries = merged.verdict_render.verdict.summaries;
  if (summaries.size() != 2 ||
      summaries[0].canonical_hash !=
          summaries[1].canonical_hash)
    return check_failed("workers=1/4 canonical hash drift");
  for (const ImportBatchCanonicalSummary& summary : summaries)
    if (summary.done != 6 || summary.failed != 2 ||
        summary.formal_assets_present != 0)
      return check_failed("summary counts drift");

  // Partial checkpoint of the same runs: QUEUED block
  // only (8 events), verdict still deterministic.
  ImportBatchVerdictProgressMergedConfig partial_cfg;
  partial_cfg.snapshot_event_count = kBatchItems;
  const ImportBatchVerdictProgressMerged partial =
      render_import_batch_verdict_progress_merged(
          reports, {1, 4}, partial_cfg);
  if (!partial.ok()) return refuse(partial.error);
  for (const std::string& line : partial.lines)
    std::printf("%s\n", line.c_str());
  std::fputs(partial.text.c_str(), stdout);
  if (!partial.deterministic || !partial.snapshot_partial ||
      partial.formal_assets_present != 0 ||
      partial.text.find("PARTIAL events=8/") ==
          std::string::npos)
    return check_failed("partial merged snapshot drift");

  std::printf(
      "M11_VERDICT_PROGRESS_MERGED_DEMO_OK items=8 "
      "done=6 failed=2 workers=1,4 deterministic=true "
      "canonical_hash=%016llx formal_assets_present=0 "
      "progress_snapshots=2 partial_snapshot_events=8 "
      "toy_fixture=true real_thread_batch=true\n",
      static_cast<unsigned long long>(
          merged.verdict_render.verdict.canonical_hash));
  return 0;
}
