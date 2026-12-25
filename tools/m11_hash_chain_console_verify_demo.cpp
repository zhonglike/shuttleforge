// Shuttleforge M11 hash-chain console verify demo
// (advance32, 2026-12-26): runs a real toy-fixture
// import batch (8 items, item2 deliberately
// corrupt, item5 checkpoint observer throws,
// reverse-sleep job-start observer so completion
// order interleaves against schedule order) at
// workers={1,4} through the real std::thread
// worker pool -- TWICE (two full rounds) --
// asserts formal_assets_present == 0 on every run
// (toy fixture, never formal), chains the five
// deterministic segments (advance31), then
// render_import_batch_hash_chain_console() renders
// the fixed-width console verify rows (one row per
// segment: index, segment name, prev hash, segment
// hash, OK link verdict, payload; every line
// exactly 100 wide) after re-verifying the linkage
// segment by segment. The console text must be
// identical across both full rounds and across
// workers=1/4 (live order excluded). Failure
// isolation: DONE=6 / FAILED=2 (item2 + item5) at
// both worker counts, neighbours unaffected.
// Probes: tampered segment payload / prev-hash /
// order / final hash, a forged nonzero formal
// count and an out-of-range width refuse by name
// in the console render with no text and no rows;
// workers!=1,4 refuses upstream. Exit 0 with
// M11_HASH_CHAIN_CONSOLE_VERIFY_DEMO_OK on success,
// 2 on a named refusal, 3 on a failed self-check.
// CPU software layer only; real GPU NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_hash_chain_console_verify_demo.cpp
//   -pthread
//   -o /tmp/m11_hash_chain_console_verify_demo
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

#include "weftforge/render/m8_m11_advance32.h"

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
      "M11_HASH_CHAIN_CONSOLE_VERIFY_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M11_PROGRESS_STREAM_HASH_CHAIN_DEMO_CHECK_"
               "FAILED:%s\n",
               what);
  return 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);

  ToyFiles files("wf_adv32_hash_chain_console_demo");
  // Two full rounds of workers=1/4 real thread
  // batches; canonical + chain hashes must agree
  // across rounds (live order may differ).
  std::vector<ImportBatchProgressStreamHashChain> rounds;
  for (int round = 0; round < 2; ++round) {
    std::vector<ImportBatchProgressReport> reports;
    for (const int workers : {1, 4}) {
      reports.push_back(run_batch(files, workers));
      const ImportBatchProgressReport& report =
          reports.back();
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
          "round=%d run workers=%d formal_assets_present=0 "
          "done=6 failed=2 events=%zu\n",
          round, workers, report.events.size());
    }
    ImportBatchProgressStreamHashChain chained =
        render_import_batch_progress_stream_hash_chain(
            reports, {1, 4});
    if (!chained.ok()) return refuse(chained.error);
    rounds.push_back(std::move(chained));
  }
  const ImportBatchProgressStreamHashChain& merged =
      rounds[0];
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  std::fputs(merged.merged_text.c_str(), stdout);
  if (!merged.deterministic || !merged.canonical_equal ||
      !merged.stream.stream_counts_equal ||
      !merged.stream.terminal_equal)
    return check_failed(
        "canonical/stream summary differs across "
        "workers=1/4");
  if (merged.formal_assets_present != 0 ||
      merged.stream.formal_assets_present != 0)
    return check_failed("formal_assets_present != 0");
  if (merged.segments.size() != 5 ||
      merged.chain_hash == 0 ||
      merged.chain_hash != merged.segments.back().hash ||
      merged.hash != merged.chain_hash)
    return check_failed("hash chain shape drift");
  const char* want_names[5] = {"genesis_canonical",
                               "deterministic_report",
                               "stream_counts",
                               "terminal_table",
                               "verdict_footer"};
  for (std::size_t i = 0; i < merged.segments.size(); ++i) {
    if (merged.segments[i].name != want_names[i])
      return check_failed("hash chain segment order drift");
    if (i > 0 &&
        merged.segments[i].prev_hash !=
            merged.segments[i - 1].hash)
      return check_failed("hash chain linkage drift");
  }
  // Cross-round determinism: canonical + chain hash
  // identical over two full real-thread rounds.
  std::printf(
      "round_hashes canonical_round0=%016llx "
      "canonical_round1=%016llx chain_round0=%016llx "
      "chain_round1=%016llx\n",
      static_cast<unsigned long long>(
          rounds[0].canonical_hash),
      static_cast<unsigned long long>(
          rounds[1].canonical_hash),
      static_cast<unsigned long long>(rounds[0].chain_hash),
      static_cast<unsigned long long>(rounds[1].chain_hash));
  if (rounds[0].canonical_hash != rounds[1].canonical_hash ||
      rounds[0].chain_hash != rounds[1].chain_hash ||
      !rounds[1].deterministic)
    return check_failed(
        "canonical/chain hash differs across rounds");
  // Console verify rows over both rounds: fixed
  // width 100, five OK rows, text identical across
  // rounds (deterministic payloads only).
  std::vector<ImportBatchHashChainConsole> consoles;
  for (const ImportBatchProgressStreamHashChain& round :
       rounds) {
    ImportBatchHashChainConsole console =
        render_import_batch_hash_chain_console(round);
    if (!console.ok()) return refuse(console.error);
    consoles.push_back(std::move(console));
  }
  const ImportBatchHashChainConsole& console = consoles[0];
  std::fputs(console.text.c_str(), stdout);
  for (const std::string& line : console.lines)
    std::printf("%s\n", line.c_str());
  if (console.rows.size() != 5 ||
      console.segment_count != 5 ||
      console.chain_hash != merged.chain_hash ||
      console.formal_assets_present != 0 ||
      !console.verification.verified ||
      consoles[1].text != console.text ||
      consoles[1].hash != console.hash)
    return check_failed("console verify shape drift");
  {
    std::size_t pos = 0;
    int text_lines = 0;
    while (pos < console.text.size()) {
      const std::size_t nl = console.text.find('\n', pos);
      if (nl == std::string::npos ||
          nl - pos != 100)
        return check_failed("console line width != 100");
      ++text_lines;
      pos = nl + 1;
    }
    if (text_lines != 8)
      return check_failed("console text lines != 8");
  }
  for (std::size_t i = 0; i < console.rows.size(); ++i) {
    const std::string& row = console.rows[i];
    char hex[17];
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      merged.segments[i].prev_hash));
    if (row.find(want_names[i]) == std::string::npos ||
        row.find(" OK ") == std::string::npos ||
        row.find(hex) == std::string::npos)
      return check_failed("console row content drift");
    std::snprintf(hex, sizeof(hex), "%016llx",
                  static_cast<unsigned long long>(
                      merged.segments[i].hash));
    if (row.find(hex) == std::string::npos)
      return check_failed("console row hash drift");
  }
  if (console.text.find("[HASH CHAIN CONSOLE VERIFY]") ==
          std::string::npos ||
      console.text.find("chain_verified=true") ==
          std::string::npos ||
      console.text.find("formal_assets_present=0") ==
          std::string::npos)
    return check_failed("console header/footer drift");
  {
    const std::string& text = merged.merged_text;
    if (text.rfind(merged.stream.merged_text, 0) != 0)
      return check_failed("stream merge not verbatim");
    for (const char* needle :
         {"[PROGRESS EVENT STREAM] workers=1",
          "[PROGRESS EVENT STREAM] workers=4",
          "[DETERMINISTIC HASH CHAIN] segments=5",
          "segment=genesis_canonical",
          "segment=verdict_footer",
          "item=item2 kind=FAILED",
          "item=item5 kind=FAILED"})
      if (text.find(needle) == std::string::npos)
        return check_failed("merged chain content missing");
    const std::size_t last_nl =
        text.rfind('\n', text.size() - 2);
    const std::string footer =
        text.substr(last_nl + 1, text.size() - last_nl - 2);
    if (footer.rfind("formal_assets_present=0 ", 0) != 0 ||
        footer.find("chain_hash=") == std::string::npos ||
        footer.find("chain_verified=true") ==
            std::string::npos ||
        footer.find("deterministic=true") ==
            std::string::npos)
      return check_failed(
          "merged footer last line formal_assets_"
          "present!=0");
  }
  // Chain verify round-trip + tamper probes.
  const ImportBatchHashChainVerification verified =
      verify_import_batch_hash_chain_segments(
          merged.segments, merged.chain_hash);
  if (!verified.ok() || !verified.verified ||
      verified.chain_hash != merged.chain_hash)
    return check_failed("chain verify round-trip drift");
  auto tampered = [&merged](
                      const std::vector<
                          ImportBatchHashChainSegment>& segs,
                      std::uint64_t expected,
                      const char* needle, const char* what) {
    const ImportBatchHashChainVerification v =
        verify_import_batch_hash_chain_segments(segs,
                                               expected);
    if (v.ok() || v.verified || !v.lines.empty() ||
        v.error.find(needle) == std::string::npos)
      return check_failed(what);
    // The console render refuses the same tamper by
    // name, with no text and no rows.
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(segs,
                                               expected);
    if (c.ok() || !c.text.empty() || !c.rows.empty() ||
        !c.lines.empty() ||
        c.error.find(needle) == std::string::npos)
      return check_failed(what);
    std::printf("tampered_chain_refused: %s\n",
                c.error.c_str());
    return 0;
  };
  {
    auto segs = merged.segments;
    segs[2].payload += " forged=1";
    if (int rc = tampered(segs, merged.chain_hash,
                          "SEGMENT_HASH_MISMATCH",
                          "tampered payload not refused"))
      return rc;
  }
  {
    auto segs = merged.segments;
    segs[3].prev_hash ^= 1u;
    if (int rc = tampered(segs, merged.chain_hash,
                          "SEGMENT_PREV_MISMATCH",
                          "tampered prev not refused"))
      return rc;
  }
  {
    auto segs = merged.segments;
    std::swap(segs[1], segs[2]);
    if (int rc = tampered(segs, merged.chain_hash,
                          "SEGMENT_NAME_MISMATCH",
                          "reordered segments not refused"))
      return rc;
  }
  if (int rc = tampered(merged.segments,
                        merged.chain_hash ^ 1u,
                        "FINAL_HASH_MISMATCH",
                        "forged final hash not refused"))
    return rc;
  // Render-layer probes need reports: one more
  // workers=1/4 pair (real threads) for forgeries.
  std::vector<ImportBatchProgressReport> reports;
  for (const int workers : {1, 4})
    reports.push_back(run_batch(files, workers));
  const ImportBatchProgressStreamHashChain bad_workers =
      render_import_batch_progress_stream_hash_chain(
          reports, {1, 2});
  if (bad_workers.ok() || !bad_workers.merged_text.empty() ||
      bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
          std::string::npos)
    return check_failed("workers!=1,4 not refused");
  std::printf("workers_not_1_4_refused: %s\n",
              bad_workers.error.c_str());
  std::vector<ImportBatchProgressReport> forged = reports;
  forged[1].formal_assets_present = 1;
  const ImportBatchProgressStreamHashChain forged_r =
      render_import_batch_progress_stream_hash_chain(
          forged, {1, 4});
  if (forged_r.ok() || !forged_r.merged_text.empty() ||
      forged_r.error.find("FORMAL_ASSETS_PRESENT") ==
          std::string::npos)
    return check_failed("forged formal not refused");
  std::printf("forged_formal_refused: %s\n",
              forged_r.error.c_str());

  {
    ImportBatchHashChainConsoleConfig forged_formal;
    forged_formal.formal_assets_present = 1;
    const ImportBatchHashChainConsole c =
        render_import_batch_hash_chain_console(
            merged, forged_formal);
    if (c.ok() || !c.text.empty() || !c.rows.empty() ||
        c.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("console forged formal not refused");
    std::printf("console_forged_formal_refused: %s\n",
                c.error.c_str());
    ImportBatchHashChainConsoleConfig narrow;
    narrow.width = 80;
    const ImportBatchHashChainConsole c2 =
        render_import_batch_hash_chain_console(merged,
                                               narrow);
    if (c2.ok() || !c2.text.empty() || !c2.rows.empty() ||
        c2.error.find("WIDTH_INVALID:80") ==
            std::string::npos)
      return check_failed("console narrow width not refused");
    std::printf("console_width_refused: %s\n",
                c2.error.c_str());
    ImportBatchHashChainConsoleConfig wide;
    wide.width = 140;
    const ImportBatchHashChainConsole c3 =
        render_import_batch_hash_chain_console(merged, wide);
    if (!c3.ok() || c3.chain_hash != merged.chain_hash ||
        c3.rows.size() != 5 || c3.rows[0].size() != 140)
      return check_failed("console wide render drift");
  }

  std::printf(
      "M11_HASH_CHAIN_CONSOLE_VERIFY_DEMO_OK items=8 "
      "done=6 failed=2 workers=1,4 rounds=2 "
      "deterministic=true canonical_hash=%016llx "
      "canonical_equal=true chain_hash=%016llx "
      "chain_segments=5 chain_verified=true "
      "cross_round_canonical_equal=true "
      "cross_round_chain_equal=true "
      "console_rows=5 console_width=100 "
      "console_link_ok=5 console_text_equal_rounds=true "
      "console_hash=%016llx "
      "events_workers1=%lld events_workers4=%lld "
      "formal_assets_present=0 toy_fixture=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<unsigned long long>(merged.canonical_hash),
      static_cast<unsigned long long>(merged.chain_hash),
      static_cast<unsigned long long>(console.hash),
      static_cast<long long>(
          merged.stream.runs[0].event_count),
      static_cast<long long>(
          merged.stream.runs[1].event_count));
  return 0;
}
