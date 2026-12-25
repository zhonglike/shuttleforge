// M11 progress console batch demo (advance20,
// 2026-12-26): runs a real toy-fixture import batch
// (6 items, item2 deliberately corrupt, 1 worker for
// a deterministic event order) through the advance18
// progress event stream and prints the advance20
// console snapshot sequence -- PARTIAL snapshots at
// the queued-block and each terminal-flush
// checkpoint, final snapshot byte-identical to the
// advance19 fixed-width renderer. Self-checks before
// the OK line: batch ok, stream valid, DONE=5 /
// FAILED=1, formal_assets_present == 0 (toy fixture,
// never formal), every snapshot line exactly the
// configured width, final snapshot not PARTIAL.
// Exit 0 with M11_PROGRESS_CONSOLE_BATCH_DEMO_OK on
// success, 2 on a named refusal, 3 on a failed
// self-check. CPU software layer only; real GPU
// NOT_VERIFIED, carrier 0/4, template 0/7, READY
// NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_progress_console_batch_demo.cpp
//   -pthread -o /tmp/m11_progress_console_batch_demo
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance20.h"

using namespace wf::milestone;
namespace fs = std::filesystem;

namespace {

bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}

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

int refuse(const std::string& error) {
  std::fprintf(stderr,
               "M11_PROGRESS_CONSOLE_BATCH_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M11_PROGRESS_CONSOLE_BATCH_DEMO_CHECK_"
               "FAILED:%s\n",
               what);
  return 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);

  ToyFiles files("wf_adv20_progress_console_demo");
  std::vector<ImportBatchItem> items;
  std::vector<std::string> req_ids;
  for (int i = 0; i < 6; ++i) {
    const std::string id = "item" + std::to_string(i);
    ImportBatchItem item =
        make_item(files, id, "req_" + id, 100 - i, nullptr);
    item.input.qem_stats_sink =
        [](const LodGenerationJob&,
           const std::vector<LodLevelStats>&) {};
    items.push_back(std::move(item));
    req_ids.push_back("req_" + id);
  }
  items[2].input.wmfproj_bytes = {0x00, 0x01, 0x02};

  ImportBatchProgressConfig cfg;
  cfg.batch.workers = 1;  // deterministic event order
  const ImportBatchProgressReport report =
      run_import_batch_with_progress(
          items, cfg, toy_requirements(req_ids));
  if (!report.ok()) return refuse(report.error);
  if (!report.stream_validation_error.empty())
    return refuse("STREAM_INVALID:" +
                  report.stream_validation_error);
  if (report.formal_assets_present != 0)
    return check_failed("formal_assets_present != 0");
  const auto kind_count = [&report](const char* kind) {
    const auto it = report.event_kind_counts.find(kind);
    return it == report.event_kind_counts.end()
               ? std::int64_t{0}
               : it->second;
  };
  if (kind_count("QUEUED") != 6 || kind_count("DONE") != 5 ||
      kind_count("FAILED") != 1)
    return check_failed("kind counts != QUEUED=6 DONE=5 "
                        "FAILED=1");

  ImportBatchProgressTextConfig text_cfg;
  text_cfg.width = 100;
  text_cfg.expect_formal_assets_zero = true;
  const ImportBatchProgressSnapshotSequence seq =
      render_import_batch_progress_snapshot_sequence(report,
                                                     text_cfg);
  if (!seq.ok()) return refuse(seq.error);
  if (seq.snapshots.size() != 7)
    return check_failed("snapshots != 7 (queued block + "
                        "6 terminal checkpoints)");
  if (seq.formal_assets_present != 0)
    return check_failed("sequence formal_assets_present "
                        "!= 0");
  for (std::size_t s = 0; s < seq.snapshots.size(); ++s) {
    const std::string& snap = seq.snapshots[s];
    std::size_t pos = 0;
    while (pos < snap.size()) {
      const std::size_t nl = snap.find('\n', pos);
      const std::size_t len =
          (nl == std::string::npos ? snap.size() : nl) - pos;
      if (len != 100)
        return check_failed("snapshot line width != 100");
      if (nl == std::string::npos) break;
      pos = nl + 1;
    }
    const bool last = s + 1 == seq.snapshots.size();
    if (!last && !contains(snap, "PARTIAL events="))
      return check_failed("checkpoint snapshot not "
                          "PARTIAL-marked");
    if (last && contains(snap, "PARTIAL"))
      return check_failed("final snapshot PARTIAL-marked");
    std::printf(
        "M11_PROGRESS_SNAPSHOT %zu/%zu events=%lld/%zu\n%s",
        s + 1, seq.snapshots.size(),
        static_cast<long long>(seq.snapshot_event_counts[s]),
        report.events.size(), snap.c_str());
  }
  const ImportBatchProgressText full =
      render_import_batch_progress_text(report, text_cfg);
  if (!full.ok()) return refuse(full.error);
  if (seq.snapshots.back() != full.text)
    return check_failed("final snapshot != advance19 "
                        "renderer text");

  std::printf(
      "M11_PROGRESS_CONSOLE_BATCH_DEMO_OK items=6 done=5 "
      "failed=1 snapshots=%zu events=%zu "
      "formal_assets_present=0 toy_fixture=true "
      "real_batch=true workers=1\n",
      seq.snapshots.size(), report.events.size());
  return 0;
}
