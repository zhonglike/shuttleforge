// M11 verdict+progress merged snapshot console demo
// (advance25, 2026-12-26): runs the advance24 real
// toy-fixture import batch (8 items, item2 corrupt,
// item5 checkpoint observer throws, reverse-sleep
// job-start observer) at workers=1/4 through the real
// std::thread worker pool, merges verdict+progress
// (advance24), then renders the merged snapshot as
// fixed-width console text through
// render_import_batch_verdict_progress_console():
// header line, merged lines verbatim re-validated at
// exactly width=100, formal_assets_present=0 footer
// as the last line -- first the final snapshot, then
// a partial QUEUED-block checkpoint (8 events). A
// forged nonzero formal count is probed and must
// refuse by name with no text. Progress snapshots
// carry live event order (labelled in the text);
// determinism is the verdict canonical claim only.
// Failure isolation: DONE=6 / FAILED=2 at both worker
// counts. Exit 0 with
// M11_VERDICT_PROGRESS_CONSOLE_DEMO_OK on success, 2
// on a named refusal, 3 on a failed self-check
// (including deterministic=false). CPU software layer
// only; real GPU NOT_VERIFIED, carrier 0/4, template
// 0/7, READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_verdict_progress_console_demo.cpp
//   -pthread -o /tmp/m11_verdict_progress_console_demo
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

#include "weftforge/render/m8_m11_advance25.h"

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
      "M11_VERDICT_PROGRESS_CONSOLE_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M11_VERDICT_PROGRESS_CONSOLE_DEMO_CHECK_"
               "FAILED:%s\n",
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

// Every console line exactly width, footer last line
// carrying formal_assets_present=0 verbatim.
int check_console(
    const ImportBatchVerdictProgressConsoleText& console,
    const ImportBatchVerdictProgressMerged& merged,
    bool expect_terminal_counts) {
  if (!console.ok()) return refuse(console.error);
  if (!console.deterministic)
    return check_failed(
        "canonical summary differs across workers=1/4");
  if (console.formal_assets_present != 0 ||
      console.run_count != 2 || console.width != 100)
    return check_failed("console shape drift");
  if (console.line_count != merged.line_count + 4)
    return check_failed("console line count drift");
  const std::vector<std::string> lines =
      split_lines(console.text);
  if (static_cast<std::int64_t>(lines.size()) !=
      console.line_count)
    return check_failed("console split line count drift");
  for (const std::string& line : lines)
    if (line.size() != 100)
      return check_failed("console line not width=100");
  if (lines.front().find("M11 VERDICT+PROGRESS CONSOLE "
                         "runs=2") != 0)
    return check_failed("console header drift");
  if (lines.back().rfind("formal_assets_present=0 ", 0) != 0)
    return check_failed("console footer drift");
  if (console.text.find("VERDICT deterministic=true") ==
      std::string::npos)
    return check_failed("console text content drift");
  // Terminal counts only in the final snapshot; the
  // partial QUEUED-block checkpoint has none yet.
  if (expect_terminal_counts &&
      (console.text.find("DONE=6") == std::string::npos ||
       console.text.find("FAILED=2") == std::string::npos))
    return check_failed("console terminal counts drift");
  for (const std::string& line : console.lines)
    std::printf("%s\n", line.c_str());
  std::printf("console_header: %s\n", lines.front().c_str());
  std::printf("console_footer: %s\n", lines.back().c_str());
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);

  ToyFiles files("wf_adv25_verdict_progress_console_demo");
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

  // Final snapshot: advance24 merge, then console.
  const ImportBatchVerdictProgressMerged merged =
      render_import_batch_verdict_progress_merged(reports,
                                                 {1, 4});
  if (!merged.ok()) return refuse(merged.error);
  const ImportBatchVerdictProgressConsoleText console =
      render_import_batch_verdict_progress_console(merged);
  if (int rc = check_console(console, merged, true)) return rc;
  if (console.snapshot_partial)
    return check_failed("final console marked partial");
  const auto& summaries = merged.verdict_render.verdict.summaries;
  if (summaries.size() != 2 ||
      summaries[0].canonical_hash !=
          summaries[1].canonical_hash)
    return check_failed("workers=1/4 canonical hash drift");

  // Partial checkpoint of the same runs through the
  // reports overload: QUEUED block only (8 events).
  ImportBatchVerdictProgressMergedConfig partial_cfg;
  partial_cfg.snapshot_event_count = kBatchItems;
  const ImportBatchVerdictProgressMerged partial_merged =
      render_import_batch_verdict_progress_merged(
          reports, {1, 4}, partial_cfg);
  if (!partial_merged.ok()) return refuse(partial_merged.error);
  const ImportBatchVerdictProgressConsoleText partial =
      render_import_batch_verdict_progress_console(
          reports, {1, 4}, partial_cfg);
  if (int rc = check_console(partial, partial_merged, false))
    return rc;
  if (!partial.snapshot_partial ||
      partial.text.find("PARTIAL events=8/") ==
          std::string::npos)
    return check_failed("partial console drift");

  // Forged nonzero formal count: named refusal, no
  // console text (the footer never prints a lie).
  ImportBatchVerdictProgressMerged forged = merged;
  forged.formal_assets_present = 1;
  const ImportBatchVerdictProgressConsoleText formal_r =
      render_import_batch_verdict_progress_console(forged);
  if (formal_r.ok() || !formal_r.text.empty() ||
      formal_r.error.find("FORMAL_ASSETS_PRESENT:merged=1:"
                          "expected=0") == std::string::npos)
    return check_failed("formal nonzero not refused by name");
  std::printf("formal_nonzero_refused: %s\n",
              formal_r.error.c_str());

  std::printf(
      "M11_VERDICT_PROGRESS_CONSOLE_DEMO_OK items=8 "
      "done=6 failed=2 workers=1,4 deterministic=true "
      "canonical_hash=%016llx formal_assets_present=0 "
      "console_width=100 console_lines=%lld "
      "partial_console_lines=%lld "
      "partial_snapshot_events=8 "
      "formal_nonzero_refused=true "
      "toy_fixture=true real_thread_batch=true\n",
      static_cast<unsigned long long>(
          merged.verdict_render.verdict.canonical_hash),
      static_cast<long long>(console.line_count),
      static_cast<long long>(partial.line_count));
  return 0;
}
