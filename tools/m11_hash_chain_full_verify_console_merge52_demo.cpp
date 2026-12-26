// Shuttleforge M11 hash-chain full verify x
// console merge demo (advance52 D group):
// advance51 console tail x hash-chain full verify
// joined to the console / deterministic merge,
// five segments fully re-verified, five
// deterministic_console rows appended,
// formal_assets_present=0 footer last, toy fixture
// not formal; see the advance52 block before the
// final OK line. Earlier advance40-51 layers
// below.
// Shuttleforge M11 console tail x hash chain full
// verify demo (advance51 C group): advance50
// deterministic merge x console tail joined to the
// hash-chain full verify, two real-thread rounds
// (workers={1,4} twice, text/hash identical, five
// chain_full_verify segment lines, formal=0 footer
// last, toy fixture not formal; see the advance51
// block before the final OK line). Earlier
// advance40-50 layers below.
// Shuttleforge M11 deterministic merge x console
// tail demo (advance50 C group): advance49 hash-
// chain tail x deterministic merge joined to the
// console tail line over the same real thread
// rounds (workers={1,4} twice, text/hash identical,
// five segments fully re-verified, console_tail
// line appended, formal_assets_present=0 footer
// last, toy fixture not formal; see the advance50
// block before the final summary). Earlier layers:
// Shuttleforge M11 hash-chain tail x deterministic
// merge demo (advance49 C group): advance48 console
// merge x hash-chain tail joined to the
// deterministic merge over the same real thread
// rounds (workers={1,4} twice, text/hash identical,
// five segments fully re-verified, deterministic_
// merge rows appended, formal_assets_present=0
// footer last, toy fixture not formal; see the
// advance49 block before the final summary).
// Earlier layers:
// Shuttleforge M11 console merge x hash-chain tail
// demo (advance48 C group): advance47 deterministic
// tail x console merge joined to the hash-chain
// tail line over the same real thread rounds
// (workers={1,4} twice, text/hash identical, five
// segments fully re-verified, hash_chain_tail line
// appended, formal_assets_present=0 footer last;
// see the advance48 block before the final
// summary). Earlier layers:
// Shuttleforge M11 deterministic tail x console
// merge demo (advance47 C group): advance46 hash-
// chain full-segment listing x deterministic tail
// joined to the console merge over the same real
// thread rounds (workers={1,4} twice, text/hash
// identical, five segments fully re-verified,
// console merge rows aligned row-for-row,
// formal_assets_present=0 footer last; see the
// advance47 block before the final summary).
// Earlier layers:
// Shuttleforge M11 hash-chain full x deterministic
// tail demo (advance46 C group): advance45 console
// tail x hash-chain full-segment listing joined to
// the deterministic tail line over the same real
// thread rounds (workers={1,4} twice, text/hash
// identical, five segments fully re-verified,
// formal_assets_present=0 footer last; see the
// advance46 block before the final summary).
// Earlier layers:
// Shuttleforge M11 console tail x hash chain
// full demo (advance45 C group): advance44
// deterministic merged console tail joined to
// the hash-chain full-segment listing, five
// segments fully re-verified and listed in
// order, console rows crossed, workers={1,4}
// two real-thread rounds (see the advance45
// block before the final summary). Earlier
// layers:
// Shuttleforge M11 deterministic merged x
// console tail demo (advance44 C group):
// advance43 chain-tail deterministic merged
// report joined to the console tail line, five
// segments fully re-verified, console rows
// crossed, workers={1,4} two real-thread rounds
// (see the advance44 block before the final
// summary). Earlier layers:
// Shuttleforge M11 chain tail x deterministic
// merged demo (advance43 C group): advance42
// hash-chain tail verification joined to the
// deterministic report merge, five segments
// fully re-verified, workers={1,4} two real-
// thread rounds (see the advance43 block before
// the final summary). Earlier layers:
// Shuttleforge M11 console merge x chain tail
// verify demo (advance42 C group): advance41
// console merged report joined to the hash-
// chain tail line verification, five segments
// fully re-verified, workers={1,4} two real-
// thread rounds (see the advance42 block before
// the final summary). Earlier layers:
// Shuttleforge M11 tail x console merged
// report demo (advance41 C group): advance40
// deterministic tail joined to the console
// verify rows, workers={1,4} two real-thread
// rounds (see the advance41 block before the
// final summary). Earlier layers:
// Shuttleforge M11 chain full x deterministic
// report tail demo (advance40): advance39
// full-segment chain verification joined to the
// deterministic report tail, workers={1,4} two
// real-thread rounds (see the advance40 block
// before the final summary). Earlier layers:
// Shuttleforge M11 console merge x hash chain
// full demo (advance39): advance38 merged verify
// text joined to the five-segment hash chain,
// full-segment re-verification, workers={1,4} two
// real-thread rounds (see the advance39 block
// before the final summary). Earlier layers:
// Shuttleforge M11 chain-tail console merge
// demo (advance38, 2026-12-26): eight toy
// import items (DONE6/FAILED2: item2 corrupt,
// item5 checkpoint) through the real std::thread
// batch at workers={1,4}, two full rounds; each
// round renders the advance34 three-section merged
// report, runs the advance35 full-segment verify,
// and then render_import_batch_full_verify_
// console_merged_report() joins verify + report
// into one fixed-width document: header, [1/2]
// full-verify text verbatim (five segment rows),
// [2/2] console merged report verbatim,
// merged_hash line (scope = lines before it),
// formal_assets_present=0 footer last (toy
// fixture, never formal -- written out). The
// merged text and hash must agree across both
// real-thread rounds (live order excluded),
// formal=0 throughout. Then render_import_batch_
// merged_report_hash_chain_tail() joins that
// merged text to the deterministic five-segment
// hash-chain tail line (every segment re-verified
// name/order/prev/payload/recomputed hash/final
// chain_hash, crossed against the verify rows,
// tail line last carrying segments=5, chain_hash
// and formal_assets_present=0; both rounds tail
// identically). Then render_import_batch_chain_
// tail_console_merge() joins that chain-tail report
// to the advance32 console verify rows in one
// merged report (tailed text verbatim, console
// text verbatim, five console rows aligned
// row-for-row against the segments and the verify
// rows, formal_assets_present=0 footer last, toy
// fixture not formal written out; both real-thread
// rounds merge identically). Probes: tampering any
// segment payload, a forged report footer, a
// forged tail line, tampering any console row, a
// forged console footer, a formal-assets claim and
// workers!=1,4 refuse by name through the merge /
// tail / console merge with no text; lower-layer
// console/merged forgery probes retained. Pure
// text over caller reports; real GPU
// NOT_VERIFIED, carrier 0/4, template 0/7, READY
// NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/m11_hash_chain_full_verify_console_merge52_demo.cpp
//   -pthread
//   -o /tmp/m11_hash_chain_full_verify_console_merge52_demo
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

#include "weftforge/render/m8_m11_advance52_aicl_m11.h"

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
      "M11_CHAIN_TAIL_DETERMINISTIC_MERGED_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(stderr,
               "M11_CHAIN_TAIL_CONSOLE_MERGE_DEMO_CHECK_"
               "FAILED:%s\n",
               what);
  return 3;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("M11_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);

  ToyFiles files("wf_adv44_deterministic_merged_console_tail_demo");
  // Two full rounds of workers=1/4 real thread
  // batches; the consolidated report text must
  // agree across rounds (live order may differ).
  std::vector<ImportBatchMergedChainConsoleReport> rounds;
  std::vector<ImportBatchMergedReportChainFullVerify>
      verify_rounds;
  std::vector<ImportBatchFullVerifyConsoleMergedReport>
      merged_rounds;
  std::vector<std::vector<ImportBatchProgressReport>>
      round_reports;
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
    ImportBatchMergedChainConsoleReport merged =
        render_import_batch_merged_chain_console_report(
            reports, {1, 4});
    if (!merged.ok()) return refuse(merged.error);
    ImportBatchMergedReportChainFullVerify verify =
        verify_import_batch_merged_report_chain_full(
            reports, {1, 4});
    if (!verify.ok()) return refuse(verify.error);
    if (verify.chain_hash != merged.chain_hash ||
        verify.report_hash != merged.report_hash ||
        verify.segment_count != 5 ||
        verify.section_count != 3 ||
        verify.formal_assets_present != 0 ||
        !verify.toy_fixture_not_formal)
      return check_failed("full verify round drift");
    ImportBatchFullVerifyConsoleMergedReport merged36 =
        render_import_batch_full_verify_console_merged_report(
            reports, {1, 4});
    if (!merged36.ok()) return refuse(merged36.error);
    if (merged36.chain_hash != merged.chain_hash ||
        merged36.report_hash != merged.report_hash ||
        merged36.segment_count != 5 ||
        merged36.section_count != 3 ||
        merged36.formal_assets_present != 0 ||
        !merged36.toy_fixture_not_formal ||
        merged36.verify.hash != verify.hash ||
        merged36.report.hash != merged.hash)
      return check_failed("full verify merged round drift");
    merged_rounds.push_back(std::move(merged36));
    verify_rounds.push_back(std::move(verify));
    rounds.push_back(std::move(merged));
    round_reports.push_back(std::move(reports));
  }
  const ImportBatchMergedChainConsoleReport& merged =
      rounds[0];
  std::fputs(merged.text.c_str(), stdout);
  for (const std::string& line : merged.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "round_hashes chain_round0=%016llx "
      "chain_round1=%016llx deterministic_round0=%016llx "
      "deterministic_round1=%016llx merged_round0=%016llx "
      "merged_round1=%016llx report_round0=%016llx "
      "report_round1=%016llx text_round0=%016llx "
      "text_round1=%016llx\n",
      static_cast<unsigned long long>(rounds[0].chain_hash),
      static_cast<unsigned long long>(rounds[1].chain_hash),
      static_cast<unsigned long long>(
          rounds[0].deterministic_hash),
      static_cast<unsigned long long>(
          rounds[1].deterministic_hash),
      static_cast<unsigned long long>(rounds[0].merged_hash),
      static_cast<unsigned long long>(rounds[1].merged_hash),
      static_cast<unsigned long long>(rounds[0].report_hash),
      static_cast<unsigned long long>(rounds[1].report_hash),
      static_cast<unsigned long long>(rounds[0].hash),
      static_cast<unsigned long long>(rounds[1].hash));
  if (rounds[1].text != merged.text ||
      rounds[1].hash != merged.hash ||
      rounds[1].report_hash != merged.report_hash ||
      rounds[1].merged_hash != merged.merged_hash ||
      rounds[1].chain_hash != merged.chain_hash ||
      rounds[1].deterministic_hash !=
          merged.deterministic_hash)
    return check_failed(
        "consolidated report differs across real-thread "
        "rounds");
  const ImportBatchMergedReportChainFullVerify& verify =
      verify_rounds[0];
  std::fputs(verify.text.c_str(), stdout);
  for (const std::string& line : verify.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "verify_round_hashes verify_round0=%016llx "
      "verify_round1=%016llx chain_hash=%016llx "
      "report_hash=%016llx segments=5 sections=3 "
      "formal_assets_present=0\n",
      static_cast<unsigned long long>(verify_rounds[0].hash),
      static_cast<unsigned long long>(verify_rounds[1].hash),
      static_cast<unsigned long long>(verify.chain_hash),
      static_cast<unsigned long long>(verify.report_hash));
  if (verify_rounds[1].text != verify.text ||
      verify_rounds[1].hash != verify.hash ||
      verify_rounds[1].chain_hash != verify.chain_hash ||
      verify.segments.size() != 5 ||
      verify.segments.back().hash != verify.chain_hash)
    return check_failed(
        "full verify differs across real-thread rounds");
  for (std::size_t i = 0; i < verify.segments.size(); ++i)
    if (!verify.segments[i].link_ok ||
        !verify.segments[i].console_row_ok ||
        (i > 0 && verify.segments[i].prev_hash !=
                      verify.segments[i - 1].hash))
      return check_failed("full verify segment link drift");
  // Advance36 merged document: [1/2] verify +
  // [2/2] console merged report, one fixed-width
  // text, identical across real-thread rounds.
  const ImportBatchFullVerifyConsoleMergedReport&
      merged36 = merged_rounds[0];
  std::fputs(merged36.text.c_str(), stdout);
  for (const std::string& line : merged36.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged_round_hashes merged_round0=%016llx "
      "merged_round1=%016llx merged_hash=%016llx "
      "merged_lines=%lld verify_lines=%lld "
      "report_lines=%lld formal_assets_present=0\n",
      static_cast<unsigned long long>(merged_rounds[0].hash),
      static_cast<unsigned long long>(merged_rounds[1].hash),
      static_cast<unsigned long long>(merged36.merged_hash),
      static_cast<long long>(merged36.line_count),
      static_cast<long long>(merged36.verify_line_count),
      static_cast<long long>(merged36.report_line_count));
  if (merged_rounds[1].text != merged36.text ||
      merged_rounds[1].hash != merged36.hash ||
      merged_rounds[1].merged_hash != merged36.merged_hash ||
      merged36.line_count !=
          1 + 1 + merged36.verify_line_count + 1 +
              merged36.report_line_count + 1 + 1 + 1 ||
      merged36.verify_line_count != verify.line_count ||
      merged36.report_line_count != merged.line_count ||
      !merged36.deterministic_verdict ||
      !merged36.per_run_hashes_equal)
    return check_failed(
        "full verify merged report differs across "
        "real-thread rounds");
  {
    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos < merged36.text.size()) {
      const std::size_t nl = merged36.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged36 line width != 100");
      lines.push_back(
          merged36.text.substr(pos, nl - pos));
      pos = nl + 1;
    }
    auto has = [](const std::string& line,
                  const char* needle) {
      return line.find(needle) != std::string::npos;
    };
    if (static_cast<std::int64_t>(lines.size()) !=
            merged36.line_count ||
        !has(lines.front(),
             "[FULL VERIFY X MERGED REPORT] segments=5") ||
        !has(lines.front(), "formal_assets_present=0") ||
        !has(lines[1], "[1/2] FULL SEGMENT VERIFY") ||
        !has(lines[static_cast<std::size_t>(
                 2 + merged36.verify_line_count)],
             "[2/2] CONSOLE MERGED REPORT") ||
        !has(lines[lines.size() - 3], "merged_hash=") ||
        !has(lines[lines.size() - 3],
             "scope=lines_before_merged_hash_line") ||
        !has(lines.back(), "formal_assets_present=0") ||
        !has(lines.back(), "toy_fixture_not_formal=true") ||
        !has(lines.back(), "real_gpu=NOT_VERIFIED"))
      return check_failed("merged36 section shape drift");
    std::string scope;
    for (std::size_t i = 0; i + 3 < lines.size(); ++i) {
      scope += lines[i];
      scope += '\n';
    }
    if (advance20_detail::fnv1a(scope) !=
            merged36.merged_hash ||
        advance20_detail::fnv1a(merged36.text) !=
            merged36.hash)
      return check_failed("merged36 hash drift");
  }
  if (!merged.deterministic_verdict ||
      !merged.per_run_hashes_equal ||
      merged.formal_assets_present != 0 ||
      merged.console.rows.size() != 5 ||
      merged.console_line_count != 8 ||
      merged.merged_line_count != merged.merged.line_count ||
      !merged.toy_fixture_not_formal ||
      merged.chain_hash == 0 ||
      merged.deterministic_hash == 0 ||
      merged.merged_hash == 0 || merged.report_hash == 0)
    return check_failed("consolidated report shape drift");
  // Section order + fixed width + footer last.
  {
    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos < merged.text.size()) {
      const std::size_t nl = merged.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged line width != 100");
      lines.push_back(merged.text.substr(pos, nl - pos));
      pos = nl + 1;
    }
    if (static_cast<std::int64_t>(lines.size()) !=
        merged.line_count)
      return check_failed("merged line count drift");
    auto find_line = [&lines](const char* needle) {
      for (std::size_t i = 0; i < lines.size(); ++i)
        if (lines[i].find(needle) != std::string::npos)
          return static_cast<std::int64_t>(i);
      return std::int64_t{-1};
    };
    const std::int64_t header =
        find_line("[MERGED+CONSOLE REPORT]");
    const std::int64_t merged_at =
        find_line("[1/3 ADVANCE33 MERGED TEXT]");
    const std::int64_t console_at =
        find_line("[2/3 ADVANCE32 CHAIN CONSOLE VERIFY "
                  "ROWS]");
    const std::int64_t verdict_at =
        find_line("[3/3 CONSOLIDATED VERDICT]");
    const std::int64_t report_hash_at =
        find_line("report_hash=");
    if (header != 0 || merged_at != 1 ||
        console_at != 2 + merged.merged_line_count ||
        verdict_at != console_at + 1 + 8 ||
        report_hash_at != verdict_at + 1 ||
        report_hash_at + 2 !=
            static_cast<std::int64_t>(lines.size()) ||
        lines[2].find("[CHAIN+DETERMINISTIC MERGED]") ==
            std::string::npos ||
        lines[static_cast<std::size_t>(console_at) + 1]
                .find("[HASH CHAIN CONSOLE VERIFY]") ==
            std::string::npos)
      return check_failed("report section order drift");
    const char* want_names[5] = {"genesis_canonical",
                                 "deterministic_report",
                                 "stream_counts",
                                 "terminal_table",
                                 "verdict_footer"};
    for (std::size_t i = 0; i < 5; ++i)
      if (lines[static_cast<std::size_t>(console_at) + 3 +
                i] != merged.console.rows[i] ||
          lines[static_cast<std::size_t>(console_at) + 3 +
                i] != lines[6 + i] ||
          lines[static_cast<std::size_t>(console_at) + 3 + i]
                  .find(want_names[i]) ==
              std::string::npos ||
          lines[static_cast<std::size_t>(console_at) + 3 + i]
                  .find(" OK ") == std::string::npos)
        return check_failed("console row section drift");
    if (lines.back().rfind("formal_assets_present=0 ", 0) !=
            0 ||
        lines.back().find("toy_fixture_not_formal=true") ==
            std::string::npos ||
        lines.back().find("real_gpu=NOT_VERIFIED") ==
            std::string::npos)
      return check_failed("report footer drift");
    // report_hash verifiable from the text alone.
    std::string preimage;
    for (std::int64_t i = 0; i < report_hash_at; ++i) {
      preimage += lines[static_cast<std::size_t>(i)];
      preimage += '\n';
    }
    if (advance20_detail::fnv1a(preimage) !=
        merged.report_hash)
      return check_failed("report_hash preimage drift");
    if (advance20_detail::fnv1a(merged.text) != merged.hash)
      return check_failed("report text hash drift");
  }
  // Explicit merged+console overload agrees.
  {
    const ImportBatchMergedChainConsoleReport explicit_r =
        render_import_batch_merged_chain_console_report(
            merged.merged, merged.console);
    if (!explicit_r.ok() || explicit_r.text != merged.text ||
        explicit_r.report_hash != merged.report_hash)
      return check_failed("explicit overload drift");
  }

  // Forgery probes: no text on any refusal.
  auto refused_pair =
      [](const ImportBatchChainDeterministicMerged& merged_in,
         const ImportBatchHashChainConsole& console,
         const ImportBatchMergedChainConsoleReportConfig& cfg,
         const char* needle, const char* what) {
        const ImportBatchMergedChainConsoleReport m =
            render_import_batch_merged_chain_console_report(
                merged_in, console, cfg);
        if (m.ok() || !m.text.empty() || !m.lines.empty() ||
            m.error.find(needle) == std::string::npos)
          return check_failed(what);
        std::printf("forged_refused: %s\n", m.error.c_str());
        return 0;
      };
  const ImportBatchMergedChainConsoleReportConfig cfg;
  {
    auto console = merged.console;
    console.rows[2][60] =
        console.rows[2][60] == 'x' ? 'y' : 'x';
    if (int rc = refused_pair(merged.merged, console, cfg,
                              "CONSOLE_ROW_DISAGREE",
                              "tampered console row"))
      return rc;
  }
  {
    auto merged_in = merged.merged;
    const std::size_t at = merged_in.text.find("canonical");
    if (at == std::string::npos)
      return check_failed("probe setup: canonical");
    merged_in.text[at] = 'C';
    if (int rc = refused_pair(merged_in, merged.console, cfg,
                              "MERGED_HASH_DRIFT",
                              "tampered merged text"))
      return rc;
    auto forged_hash = merged.merged;
    forged_hash.merged_hash ^= 1u;
    if (int rc = refused_pair(forged_hash, merged.console,
                              cfg, "MERGED_VERDICT_DRIFT",
                              "forged merged_hash"))
      return rc;
  }
  {
    auto merged_in = merged.merged;
    merged_in.formal_assets_present = 1;
    if (int rc = refused_pair(merged_in, merged.console, cfg,
                              "FORMAL_ASSETS_PRESENT",
                              "forged formal count"))
      return rc;
    ImportBatchMergedChainConsoleReportConfig narrow;
    narrow.width = 80;
    if (int rc = refused_pair(merged.merged, merged.console,
                              narrow, "WIDTH_INVALID:80",
                              "narrow width"))
      return rc;
    ImportBatchMergedChainConsoleReportConfig mismatch;
    mismatch.width = 140;
    if (int rc = refused_pair(merged.merged, merged.console,
                              mismatch, "MERGED_LINE_SHAPE",
                              "width mismatch"))
      return rc;
    ImportBatchMergedChainConsoleReportConfig unasserted;
    unasserted.toy_fixture_not_formal = false;
    if (int rc = refused_pair(merged.merged, merged.console,
                              unasserted,
                              "TOY_FIXTURE_NOT_ASSERTED",
                              "unasserted toy fixture"))
      return rc;
  }
  // Workers other than {1,4} refuse with no text
  // (reports from the real thread rounds above).
  {
    const ImportBatchMergedChainConsoleReport bad =
        render_import_batch_merged_chain_console_report(
            round_reports[0], {1, 2});
    if (bad.ok() || !bad.text.empty() ||
        bad.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("workers!=1,4 not refused");
    std::printf("workers_not_1_4_refused: %s\n",
                bad.error.c_str());
    std::vector<ImportBatchProgressReport> forged =
        round_reports[0];
    forged[1].formal_assets_present = 1;
    const ImportBatchMergedChainConsoleReport forged_r =
        render_import_batch_merged_chain_console_report(
            forged, {1, 4});
    if (forged_r.ok() || !forged_r.text.empty() ||
        forged_r.error.find("FORMAL") == std::string::npos)
      return check_failed("forged formal report not refused");
    std::printf("forged_formal_refused: %s\n",
                forged_r.error.c_str());
  }

  // Advance35 segment/section tamper probes: any
  // segment payload or report section tamper
  // refuses by name with no text.
  {
    const ImportBatchProgressStreamHashChain chain =
        render_import_batch_progress_stream_hash_chain(
            round_reports[0], {1, 4});
    if (!chain.ok()) return refuse(chain.error);
    const ImportBatchMergedReportChainFullVerify explicit_v =
        verify_import_batch_merged_report_chain_full(
            merged, chain.segments);
    if (!explicit_v.ok() || explicit_v.hash != verify.hash ||
        explicit_v.text != verify.text)
      return check_failed("full verify explicit drift");
    for (std::size_t i = 0; i < chain.segments.size();
         ++i) {
      auto segments = chain.segments;
      segments[i].payload += "x";
      const ImportBatchMergedReportChainFullVerify v =
          verify_import_batch_merged_report_chain_full(
              merged, segments);
      if (v.ok() || !v.text.empty() || !v.segments.empty() ||
          v.error.find("SEGMENT_HASH_MISMATCH") ==
              std::string::npos)
        return check_failed("segment tamper not refused");
      std::printf("segment_tamper_refused: %s\n",
                  v.error.c_str());
    }
    auto forged_report = merged;
    const std::size_t at =
        forged_report.text.rfind("formal_assets_present=0");
    if (at == std::string::npos)
      return check_failed("probe setup: footer");
    forged_report.text[at + 22] = '1';
    const ImportBatchMergedReportChainFullVerify v2 =
        verify_import_batch_merged_report_chain_full(
            forged_report, chain.segments);
    if (v2.ok() || !v2.text.empty() ||
        v2.error.find("SECTION_DRIFT") == std::string::npos)
      return check_failed("footer tamper not refused");
    std::printf("footer_tamper_refused: %s\n",
                v2.error.c_str());
    const ImportBatchMergedReportChainFullVerify v3 =
        verify_import_batch_merged_report_chain_full(
            round_reports[0], {1, 2});
    if (v3.ok() || !v3.text.empty() ||
        v3.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("verify workers!=1,4 not refused");
    std::printf("verify_workers_refused: %s\n",
                v3.error.c_str());
    // Advance36 merge probes: segment tamper /
    // footer tamper / formal claim / workers refuse
    // through the merge with no text.
    for (std::size_t i = 0; i < chain.segments.size();
         ++i) {
      auto segments = chain.segments;
      segments[i].payload += "x";
      const ImportBatchFullVerifyConsoleMergedReport m =
          render_import_batch_full_verify_console_merged_report(
              merged, segments);
      if (m.ok() || !m.text.empty() || !m.lines.empty() ||
          m.error.find("FULL_VERIFY_REFUSED") ==
              std::string::npos ||
          m.error.find("SEGMENT_HASH_MISMATCH") ==
              std::string::npos ||
          m.formal_assets_present != 0)
        return check_failed(
            "merged segment tamper not refused");
      std::printf("merged_segment_tamper_refused: %s\n",
                  m.error.c_str());
    }
    const ImportBatchFullVerifyConsoleMergedReport m2 =
        render_import_batch_full_verify_console_merged_report(
            forged_report, chain.segments);
    if (m2.ok() || !m2.text.empty() ||
        m2.error.find("FULL_VERIFY_REFUSED") ==
            std::string::npos)
      return check_failed("merged footer tamper not refused");
    std::printf("merged_footer_tamper_refused: %s\n",
                m2.error.c_str());
    ImportBatchFullVerifyConsoleMergedReportConfig formal;
    formal.formal_assets_present = 1;
    const ImportBatchFullVerifyConsoleMergedReport m3 =
        render_import_batch_full_verify_console_merged_report(
            merged, chain.segments, formal);
    if (m3.ok() || !m3.text.empty() ||
        m3.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged formal claim not refused");
    std::printf("merged_formal_refused: %s\n",
                m3.error.c_str());
    const ImportBatchFullVerifyConsoleMergedReport m4 =
        render_import_batch_full_verify_console_merged_report(
            round_reports[0], {1, 2});
    if (m4.ok() || !m4.text.empty() ||
        m4.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged workers!=1,4 not refused");
    std::printf("merged_workers_refused: %s\n",
                m4.error.c_str());
    // Explicit report+segments overload agrees.
    const ImportBatchFullVerifyConsoleMergedReport expl =
        render_import_batch_full_verify_console_merged_report(
            merged, chain.segments);
    if (!expl.ok() || expl.hash != merged36.hash ||
        expl.text != merged36.text)
      return check_failed("merged explicit overload drift");
  }

  // Advance37: advance36 merged report text joined
  // to the deterministic five-segment hash-chain
  // tail line. Both real-thread rounds (workers=
  // {1,4}) must tail to identical text/hash; every
  // segment is re-verified (name/order/prev/
  // payload/recomputed hash/final chain_hash) and
  // crossed against the verify rows, tail line last
  // with formal_assets_present=0 (toy fixture, not
  // formal).
  const ImportBatchMergedReportHashChainTail tail_round0 =
      render_import_batch_merged_report_hash_chain_tail(
          round_reports[0], {1, 4});
  if (!tail_round0.ok()) return refuse(tail_round0.error);
  const ImportBatchMergedReportHashChainTail tail_round1 =
      render_import_batch_merged_report_hash_chain_tail(
          round_reports[1], {1, 4});
  if (!tail_round1.ok()) return refuse(tail_round1.error);
  std::fputs(tail_round0.text.c_str(), stdout);
  for (const std::string& line : tail_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "tail_round_hashes tail_round0=%016llx "
      "tail_round1=%016llx chain_hash=%016llx "
      "tail_lines=%lld merged_lines=%lld segments=5 "
      "formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(tail_round0.hash),
      static_cast<unsigned long long>(tail_round1.hash),
      static_cast<unsigned long long>(tail_round0.chain_hash),
      static_cast<long long>(tail_round0.line_count),
      static_cast<long long>(tail_round0.merged_line_count));
  if (tail_round1.text != tail_round0.text ||
      tail_round1.hash != tail_round0.hash ||
      tail_round1.chain_hash != tail_round0.chain_hash ||
      tail_round0.chain_hash != merged36.chain_hash ||
      tail_round0.segment_count != 5 ||
      tail_round0.segments.size() != 5 ||
      tail_round0.segments.back().hash !=
          tail_round0.chain_hash ||
      tail_round0.segments.back().name != "verdict_footer" ||
      tail_round0.merged_line_count != merged36.line_count ||
      tail_round0.line_count != merged36.line_count + 1 ||
      tail_round0.formal_assets_present != 0 ||
      !tail_round0.toy_fixture_not_formal ||
      !tail_round0.deterministic_verdict ||
      !tail_round0.per_run_hashes_equal ||
      tail_round0.text.rfind(merged36.text, 0) != 0 ||
      tail_round0.tail_line.rfind(
          "chain_tail segments=5 chain_hash=", 0) != 0 ||
      tail_round0.tail_line.find(
          "formal_assets_present=0") == std::string::npos)
    return check_failed(
        "hash chain tail differs across real-thread rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < tail_round0.text.size()) {
      const std::size_t nl =
          tail_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("tail line width != 100");
      last_line = tail_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != tail_round0.line_count ||
        last_line != tail_round0.tail_line)
      return check_failed("tail last line drift");
  }
  // Explicit merged+segments and handed-text verify
  // agree with the reports overload exactly.
  {
    const ImportBatchProgressStreamHashChain tail_chain =
        render_import_batch_progress_stream_hash_chain(
            round_reports[0], {1, 4});
    if (!tail_chain.ok()) return refuse(tail_chain.error);
    const ImportBatchMergedReportHashChainTail expl =
        render_import_batch_merged_report_hash_chain_tail(
            merged36, tail_chain.segments);
    if (!expl.ok() || expl.hash != tail_round0.hash ||
        expl.text != tail_round0.text)
      return check_failed("tail explicit overload drift");
    const ImportBatchMergedReportHashChainTail verified =
        verify_import_batch_merged_report_hash_chain_tail_text(
            merged36, tail_chain.segments, tail_round0.text);
    if (!verified.ok() || verified.hash != tail_round0.hash)
      return check_failed("tail handed-text verify drift");
    // Probes: tampering any segment, a forged tail
    // line, a formal claim and workers!=1,4 refuse
    // by name with no text.
    for (std::size_t i = 0; i < tail_chain.segments.size();
         ++i) {
      auto segments = tail_chain.segments;
      segments[i].payload += "x";
      const ImportBatchMergedReportHashChainTail bad =
          render_import_batch_merged_report_hash_chain_tail(
              merged36, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_HASH_MISMATCH") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "tail segment tamper not refused");
      std::printf("tail_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_tail = tail_round0.text;
    const std::size_t at = forged_tail.rfind("chain_hash=");
    if (at == std::string::npos)
      return check_failed("probe setup: tail chain_hash");
    forged_tail[at + 11] =
        forged_tail[at + 11] == '0' ? '1' : '0';
    const ImportBatchMergedReportHashChainTail bad_tail =
        verify_import_batch_merged_report_hash_chain_tail_text(
            merged36, tail_chain.segments, forged_tail);
    if (bad_tail.ok() || !bad_tail.text.empty() ||
        bad_tail.error.find("TAIL_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed("forged tail line not refused");
    std::printf("tail_forged_line_refused: %s\n",
                bad_tail.error.c_str());
    ImportBatchMergedReportHashChainTailConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchMergedReportHashChainTail bad_formal =
        render_import_batch_merged_report_hash_chain_tail(
            merged36, tail_chain.segments, formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("tail formal claim not refused");
    std::printf("tail_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchMergedReportHashChainTail bad_workers =
        render_import_batch_merged_report_hash_chain_tail(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("tail workers!=1,4 not refused");
    std::printf("tail_workers_refused: %s\n",
                bad_workers.error.c_str());
  }


  // Advance38: advance37 chain-tail report joined
  // to the advance32 console verify rows in one
  // merged report. Both real-thread rounds
  // (workers={1,4}) must merge to identical
  // text/hash; console rows align row-for-row
  // against the segments and verify rows, footer
  // formal_assets_present=0 last (toy fixture, not
  // formal, written out).
  const ImportBatchChainTailConsoleMerge console_round0 =
      render_import_batch_chain_tail_console_merge(
          round_reports[0], {1, 4});
  if (!console_round0.ok()) return refuse(console_round0.error);
  const ImportBatchChainTailConsoleMerge console_round1 =
      render_import_batch_chain_tail_console_merge(
          round_reports[1], {1, 4});
  if (!console_round1.ok()) return refuse(console_round1.error);
  std::fputs(console_round0.text.c_str(), stdout);
  for (const std::string& line : console_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "console_round_hashes console_round0=%016llx "
      "console_round1=%016llx chain_hash=%016llx "
      "console_lines=%lld tailed_lines=%lld segments=5 "
      "console_rows=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(console_round0.hash),
      static_cast<unsigned long long>(console_round1.hash),
      static_cast<unsigned long long>(console_round0.chain_hash),
      static_cast<long long>(console_round0.line_count),
      static_cast<long long>(console_round0.tailed_line_count));
  if (console_round1.text != console_round0.text ||
      console_round1.hash != console_round0.hash ||
      console_round1.chain_hash != console_round0.chain_hash ||
      console_round0.chain_hash != tail_round0.chain_hash ||
      console_round0.segment_count != 5 ||
      console_round0.console.rows.size() != 5 ||
      console_round0.tailed_line_count !=
          tail_round0.line_count ||
      console_round0.console_line_count != 8 ||
      console_round0.line_count !=
          tail_round0.line_count + 8 + 1 ||
      console_round0.formal_assets_present != 0 ||
      !console_round0.toy_fixture_not_formal ||
      !console_round0.deterministic_verdict ||
      !console_round0.per_run_hashes_equal ||
      console_round0.text.rfind(tail_round0.text, 0) != 0 ||
      console_round0.text.compare(
          tail_round0.text.size(),
          console_round0.console.text.size(),
          console_round0.console.text) != 0 ||
      console_round0.footer_line !=
          "console_merge rows=5 toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "chain tail console merge differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < console_round0.text.size()) {
      const std::size_t nl =
          console_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("console merge line width != 100");
      last_line = console_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != console_round0.line_count ||
        last_line != console_round0.footer_line)
      return check_failed("console merge footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (console_round0.console.rows[i].find(
              console_round0.tailed.segments[i].name) ==
              std::string::npos ||
          console_round0.tailed.merged.verify.segments[i]
                  .name !=
              console_round0.tailed.segments[i].name)
        return check_failed("console row alignment drift");
  }
  {
    const ImportBatchChainTailConsoleMerge expl =
        render_import_batch_chain_tail_console_merge(
            console_round0.tailed, console_round0.console);
    if (!expl.ok() || expl.hash != console_round0.hash ||
        expl.text != console_round0.text)
      return check_failed("console explicit overload drift");
    const ImportBatchChainTailConsoleMerge verified =
        verify_import_batch_chain_tail_console_merge_text(
            console_round0.tailed, console_round0.console,
            console_round0.text);
    if (!verified.ok() || verified.hash != console_round0.hash)
      return check_failed("console handed-text verify drift");
    // Probes: tampering any console row, a forged
    // footer, a formal claim and workers!=1,4 refuse
    // by name with no text.
    for (std::size_t i = 0;
         i < console_round0.console.rows.size(); ++i) {
      ImportBatchHashChainConsole console =
          console_round0.console;
      console.rows[i][10] =
          console.rows[i][10] == 'x' ? 'y' : 'x';
      const ImportBatchChainTailConsoleMerge bad =
          render_import_batch_chain_tail_console_merge(
              console_round0.tailed, console);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("CONSOLE_ROW_TEXT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "console row tamper not refused");
      std::printf("console_row_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_footer = console_round0.text;
    const std::size_t at =
        forged_footer.rfind("formal_assets_present=0");
    if (at == std::string::npos)
      return check_failed("probe setup: console footer");
    forged_footer[at + 22] = '1';
    const ImportBatchChainTailConsoleMerge bad_footer =
        verify_import_batch_chain_tail_console_merge_text(
            console_round0.tailed, console_round0.console,
            forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed("forged console footer not refused");
    std::printf("console_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchChainTailConsoleMergeConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchChainTailConsoleMerge bad_formal =
        render_import_batch_chain_tail_console_merge(
            console_round0.tailed, console_round0.console,
            formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("console formal claim not refused");
    std::printf("console_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchChainTailConsoleMerge bad_workers =
        render_import_batch_chain_tail_console_merge(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("console workers!=1,4 not refused");
    std::printf("console_workers_refused: %s\n",
                bad_workers.error.c_str());
  }

  // Advance39: advance38 merged verify text joined
  // to the five-segment hash chain, full-segment
  // re-verification. Both real-thread rounds
  // (workers={1,4}) must merge to identical
  // text/hash; every segment re-verified and
  // crossed against console/verify rows, footer
  // formal_assets_present=0 last (toy fixture, not
  // formal, written out).
  const ImportBatchConsoleMergeChainFull chain_round0 =
      render_import_batch_console_merge_chain_full(
          round_reports[0], {1, 4});
  if (!chain_round0.ok()) return refuse(chain_round0.error);
  const ImportBatchConsoleMergeChainFull chain_round1 =
      render_import_batch_console_merge_chain_full(
          round_reports[1], {1, 4});
  if (!chain_round1.ok()) return refuse(chain_round1.error);
  std::fputs(chain_round0.text.c_str(), stdout);
  for (const std::string& line : chain_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "chain_round_hashes chain_round0=%016llx "
      "chain_round1=%016llx chain_hash=%016llx "
      "chain_lines=%lld merged_lines=%lld segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(chain_round0.hash),
      static_cast<unsigned long long>(chain_round1.hash),
      static_cast<unsigned long long>(chain_round0.chain_hash),
      static_cast<long long>(chain_round0.line_count),
      static_cast<long long>(chain_round0.merged_line_count));
  if (chain_round1.text != chain_round0.text ||
      chain_round1.hash != chain_round0.hash ||
      chain_round1.chain_hash != chain_round0.chain_hash ||
      chain_round0.chain_hash != console_round0.chain_hash ||
      chain_round0.segment_count != 5 ||
      chain_round0.segments.size() != 5 ||
      !chain_round0.verification.ok() ||
      !chain_round0.verification.verified ||
      chain_round0.merged_line_count !=
          console_round0.line_count ||
      chain_round0.line_count !=
          console_round0.line_count + 7 ||
      chain_round0.formal_assets_present != 0 ||
      !chain_round0.toy_fixture_not_formal ||
      !chain_round0.deterministic_verdict ||
      !chain_round0.per_run_hashes_equal ||
      chain_round0.text.rfind(console_round0.text, 0) != 0 ||
      chain_round0.footer_line !=
          "chain_full_merge segments=5 "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "console merge chain full differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < chain_round0.text.size()) {
      const std::size_t nl =
          chain_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("chain full line width != 100");
      last_line = chain_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != chain_round0.line_count ||
        last_line != chain_round0.footer_line)
      return check_failed("chain full footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (chain_round0.segments[i].name !=
              console_round0.tailed.segments[i].name ||
          (i > 0 && chain_round0.segments[i].prev_hash !=
                        chain_round0.segments[i - 1].hash))
        return check_failed("chain segment alignment drift");
  }
  {
    const ImportBatchConsoleMergeChainFull expl =
        render_import_batch_console_merge_chain_full(
            chain_round0.merged, chain_round0.segments);
    if (!expl.ok() || expl.hash != chain_round0.hash ||
        expl.text != chain_round0.text)
      return check_failed("chain explicit overload drift");
    const ImportBatchConsoleMergeChainFull verified =
        verify_import_batch_console_merge_chain_full_text(
            chain_round0.merged, chain_round0.segments,
            chain_round0.text);
    if (!verified.ok() || verified.hash != chain_round0.hash)
      return check_failed("chain handed-text verify drift");
    // Probes: tampering any segment payload, a forged
    // footer, a formal claim and workers!=1,4 refuse
    // by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = chain_round0.segments;
      segments[i].payload += "x";
      const ImportBatchConsoleMergeChainFull bad =
          render_import_batch_console_merge_chain_full(
              chain_round0.merged, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed("segment tamper not refused");
      std::printf("segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_footer = chain_round0.text;
    const std::size_t at =
        forged_footer.rfind("formal_assets_present=0");
    if (at == std::string::npos)
      return check_failed("probe setup: chain footer");
    forged_footer[at + 22] = '1';
    const ImportBatchConsoleMergeChainFull bad_footer =
        verify_import_batch_console_merge_chain_full_text(
            chain_round0.merged, chain_round0.segments,
            forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed("forged chain footer not refused");
    std::printf("chain_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchConsoleMergeChainFullConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchConsoleMergeChainFull bad_formal =
        render_import_batch_console_merge_chain_full(
            chain_round0.merged, chain_round0.segments,
            formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("chain formal claim not refused");
    std::printf("chain_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchConsoleMergeChainFull bad_workers =
        render_import_batch_console_merge_chain_full(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("chain workers!=1,4 not refused");
    std::printf("chain_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "console_merge_chain_full segments=5 "
      "segments_reverified=5 chain_lines=%lld "
      "chain_hash=%016llx chain_text_hash=%016llx "
      "chain_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(chain_round0.line_count),
      static_cast<unsigned long long>(chain_round0.chain_hash),
      static_cast<unsigned long long>(chain_round0.hash));


  // Advance40: advance39 full-segment chain
  // verification joined to the deterministic
  // report tail. Both real-thread rounds
  // (workers={1,4}) must tail to identical
  // text/hash; five segments re-verified,
  // deterministic_hash/per-run hashes crossed,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchChainFullDeterministicTail tail40_round0 =
      render_import_batch_chain_full_deterministic_tail(
          round_reports[0], {1, 4});
  if (!tail40_round0.ok()) return refuse(tail40_round0.error);
  const ImportBatchChainFullDeterministicTail tail40_round1 =
      render_import_batch_chain_full_deterministic_tail(
          round_reports[1], {1, 4});
  if (!tail40_round1.ok()) return refuse(tail40_round1.error);
  std::fputs(tail40_round0.text.c_str(), stdout);
  for (const std::string& line : tail40_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "tail40_round_hashes tail40_round0=%016llx "
      "tail40_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx tail40_lines=%lld "
      "base_lines=%lld segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(tail40_round0.hash),
      static_cast<unsigned long long>(tail40_round1.hash),
      static_cast<unsigned long long>(tail40_round0.chain_hash),
      static_cast<unsigned long long>(
          tail40_round0.deterministic_hash),
      static_cast<long long>(tail40_round0.line_count),
      static_cast<long long>(tail40_round0.base_line_count));
  if (tail40_round1.text != tail40_round0.text ||
      tail40_round1.hash != tail40_round0.hash ||
      tail40_round1.chain_hash != tail40_round0.chain_hash ||
      tail40_round0.chain_hash != chain_round0.chain_hash ||
      tail40_round0.deterministic_hash !=
          chain_round0.deterministic_hash ||
      tail40_round0.segment_count != 5 ||
      tail40_round0.segments.size() != 5 ||
      !tail40_round0.verification.ok() ||
      !tail40_round0.verification.verified ||
      tail40_round0.base_line_count !=
          chain_round0.line_count ||
      tail40_round0.line_count != chain_round0.line_count + 4 ||
      tail40_round0.formal_assets_present != 0 ||
      !tail40_round0.toy_fixture_not_formal ||
      !tail40_round0.deterministic_verdict ||
      !tail40_round0.per_run_hashes_equal ||
      tail40_round0.per_run_deterministic_hashes.size() != 2 ||
      tail40_round0.per_run_deterministic_hashes[0] !=
          tail40_round0.per_run_deterministic_hashes[1] ||
      tail40_round0.text.rfind(chain_round0.text, 0) != 0 ||
      tail40_round0.footer_line !=
          "chain_full_deterministic_tail segments=5 "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "chain full deterministic tail differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < tail40_round0.text.size()) {
      const std::size_t nl = tail40_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("tail40 line width != 100");
      last_line = tail40_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != tail40_round0.line_count ||
        last_line != tail40_round0.footer_line)
      return check_failed("tail40 footer drift");
    const ImportBatchChainFullDeterministicTail expl =
        render_import_batch_chain_full_deterministic_tail(
            chain_round0, chain_round0.segments,
            tail40_round0.deterministic);
    if (!expl.ok() || expl.hash != tail40_round0.hash ||
        expl.text != tail40_round0.text)
      return check_failed("tail40 explicit overload drift");
    const ImportBatchChainFullDeterministicTail verified =
        verify_import_batch_chain_full_deterministic_tail_text(
            chain_round0, chain_round0.segments,
            tail40_round0.deterministic, tail40_round0.text);
    if (!verified.ok() || verified.hash != tail40_round0.hash)
      return check_failed("tail40 handed-text verify drift");
    // Probes: tampered segment, forged footer,
    // forged deterministic hash, formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = chain_round0.segments;
      segments[i].payload += "x";
      const ImportBatchChainFullDeterministicTail bad =
          render_import_batch_chain_full_deterministic_tail(
              chain_round0, segments,
              tail40_round0.deterministic);
      if (bad.ok() || !bad.text.empty() || !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed("tail40 segment tamper not refused");
      std::printf("tail40_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_footer = tail40_round0.text;
    const std::size_t at =
        forged_footer.rfind("formal_assets_present=0");
    if (at == std::string::npos)
      return check_failed("probe setup: tail40 footer");
    forged_footer[at + 22] = '1';
    const ImportBatchChainFullDeterministicTail bad_footer =
        verify_import_batch_chain_full_deterministic_tail_text(
            chain_round0, chain_round0.segments,
            tail40_round0.deterministic, forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed("forged tail40 footer not refused");
    std::printf("tail40_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchDeterministicReport forged_det =
        tail40_round0.deterministic;
    forged_det.deterministic_hash ^= 1;
    const ImportBatchChainFullDeterministicTail bad_det =
        render_import_batch_chain_full_deterministic_tail(
            chain_round0, chain_round0.segments, forged_det);
    if (bad_det.ok() || !bad_det.text.empty() ||
        bad_det.error.find("DETERMINISTIC_HASH_DISAGREE") ==
            std::string::npos)
      return check_failed("forged deterministic not refused");
    std::printf("tail40_forged_deterministic_refused: %s\n",
                bad_det.error.c_str());
    ImportBatchChainFullDeterministicTailConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchChainFullDeterministicTail bad_formal =
        render_import_batch_chain_full_deterministic_tail(
            chain_round0, chain_round0.segments,
            tail40_round0.deterministic, formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("tail40 formal claim not refused");
    std::printf("tail40_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchChainFullDeterministicTail bad_workers =
        render_import_batch_chain_full_deterministic_tail(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("tail40 workers!=1,4 not refused");
    std::printf("tail40_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "chain_full_deterministic_tail segments=5 "
      "segments_reverified=5 tail40_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "tail40_text_hash=%016llx "
      "tail40_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(tail40_round0.line_count),
      static_cast<unsigned long long>(tail40_round0.chain_hash),
      static_cast<unsigned long long>(
          tail40_round0.deterministic_hash),
      static_cast<unsigned long long>(tail40_round0.hash));


  // Advance41 (C group): advance40 deterministic
  // tail joined to the console verify rows in one
  // merged report. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; five console rows align
  // row-for-row against the segments, tail text +
  // console text verbatim, footer
  // formal_assets_present=0 last (toy fixture, not
  // formal, written out).
  const ImportBatchTailConsoleMergedReport merged41_round0 =
      render_import_batch_tail_console_merged_report(
          round_reports[0], {1, 4});
  if (!merged41_round0.ok()) return refuse(merged41_round0.error);
  const ImportBatchTailConsoleMergedReport merged41_round1 =
      render_import_batch_tail_console_merged_report(
          round_reports[1], {1, 4});
  if (!merged41_round1.ok()) return refuse(merged41_round1.error);
  std::fputs(merged41_round0.text.c_str(), stdout);
  for (const std::string& line : merged41_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged41_round_hashes merged41_round0=%016llx "
      "merged41_round1=%016llx chain_hash=%016llx "
      "console_hash=%016llx merged41_lines=%lld "
      "tail_lines=%lld console_lines=8 segments=5 "
      "console_rows=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged41_round0.hash),
      static_cast<unsigned long long>(merged41_round1.hash),
      static_cast<unsigned long long>(
          merged41_round0.chain_hash),
      static_cast<unsigned long long>(
          merged41_round0.console_hash),
      static_cast<long long>(merged41_round0.line_count),
      static_cast<long long>(
          merged41_round0.tail_line_count));
  if (merged41_round1.text != merged41_round0.text ||
      merged41_round1.hash != merged41_round0.hash ||
      merged41_round1.chain_hash !=
          merged41_round0.chain_hash ||
      merged41_round0.chain_hash != tail40_round0.chain_hash ||
      merged41_round0.deterministic_hash !=
          tail40_round0.deterministic_hash ||
      merged41_round0.console_hash !=
          tail40_round0.console_hash ||
      merged41_round0.segment_count != 5 ||
      merged41_round0.console_rows != 5 ||
      merged41_round0.console.rows.size() != 5 ||
      merged41_round0.tail_line_count !=
          tail40_round0.line_count ||
      merged41_round0.console_line_count != 8 ||
      merged41_round0.line_count !=
          tail40_round0.line_count + 8 + 1 ||
      merged41_round0.formal_assets_present != 0 ||
      !merged41_round0.toy_fixture_not_formal ||
      !merged41_round0.deterministic_verdict ||
      !merged41_round0.per_run_hashes_equal ||
      merged41_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged41_round0.per_run_deterministic_hashes[0] !=
          merged41_round0.per_run_deterministic_hashes[1] ||
      merged41_round0.text.rfind(tail40_round0.text, 0) != 0 ||
      merged41_round0.text.compare(
          tail40_round0.text.size(),
          merged41_round0.console.text.size(),
          merged41_round0.console.text) != 0 ||
      merged41_round0.footer_line !=
          "tail_console_merged segments=5 console_rows=5 "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "tail console merged report differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged41_round0.text.size()) {
      const std::size_t nl =
          merged41_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged41 line width != 100");
      last_line = merged41_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged41_round0.line_count ||
        last_line != merged41_round0.footer_line)
      return check_failed("merged41 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (merged41_round0.console.rows[i].find(
              merged41_round0.tail.segments[i].name) ==
              std::string::npos ||
          merged41_round0.console.rows[i].find(" OK ") ==
              std::string::npos)
        return check_failed("merged41 row alignment drift");
    const ImportBatchTailConsoleMergedReport expl =
        render_import_batch_tail_console_merged_report(
            merged41_round0.tail, merged41_round0.console);
    if (!expl.ok() || expl.hash != merged41_round0.hash ||
        expl.text != merged41_round0.text)
      return check_failed("merged41 explicit overload drift");
    const ImportBatchTailConsoleMergedReport verified =
        verify_import_batch_tail_console_merged_report_text(
            merged41_round0.tail, merged41_round0.console,
            merged41_round0.text);
    if (!verified.ok() || verified.hash != merged41_round0.hash)
      return check_failed("merged41 handed-text verify drift");
    // Probes: tampering any console row, a forged
    // footer, a formal claim and workers!=1,4
    // refuse by name with no text.
    for (std::size_t i = 0;
         i < merged41_round0.console.rows.size(); ++i) {
      ImportBatchHashChainConsole console =
          merged41_round0.console;
      console.rows[i][10] =
          console.rows[i][10] == 'x' ? 'y' : 'x';
      const ImportBatchTailConsoleMergedReport bad =
          render_import_batch_tail_console_merged_report(
              merged41_round0.tail, console);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("CONSOLE_ROW_") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "merged41 console row tamper not refused");
      std::printf("merged41_console_row_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_footer = merged41_round0.text;
    const std::size_t at =
        forged_footer.rfind("formal_assets_present=0");
    if (at == std::string::npos)
      return check_failed("probe setup: merged41 footer");
    forged_footer[at + 22] = '1';
    const ImportBatchTailConsoleMergedReport bad_footer =
        verify_import_batch_tail_console_merged_report_text(
            merged41_round0.tail, merged41_round0.console,
            forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged41 footer not refused");
    std::printf("merged41_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchTailConsoleMergedReportConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchTailConsoleMergedReport bad_formal =
        render_import_batch_tail_console_merged_report(
            merged41_round0.tail, merged41_round0.console,
            formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged41 formal claim not refused");
    std::printf("merged41_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchTailConsoleMergedReport bad_workers =
        render_import_batch_tail_console_merged_report(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged41 workers!=1,4 not refused");
    std::printf("merged41_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "tail_console_merged_report segments=5 "
      "console_rows=5 console_rows_aligned=true "
      "merged41_lines=%lld chain_hash=%016llx "
      "console_hash=%016llx merged41_text_hash=%016llx "
      "merged41_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged41_round0.line_count),
      static_cast<unsigned long long>(
          merged41_round0.chain_hash),
      static_cast<unsigned long long>(
          merged41_round0.console_hash),
      static_cast<unsigned long long>(merged41_round0.hash));


  // Advance42 (C group): advance41 console merged
  // report joined to the hash-chain tail line
  // verification. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified and console rows aligned
  // row-for-row, chain_tail line appended, footer
  // formal_assets_present=0 last (toy fixture, not
  // formal, written out).
  const ImportBatchConsoleMergeChainTailVerify
      merged42_round0 =
          render_import_batch_console_merge_chain_tail_verify(
              round_reports[0], {1, 4});
  if (!merged42_round0.ok())
    return refuse(merged42_round0.error);
  const ImportBatchConsoleMergeChainTailVerify
      merged42_round1 =
          render_import_batch_console_merge_chain_tail_verify(
              round_reports[1], {1, 4});
  if (!merged42_round1.ok())
    return refuse(merged42_round1.error);
  std::fputs(merged42_round0.text.c_str(), stdout);
  for (const std::string& line : merged42_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged42_round_hashes merged42_round0=%016llx "
      "merged42_round1=%016llx chain_hash=%016llx "
      "console_hash=%016llx merged42_lines=%lld "
      "merged41_lines=%lld segments=5 "
      "segments_reverified=5 console_rows=5 "
      "formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged42_round0.hash),
      static_cast<unsigned long long>(merged42_round1.hash),
      static_cast<unsigned long long>(
          merged42_round0.chain_hash),
      static_cast<unsigned long long>(
          merged42_round0.console_hash),
      static_cast<long long>(merged42_round0.line_count),
      static_cast<long long>(
          merged42_round0.merged_line_count));
  if (merged42_round1.text != merged42_round0.text ||
      merged42_round1.hash != merged42_round0.hash ||
      merged42_round1.chain_hash !=
          merged42_round0.chain_hash ||
      merged42_round0.chain_hash !=
          merged41_round0.chain_hash ||
      merged42_round0.deterministic_hash !=
          merged41_round0.deterministic_hash ||
      merged42_round0.console_hash !=
          merged41_round0.console_hash ||
      merged42_round0.segment_count != 5 ||
      merged42_round0.segments_reverified != 5 ||
      merged42_round0.console_rows != 5 ||
      merged42_round0.segments.size() != 5 ||
      merged42_round0.merged_line_count !=
          merged41_round0.line_count ||
      merged42_round0.line_count !=
          merged41_round0.line_count + 5 + 1 + 1 ||
      merged42_round0.formal_assets_present != 0 ||
      !merged42_round0.toy_fixture_not_formal ||
      !merged42_round0.deterministic_verdict ||
      !merged42_round0.per_run_hashes_equal ||
      merged42_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged42_round0.per_run_deterministic_hashes[0] !=
          merged42_round0.per_run_deterministic_hashes[1] ||
      merged42_round0.text.rfind(merged41_round0.text, 0) !=
          0 ||
      merged42_round0.tail_line.rfind(
          "chain_tail segments=5 chain_hash=", 0) != 0 ||
      merged42_round0.tail_line.find(
          "formal_assets_present=0") == std::string::npos ||
      merged42_round0.footer_line !=
          "console_merge_chain_tail segments=5 "
          "rows=5 toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "console merge chain tail verify differs across "
        "rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    std::string tail_line;
    while (pos < merged42_round0.text.size()) {
      const std::size_t nl =
          merged42_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged42 line width != 100");
      tail_line = last_line;
      last_line = merged42_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    while (!tail_line.empty() && tail_line.back() == ' ')
      tail_line.pop_back();
    if (text_lines != merged42_round0.line_count ||
        last_line != merged42_round0.footer_line ||
        tail_line != merged42_round0.tail_line)
      return check_failed("merged42 footer/tail drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged42_round0.segments[i].prev_hash,
              merged42_round0.segments[i].name,
              merged42_round0.segments[i].payload) !=
              merged42_round0.segments[i].hash ||
          merged42_round0.merged.console.rows[i].find(
              merged42_round0.segments[i].name) ==
              std::string::npos ||
          merged42_round0.merged.console.rows[i].find(
              " OK ") == std::string::npos ||
          (i > 0 && merged42_round0.segments[i].prev_hash !=
                        merged42_round0.segments[i - 1].hash))
        return check_failed("merged42 segment/row drift");
    const ImportBatchConsoleMergeChainTailVerify expl =
        render_import_batch_console_merge_chain_tail_verify(
            merged42_round0.merged, merged42_round0.segments);
    if (!expl.ok() || expl.hash != merged42_round0.hash ||
        expl.text != merged42_round0.text)
      return check_failed("merged42 explicit overload drift");
    const ImportBatchConsoleMergeChainTailVerify verified =
        verify_import_batch_console_merge_chain_tail_verify_text(
            merged42_round0.merged, merged42_round0.segments,
            merged42_round0.text);
    if (!verified.ok() || verified.hash != merged42_round0.hash)
      return check_failed("merged42 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // chain_tail line, a forged footer, a formal
    // claim and workers!=1,4 refuse by name with
    // no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged42_round0.segments;
      segments[i].payload += "x";
      const ImportBatchConsoleMergeChainTailVerify bad =
          render_import_batch_console_merge_chain_tail_verify(
              merged42_round0.merged, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "merged42 segment tamper not refused");
      std::printf("merged42_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_tail = merged42_round0.text;
    const std::size_t at =
        forged_tail.rfind("\nchain_tail segments=5");
    if (at == std::string::npos)
      return check_failed("probe setup: merged42 tail");
    const std::size_t hash_at =
        forged_tail.find("chain_hash=", at);
    if (hash_at == std::string::npos)
      return check_failed("probe setup: merged42 chain_hash");
    forged_tail[hash_at + 11] =
        forged_tail[hash_at + 11] == '0' ? '1' : '0';
    const ImportBatchConsoleMergeChainTailVerify bad_tail =
        verify_import_batch_console_merge_chain_tail_verify_text(
            merged42_round0.merged, merged42_round0.segments,
            forged_tail);
    if (bad_tail.ok() || !bad_tail.text.empty() ||
        bad_tail.error.find("TAIL_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed("forged merged42 tail not refused");
    std::printf("merged42_forged_tail_refused: %s\n",
                bad_tail.error.c_str());
    std::string forged_footer = merged42_round0.text;
    const std::size_t fat =
        forged_footer.rfind("formal_assets_present=0");
    if (fat == std::string::npos)
      return check_failed("probe setup: merged42 footer");
    forged_footer[fat + 22] = '1';
    const ImportBatchConsoleMergeChainTailVerify bad_footer =
        verify_import_batch_console_merge_chain_tail_verify_text(
            merged42_round0.merged, merged42_round0.segments,
            forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged42 footer not refused");
    std::printf("merged42_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchConsoleMergeChainTailVerifyConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchConsoleMergeChainTailVerify bad_formal =
        render_import_batch_console_merge_chain_tail_verify(
            merged42_round0.merged, merged42_round0.segments,
            formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged42 formal claim not refused");
    std::printf("merged42_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchConsoleMergeChainTailVerify bad_workers =
        render_import_batch_console_merge_chain_tail_verify(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged42 workers!=1,4 not refused");
    std::printf("merged42_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "console_merge_chain_tail segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_rows_aligned=true merged42_lines=%lld "
      "chain_hash=%016llx console_hash=%016llx "
      "merged42_text_hash=%016llx "
      "merged42_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged42_round0.line_count),
      static_cast<unsigned long long>(
          merged42_round0.chain_hash),
      static_cast<unsigned long long>(
          merged42_round0.console_hash),
      static_cast<unsigned long long>(merged42_round0.hash));


  // Advance43 (C group): advance42 hash-chain tail
  // verification joined to the deterministic
  // report merge. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, chain_tail line + formal footer
  // checked, deterministic report text verbatim,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchChainTailDeterministicMerged
      merged43_round0 =
          render_import_batch_chain_tail_deterministic_merged(
              round_reports[0], {1, 4});
  if (!merged43_round0.ok())
    return refuse(merged43_round0.error);
  const ImportBatchChainTailDeterministicMerged
      merged43_round1 =
          render_import_batch_chain_tail_deterministic_merged(
              round_reports[1], {1, 4});
  if (!merged43_round1.ok())
    return refuse(merged43_round1.error);
  std::fputs(merged43_round0.text.c_str(), stdout);
  for (const std::string& line : merged43_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged43_round_hashes merged43_round0=%016llx "
      "merged43_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged43_lines=%lld "
      "merged42_lines=%lld deterministic_lines=%lld "
      "segments=5 segments_reverified=5 "
      "formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged43_round0.hash),
      static_cast<unsigned long long>(merged43_round1.hash),
      static_cast<unsigned long long>(
          merged43_round0.chain_hash),
      static_cast<unsigned long long>(
          merged43_round0.deterministic_hash),
      static_cast<long long>(merged43_round0.line_count),
      static_cast<long long>(
          merged43_round0.base_line_count),
      static_cast<long long>(
          merged43_round0.deterministic_line_count));
  if (merged43_round1.text != merged43_round0.text ||
      merged43_round1.hash != merged43_round0.hash ||
      merged43_round1.chain_hash !=
          merged43_round0.chain_hash ||
      merged43_round0.chain_hash !=
          merged42_round0.chain_hash ||
      merged43_round0.deterministic_hash !=
          merged42_round0.deterministic_hash ||
      merged43_round0.segment_count != 5 ||
      merged43_round0.segments_reverified != 5 ||
      merged43_round0.segments.size() != 5 ||
      merged43_round0.base_line_count !=
          merged42_round0.line_count ||
      merged43_round0.line_count !=
          merged42_round0.line_count +
              merged43_round0.deterministic_line_count + 1 ||
      merged43_round0.formal_assets_present != 0 ||
      !merged43_round0.toy_fixture_not_formal ||
      !merged43_round0.deterministic_verdict ||
      !merged43_round0.per_run_hashes_equal ||
      merged43_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged43_round0.per_run_deterministic_hashes[0] !=
          merged43_round0.per_run_deterministic_hashes[1] ||
      merged43_round0.text.rfind(merged42_round0.text, 0) !=
          0 ||
      merged43_round0.tail_line != merged42_round0.tail_line ||
      merged43_round0.footer_line !=
          "chain_tail_deterministic_merged segments=5 "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "chain tail deterministic merged differs across "
        "rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged43_round0.text.size()) {
      const std::size_t nl =
          merged43_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged43 line width != 100");
      last_line = merged43_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged43_round0.line_count ||
        last_line != merged43_round0.footer_line)
      return check_failed("merged43 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged43_round0.segments[i].prev_hash,
              merged43_round0.segments[i].name,
              merged43_round0.segments[i].payload) !=
              merged43_round0.segments[i].hash ||
          (i > 0 && merged43_round0.segments[i].prev_hash !=
                        merged43_round0.segments[i - 1].hash))
        return check_failed("merged43 segment drift");
    const ImportBatchChainTailDeterministicMerged expl =
        render_import_batch_chain_tail_deterministic_merged(
            merged43_round0.base,
            merged43_round0.deterministic,
            merged43_round0.segments);
    if (!expl.ok() || expl.hash != merged43_round0.hash ||
        expl.text != merged43_round0.text)
      return check_failed("merged43 explicit overload drift");
    const ImportBatchChainTailDeterministicMerged verified =
        verify_import_batch_chain_tail_deterministic_merged_text(
            merged43_round0.base,
            merged43_round0.deterministic,
            merged43_round0.segments, merged43_round0.text);
    if (!verified.ok() || verified.hash != merged43_round0.hash)
      return check_failed("merged43 handed-text verify drift");
    // Probes: tampering any segment, a forged tail
    // line, a forged deterministic text, a forged
    // footer, a formal claim and workers!=1,4
    // refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged43_round0.segments;
      segments[i].payload += "x";
      const ImportBatchChainTailDeterministicMerged bad =
          render_import_batch_chain_tail_deterministic_merged(
              merged43_round0.base,
              merged43_round0.deterministic, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "merged43 segment tamper not refused");
      std::printf("merged43_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto base = merged43_round0.base;
      base.tail_line =
          "chain_tail segments=5 "
          "chain_hash=0000000000000000 "
          "formal_assets_present=0";
      const ImportBatchChainTailDeterministicMerged bad =
          render_import_batch_chain_tail_deterministic_merged(
              base, merged43_round0.deterministic,
              merged43_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("TAIL_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed("forged merged43 tail not refused");
      std::printf("merged43_forged_tail_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto det = merged43_round0.deterministic;
      const std::size_t at =
          det.deterministic_text.rfind(
              "formal_assets_present=0");
      if (at == std::string::npos)
        return check_failed("probe setup: merged43 det");
      det.deterministic_text[at + 22] = '1';
      const ImportBatchChainTailDeterministicMerged bad =
          render_import_batch_chain_tail_deterministic_merged(
              merged43_round0.base, det,
              merged43_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("DETERMINISTIC_") ==
              std::string::npos)
        return check_failed(
            "forged merged43 deterministic not refused");
      std::printf("merged43_forged_deterministic_refused: "
                  "%s\n",
                  bad.error.c_str());
    }
    std::string forged_footer = merged43_round0.text;
    const std::size_t fat =
        forged_footer.rfind("formal_assets_present=0");
    if (fat == std::string::npos)
      return check_failed("probe setup: merged43 footer");
    forged_footer[fat + 22] = '1';
    const ImportBatchChainTailDeterministicMerged bad_footer =
        verify_import_batch_chain_tail_deterministic_merged_text(
            merged43_round0.base,
            merged43_round0.deterministic,
            merged43_round0.segments, forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged43 footer not refused");
    std::printf("merged43_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchChainTailDeterministicMergedConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchChainTailDeterministicMerged bad_formal =
        render_import_batch_chain_tail_deterministic_merged(
            merged43_round0.base,
            merged43_round0.deterministic,
            merged43_round0.segments, formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged43 formal claim not refused");
    std::printf("merged43_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchChainTailDeterministicMerged bad_workers =
        render_import_batch_chain_tail_deterministic_merged(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged43 workers!=1,4 not refused");
    std::printf("merged43_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "chain_tail_deterministic_merged segments=5 "
      "segments_reverified=5 merged43_lines=%lld "
      "deterministic_lines=%lld chain_hash=%016llx "
      "deterministic_hash=%016llx "
      "merged43_text_hash=%016llx "
      "merged43_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged43_round0.line_count),
      static_cast<long long>(
          merged43_round0.deterministic_line_count),
      static_cast<unsigned long long>(
          merged43_round0.chain_hash),
      static_cast<unsigned long long>(
          merged43_round0.deterministic_hash),
      static_cast<unsigned long long>(merged43_round0.hash));

  // Advance44 (C group): advance43 chain-tail
  // deterministic merged report joined to the
  // console tail line. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, five console rows re-rendered and crossed,
  // console tail line appended,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchDeterministicMergedConsoleTail
      merged44_round0 =
          render_import_batch_deterministic_merged_console_tail(
              round_reports[0], {1, 4});
  if (!merged44_round0.ok())
    return refuse(merged44_round0.error);
  const ImportBatchDeterministicMergedConsoleTail
      merged44_round1 =
          render_import_batch_deterministic_merged_console_tail(
              round_reports[1], {1, 4});
  if (!merged44_round1.ok())
    return refuse(merged44_round1.error);
  std::fputs(merged44_round0.text.c_str(), stdout);
  for (const std::string& line : merged44_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged44_round_hashes merged44_round0=%016llx "
      "merged44_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged44_lines=%lld "
      "merged43_lines=%lld console_rows=5 "
      "segments=5 segments_reverified=5 "
      "formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged44_round0.hash),
      static_cast<unsigned long long>(merged44_round1.hash),
      static_cast<unsigned long long>(
          merged44_round0.chain_hash),
      static_cast<unsigned long long>(
          merged44_round0.deterministic_hash),
      static_cast<long long>(merged44_round0.line_count),
      static_cast<long long>(
          merged44_round0.base_line_count));
  if (merged44_round1.text != merged44_round0.text ||
      merged44_round1.hash != merged44_round0.hash ||
      merged44_round1.chain_hash !=
          merged44_round0.chain_hash ||
      merged44_round0.chain_hash !=
          merged43_round0.chain_hash ||
      merged44_round0.deterministic_hash !=
          merged43_round0.deterministic_hash ||
      merged44_round0.segment_count != 5 ||
      merged44_round0.segments_reverified != 5 ||
      merged44_round0.segments.size() != 5 ||
      merged44_round0.base_line_count !=
          merged43_round0.line_count ||
      merged44_round0.line_count !=
          merged43_round0.line_count + 2 ||
      merged44_round0.console_rows != 5 ||
      merged44_round0.console_hash !=
          merged43_round0.base.console_hash ||
      merged44_round0.formal_assets_present != 0 ||
      !merged44_round0.toy_fixture_not_formal ||
      !merged44_round0.deterministic_verdict ||
      !merged44_round0.per_run_hashes_equal ||
      merged44_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged44_round0.per_run_deterministic_hashes[0] !=
          merged44_round0.per_run_deterministic_hashes[1] ||
      merged44_round0.text.rfind(merged43_round0.text, 0) !=
          0 ||
      merged44_round0.tail_line != merged43_round0.tail_line ||
      merged44_round0.footer_line !=
          "deterministic_merged_console_tail segments=5 "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0" ||
      merged44_round0.console_tail_line.rfind(
          "console_tail chain_hash=", 0) != 0)
    return check_failed(
        "deterministic merged console tail differs "
        "across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged44_round0.text.size()) {
      const std::size_t nl =
          merged44_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged44 line width != 100");
      last_line = merged44_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged44_round0.line_count ||
        last_line != merged44_round0.footer_line)
      return check_failed("merged44 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged44_round0.segments[i].prev_hash,
              merged44_round0.segments[i].name,
              merged44_round0.segments[i].payload) !=
              merged44_round0.segments[i].hash ||
          (i > 0 && merged44_round0.segments[i].prev_hash !=
                        merged44_round0.segments[i - 1].hash))
        return check_failed("merged44 segment drift");
    const ImportBatchDeterministicMergedConsoleTail expl =
        render_import_batch_deterministic_merged_console_tail(
            merged44_round0.base,
            merged44_round0.segments);
    if (!expl.ok() || expl.hash != merged44_round0.hash ||
        expl.text != merged44_round0.text)
      return check_failed("merged44 explicit overload drift");
    const ImportBatchDeterministicMergedConsoleTail verified =
        verify_import_batch_deterministic_merged_console_tail_text(
            merged44_round0.base,
            merged44_round0.segments, merged44_round0.text);
    if (!verified.ok() || verified.hash != merged44_round0.hash)
      return check_failed("merged44 handed-text verify drift");
    // Probes: tampering any segment, a forged tail
    // line, a forged deterministic text, a forged
    // footer, a formal claim and workers!=1,4
    // refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged44_round0.segments;
      segments[i].payload += "x";
      const ImportBatchDeterministicMergedConsoleTail bad =
          render_import_batch_deterministic_merged_console_tail(
              merged44_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "merged44 segment tamper not refused");
      std::printf("merged44_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto base = merged44_round0.base;
      base.tail_line =
          "chain_tail segments=5 "
          "chain_hash=0000000000000000 "
          "formal_assets_present=0";
      const ImportBatchDeterministicMergedConsoleTail bad =
          render_import_batch_deterministic_merged_console_tail(
              base, merged44_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("TAIL_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed("forged merged44 tail not refused");
      std::printf("merged44_forged_tail_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto base = merged44_round0.base;
      auto& rows = base.base.merged.console.rows;
      if (rows.size() != 5)
        return check_failed("probe setup: merged44 console");
      rows[0][0] = 'x';
      const ImportBatchDeterministicMergedConsoleTail bad =
          render_import_batch_deterministic_merged_console_tail(
              base, merged44_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "forged merged44 console row not refused");
      std::printf("merged44_forged_console_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_footer = merged44_round0.text;
    const std::size_t fat =
        forged_footer.rfind("formal_assets_present=0");
    if (fat == std::string::npos)
      return check_failed("probe setup: merged44 footer");
    forged_footer[fat + 22] = '1';
    const ImportBatchDeterministicMergedConsoleTail bad_footer =
        verify_import_batch_deterministic_merged_console_tail_text(
            merged44_round0.base,
            merged44_round0.segments, forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged44 footer not refused");
    std::printf("merged44_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchDeterministicMergedConsoleTailConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchDeterministicMergedConsoleTail bad_formal =
        render_import_batch_deterministic_merged_console_tail(
            merged44_round0.base,
            merged44_round0.segments, formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged44 formal claim not refused");
    std::printf("merged44_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchDeterministicMergedConsoleTail bad_workers =
        render_import_batch_deterministic_merged_console_tail(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged44 workers!=1,4 not refused");
    std::printf("merged44_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "deterministic_merged_console_tail segments=5 "
      "segments_reverified=5 console_rows=5 "
      "merged44_lines=%lld "
      "chain_hash=%016llx "
      "deterministic_hash=%016llx "
      "merged44_text_hash=%016llx "
      "merged44_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged44_round0.line_count),
      static_cast<unsigned long long>(
          merged44_round0.chain_hash),
      static_cast<unsigned long long>(
          merged44_round0.deterministic_hash),
      static_cast<unsigned long long>(merged44_round0.hash));


  // Advance45 (C group): advance44 deterministic
  // merged console tail joined to the hash-chain
  // full-segment listing. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified and listed in order with prev/hash,
  // five console rows re-rendered and crossed,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchConsoleTailHashChainFull
      merged45_round0 =
          render_import_batch_console_tail_hash_chain_full(
              round_reports[0], {1, 4});
  if (!merged45_round0.ok())
    return refuse(merged45_round0.error);
  const ImportBatchConsoleTailHashChainFull
      merged45_round1 =
          render_import_batch_console_tail_hash_chain_full(
              round_reports[1], {1, 4});
  if (!merged45_round1.ok())
    return refuse(merged45_round1.error);
  std::fputs(merged45_round0.text.c_str(), stdout);
  for (const std::string& line : merged45_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged45_round_hashes merged45_round0=%016llx "
      "merged45_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged45_lines=%lld "
      "merged44_lines=%lld console_rows=5 "
      "segments=5 segments_reverified=5 "
      "segments_listed=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged45_round0.hash),
      static_cast<unsigned long long>(merged45_round1.hash),
      static_cast<unsigned long long>(
          merged45_round0.chain_hash),
      static_cast<unsigned long long>(
          merged45_round0.deterministic_hash),
      static_cast<long long>(merged45_round0.line_count),
      static_cast<long long>(
          merged45_round0.base_line_count));
  if (merged45_round1.text != merged45_round0.text ||
      merged45_round1.hash != merged45_round0.hash ||
      merged45_round1.chain_hash !=
          merged45_round0.chain_hash ||
      merged45_round0.chain_hash !=
          merged44_round0.chain_hash ||
      merged45_round0.deterministic_hash !=
          merged44_round0.deterministic_hash ||
      merged45_round0.segment_count != 5 ||
      merged45_round0.segments_reverified != 5 ||
      merged45_round0.segments_listed != 5 ||
      merged45_round0.segments.size() != 5 ||
      merged45_round0.segment_lines.size() != 5 ||
      merged45_round0.base_line_count !=
          merged44_round0.line_count ||
      merged45_round0.line_count !=
          merged44_round0.line_count + 7 ||
      merged45_round0.console_rows != 5 ||
      merged45_round0.console_hash !=
          merged44_round0.console_hash ||
      merged45_round0.formal_assets_present != 0 ||
      !merged45_round0.toy_fixture_not_formal ||
      !merged45_round0.deterministic_verdict ||
      !merged45_round0.per_run_hashes_equal ||
      merged45_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged45_round0.per_run_deterministic_hashes[0] !=
          merged45_round0.per_run_deterministic_hashes[1] ||
      merged45_round0.text.rfind(merged44_round0.text, 0) !=
          0 ||
      merged45_round0.console_tail_line !=
          merged44_round0.console_tail_line ||
      merged45_round0.footer_line !=
          "console_tail_hash_chain_full_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "console tail hash chain full differs "
        "across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged45_round0.text.size()) {
      const std::size_t nl =
          merged45_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged45 line width != 100");
      last_line = merged45_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged45_round0.line_count ||
        last_line != merged45_round0.footer_line)
      return check_failed("merged45 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged45_round0.segments[i].prev_hash,
              merged45_round0.segments[i].name,
              merged45_round0.segments[i].payload) !=
              merged45_round0.segments[i].hash ||
          (i > 0 && merged45_round0.segments[i].prev_hash !=
                        merged45_round0.segments[i - 1].hash) ||
          merged45_round0.segment_lines[i].find(
              merged45_round0.segments[i].name) ==
              std::string::npos)
        return check_failed("merged45 segment drift");
    const ImportBatchConsoleTailHashChainFull expl =
        render_import_batch_console_tail_hash_chain_full(
            merged45_round0.base,
            merged45_round0.segments);
    if (!expl.ok() || expl.hash != merged45_round0.hash ||
        expl.text != merged45_round0.text)
      return check_failed("merged45 explicit overload drift");
    const ImportBatchConsoleTailHashChainFull verified =
        verify_import_batch_console_tail_hash_chain_full_text(
            merged45_round0.base,
            merged45_round0.segments, merged45_round0.text);
    if (!verified.ok() || verified.hash != merged45_round0.hash)
      return check_failed("merged45 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // console tail, a forged console row, a forged
    // segment line, a forged footer, a formal
    // claim and workers!=1,4 refuse by name with
    // no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged45_round0.segments;
      segments[i].payload += "x";
      const ImportBatchConsoleTailHashChainFull bad =
          render_import_batch_console_tail_hash_chain_full(
              merged45_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "merged45 segment tamper not refused");
      std::printf("merged45_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto base = merged45_round0.base;
      base.console_tail_line =
          "console_tail "
          "chain_hash=0000000000000000 "
          "console_hash=0000000000000000 "
          "formal_assets_present=0";
      const ImportBatchConsoleTailHashChainFull bad =
          render_import_batch_console_tail_hash_chain_full(
              base, merged45_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_TAIL_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "forged merged45 console tail not refused");
      std::printf("merged45_forged_tail_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto base = merged45_round0.base;
      auto& rows = base.base.base.merged.console.rows;
      if (rows.size() != 5)
        return check_failed("probe setup: merged45 console");
      rows[0][0] = 'x';
      const ImportBatchConsoleTailHashChainFull bad =
          render_import_batch_console_tail_hash_chain_full(
              base, merged45_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "forged merged45 console row not refused");
      std::printf("merged45_forged_console_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_segment = merged45_round0.text;
    const std::size_t sat =
        forged_segment.rfind("hash_chain_segment index=4");
    if (sat == std::string::npos)
      return check_failed("probe setup: merged45 segment");
    forged_segment[sat] = 'H';
    const ImportBatchConsoleTailHashChainFull bad_segment =
        verify_import_batch_console_tail_hash_chain_full_text(
            merged45_round0.base,
            merged45_round0.segments, forged_segment);
    if (bad_segment.ok() || !bad_segment.text.empty() ||
        bad_segment.error.find("SEGMENT_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged45 segment line not refused");
    std::printf("merged45_forged_segment_refused: %s\n",
                bad_segment.error.c_str());
    std::string forged_footer = merged45_round0.text;
    const std::size_t fat =
        forged_footer.rfind("formal_assets_present=0");
    if (fat == std::string::npos)
      return check_failed("probe setup: merged45 footer");
    forged_footer[fat + 22] = '1';
    const ImportBatchConsoleTailHashChainFull bad_footer =
        verify_import_batch_console_tail_hash_chain_full_text(
            merged45_round0.base,
            merged45_round0.segments, forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged45 footer not refused");
    std::printf("merged45_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchConsoleTailHashChainFullConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchConsoleTailHashChainFull bad_formal =
        render_import_batch_console_tail_hash_chain_full(
            merged45_round0.base,
            merged45_round0.segments, formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged45 formal claim not refused");
    std::printf("merged45_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchConsoleTailHashChainFull bad_workers =
        render_import_batch_console_tail_hash_chain_full(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged45 workers!=1,4 not refused");
    std::printf("merged45_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "console_tail_hash_chain_full segments=5 "
      "segments_reverified=5 segments_listed=5 "
      "console_rows=5 merged45_lines=%lld "
      "chain_hash=%016llx "
      "deterministic_hash=%016llx "
      "merged45_text_hash=%016llx "
      "merged45_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged45_round0.line_count),
      static_cast<unsigned long long>(
          merged45_round0.chain_hash),
      static_cast<unsigned long long>(
          merged45_round0.deterministic_hash),
      static_cast<unsigned long long>(merged45_round0.hash));

  // Advance46 (C group): advance45 console tail x
  // hash-chain full-segment listing joined to the
  // deterministic tail line. Both real-thread
  // rounds (workers={1,4}, DONE6/FAILED2) must
  // merge to identical text/hash; all five
  // segments fully re-verified, listed segment
  // lines / summary / footer crossed, deterministic
  // tail line appended, footer
  // formal_assets_present=0 last (toy fixture, not
  // formal, written out).
  const ImportBatchHashChainFullDeterministicTail
      merged46_round0 =
          render_import_batch_hash_chain_full_deterministic_tail(
              round_reports[0], {1, 4});
  if (!merged46_round0.ok())
    return refuse(merged46_round0.error);
  const ImportBatchHashChainFullDeterministicTail
      merged46_round1 =
          render_import_batch_hash_chain_full_deterministic_tail(
              round_reports[1], {1, 4});
  if (!merged46_round1.ok())
    return refuse(merged46_round1.error);
  std::fputs(merged46_round0.text.c_str(), stdout);
  for (const std::string& line : merged46_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged46_round_hashes merged46_round0=%016llx "
      "merged46_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged46_lines=%lld "
      "merged45_lines=%lld console_rows=5 "
      "segments=5 segments_reverified=5 "
      "formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged46_round0.hash),
      static_cast<unsigned long long>(merged46_round1.hash),
      static_cast<unsigned long long>(
          merged46_round0.chain_hash),
      static_cast<unsigned long long>(
          merged46_round0.deterministic_hash),
      static_cast<long long>(merged46_round0.line_count),
      static_cast<long long>(
          merged46_round0.base_line_count));
  if (merged46_round1.text != merged46_round0.text ||
      merged46_round1.hash != merged46_round0.hash ||
      merged46_round1.chain_hash !=
          merged46_round0.chain_hash ||
      merged46_round0.chain_hash !=
          merged45_round0.chain_hash ||
      merged46_round0.deterministic_hash !=
          merged45_round0.deterministic_hash ||
      merged46_round0.segment_count != 5 ||
      merged46_round0.segments_reverified != 5 ||
      merged46_round0.segments.size() != 5 ||
      merged46_round0.segment_lines.size() != 5 ||
      merged46_round0.base_line_count !=
          merged45_round0.line_count ||
      merged46_round0.line_count !=
          merged45_round0.line_count + 2 ||
      merged46_round0.console_rows != 5 ||
      merged46_round0.console_hash !=
          merged45_round0.console_hash ||
      merged46_round0.formal_assets_present != 0 ||
      !merged46_round0.toy_fixture_not_formal ||
      !merged46_round0.deterministic_verdict ||
      !merged46_round0.per_run_hashes_equal ||
      merged46_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged46_round0.per_run_deterministic_hashes[0] !=
          merged46_round0.per_run_deterministic_hashes[1] ||
      merged46_round0.text.rfind(merged45_round0.text, 0) !=
          0 ||
      merged46_round0.deterministic_tail_line.find(
          "deterministic_tail hash=") != 0 ||
      merged46_round0.deterministic_tail_line.find(
          "per_run_equal=true formal_assets_present=0") ==
          std::string::npos ||
      merged46_round0.footer_line !=
          "hash_chain_full_deterministic_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "hash chain full deterministic tail differs "
        "across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged46_round0.text.size()) {
      const std::size_t nl =
          merged46_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged46 line width != 100");
      last_line = merged46_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged46_round0.line_count ||
        last_line != merged46_round0.footer_line)
      return check_failed("merged46 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged46_round0.segments[i].prev_hash,
              merged46_round0.segments[i].name,
              merged46_round0.segments[i].payload) !=
              merged46_round0.segments[i].hash ||
          (i > 0 && merged46_round0.segments[i].prev_hash !=
                        merged46_round0.segments[i - 1].hash) ||
          merged46_round0.segment_lines[i].find(
              merged46_round0.segments[i].name) ==
              std::string::npos)
        return check_failed("merged46 segment drift");
    const ImportBatchHashChainFullDeterministicTail expl =
        render_import_batch_hash_chain_full_deterministic_tail(
            merged46_round0.base,
            merged46_round0.segments);
    if (!expl.ok() || expl.hash != merged46_round0.hash ||
        expl.text != merged46_round0.text)
      return check_failed("merged46 explicit overload drift");
    const ImportBatchHashChainFullDeterministicTail verified =
        verify_import_batch_hash_chain_full_deterministic_tail_text(
            merged46_round0.base,
            merged46_round0.segments, merged46_round0.text);
    if (!verified.ok() || verified.hash != merged46_round0.hash)
      return check_failed("merged46 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // segment line, a forged deterministic tail
    // line, a forged footer, a formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged46_round0.segments;
      segments[i].payload += "x";
      const ImportBatchHashChainFullDeterministicTail bad =
          render_import_batch_hash_chain_full_deterministic_tail(
              merged46_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos ||
          bad.formal_assets_present != 0)
        return check_failed(
            "merged46 segment tamper not refused");
      std::printf("merged46_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto base = merged46_round0.base;
      base.segment_lines[4][0] = 'H';
      const ImportBatchHashChainFullDeterministicTail bad =
          render_import_batch_hash_chain_full_deterministic_tail(
              base, merged46_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("SEGMENT_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "forged merged46 segment line not refused");
      std::printf("merged46_forged_segment_refused: %s\n",
                  bad.error.c_str());
    }
    std::string forged_tail = merged46_round0.text;
    const std::size_t tat =
        forged_tail.rfind("deterministic_tail hash=");
    if (tat == std::string::npos)
      return check_failed("probe setup: merged46 tail");
    forged_tail[tat] = 'D';
    const ImportBatchHashChainFullDeterministicTail bad_tail =
        verify_import_batch_hash_chain_full_deterministic_tail_text(
            merged46_round0.base,
            merged46_round0.segments, forged_tail);
    if (bad_tail.ok() || !bad_tail.text.empty() ||
        bad_tail.error.find(
            "DETERMINISTIC_TAIL_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged46 deterministic tail not refused");
    std::printf("merged46_forged_tail_refused: %s\n",
                bad_tail.error.c_str());
    std::string forged_footer = merged46_round0.text;
    const std::size_t fat =
        forged_footer.rfind("formal_assets_present=0");
    if (fat == std::string::npos)
      return check_failed("probe setup: merged46 footer");
    forged_footer[fat + 22] = '1';
    const ImportBatchHashChainFullDeterministicTail bad_footer =
        verify_import_batch_hash_chain_full_deterministic_tail_text(
            merged46_round0.base,
            merged46_round0.segments, forged_footer);
    if (bad_footer.ok() || !bad_footer.text.empty() ||
        bad_footer.error.find("FOOTER_LINE_MISMATCH") ==
            std::string::npos)
      return check_failed(
          "forged merged46 footer not refused");
    std::printf("merged46_forged_footer_refused: %s\n",
                bad_footer.error.c_str());
    ImportBatchHashChainFullDeterministicTailConfig formal_cfg;
    formal_cfg.formal_assets_present = 1;
    const ImportBatchHashChainFullDeterministicTail bad_formal =
        render_import_batch_hash_chain_full_deterministic_tail(
            merged46_round0.base,
            merged46_round0.segments, formal_cfg);
    if (bad_formal.ok() || !bad_formal.text.empty() ||
        bad_formal.error.find("FORMAL_ASSETS_PRESENT") ==
            std::string::npos)
      return check_failed("merged46 formal claim not refused");
    std::printf("merged46_formal_refused: %s\n",
                bad_formal.error.c_str());
    const ImportBatchHashChainFullDeterministicTail bad_workers =
        render_import_batch_hash_chain_full_deterministic_tail(
            round_reports[0], {1, 2});
    if (bad_workers.ok() || !bad_workers.text.empty() ||
        bad_workers.error.find("WORKERS_1_4_REQUIRED") ==
            std::string::npos)
      return check_failed("merged46 workers!=1,4 not refused");
    std::printf("merged46_workers_refused: %s\n",
                bad_workers.error.c_str());
  }
  std::printf(
      "hash_chain_full_deterministic_tail segments=5 "
      "segments_reverified=5 "
      "console_rows=5 merged46_lines=%lld "
      "chain_hash=%016llx "
      "deterministic_hash=%016llx "
      "merged46_text_hash=%016llx "
      "merged46_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged46_round0.line_count),
      static_cast<unsigned long long>(
          merged46_round0.chain_hash),
      static_cast<unsigned long long>(
          merged46_round0.deterministic_hash),
      static_cast<unsigned long long>(merged46_round0.hash));

  // Advance47 (C group): advance46 hash-chain
  // full-segment listing x deterministic tail joined
  // to the console merge. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, segment lines / summary /
  // deterministic tail / footer crossed, console
  // merge rows aligned row-for-row with the segment
  // listing, footer formal_assets_present=0 last
  // (toy fixture, not formal, written out).
  const ImportBatchDeterministicTailConsoleMerge
      merged47_round0 =
          render_import_batch_deterministic_tail_console_merge(
              round_reports[0], {1, 4});
  if (!merged47_round0.ok())
    return refuse(merged47_round0.error);
  const ImportBatchDeterministicTailConsoleMerge
      merged47_round1 =
          render_import_batch_deterministic_tail_console_merge(
              round_reports[1], {1, 4});
  if (!merged47_round1.ok())
    return refuse(merged47_round1.error);
  std::fputs(merged47_round0.text.c_str(), stdout);
  for (const std::string& line : merged47_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged47_round_hashes merged47_round0=%016llx "
      "merged47_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged47_lines=%lld "
      "merged46_lines=%lld console_rows=5 "
      "console_merge_rows=5 segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged47_round0.hash),
      static_cast<unsigned long long>(merged47_round1.hash),
      static_cast<unsigned long long>(
          merged47_round0.chain_hash),
      static_cast<unsigned long long>(
          merged47_round0.deterministic_hash),
      static_cast<long long>(merged47_round0.line_count),
      static_cast<long long>(
          merged47_round0.base_line_count));
  if (merged47_round1.text != merged47_round0.text ||
      merged47_round1.hash != merged47_round0.hash ||
      merged47_round1.chain_hash !=
          merged47_round0.chain_hash ||
      merged47_round0.chain_hash !=
          merged46_round0.chain_hash ||
      merged47_round0.deterministic_hash !=
          merged46_round0.deterministic_hash ||
      merged47_round0.segment_count != 5 ||
      merged47_round0.segments_reverified != 5 ||
      merged47_round0.segments.size() != 5 ||
      merged47_round0.segment_lines.size() != 5 ||
      merged47_round0.console_merge_lines.size() != 5 ||
      merged47_round0.base_line_count !=
          merged46_round0.line_count ||
      merged47_round0.line_count !=
          merged46_round0.line_count + 7 ||
      merged47_round0.console_rows != 5 ||
      merged47_round0.console_merge_rows != 5 ||
      merged47_round0.console_hash !=
          merged46_round0.console_hash ||
      merged47_round0.formal_assets_present != 0 ||
      !merged47_round0.toy_fixture_not_formal ||
      !merged47_round0.deterministic_verdict ||
      !merged47_round0.per_run_hashes_equal ||
      merged47_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged47_round0.per_run_deterministic_hashes[0] !=
          merged47_round0.per_run_deterministic_hashes[1] ||
      merged47_round0.text.rfind(merged46_round0.text, 0) !=
          0 ||
      merged47_round0.deterministic_tail_line !=
          merged46_round0.deterministic_tail_line ||
      merged47_round0.footer_line !=
          "deterministic_tail_console_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "deterministic tail console merge differs "
        "across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged47_round0.text.size()) {
      const std::size_t nl =
          merged47_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged47 line width != 100");
      last_line = merged47_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged47_round0.line_count ||
        last_line != merged47_round0.footer_line)
      return check_failed("merged47 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged47_round0.segments[i].prev_hash,
              merged47_round0.segments[i].name,
              merged47_round0.segments[i].payload) !=
              merged47_round0.segments[i].hash ||
          (i > 0 && merged47_round0.segments[i].prev_hash !=
                        merged47_round0.segments[i - 1].hash) ||
          merged47_round0.console_merge_lines[i].find(
              merged47_round0.segments[i].name) ==
              std::string::npos ||
          merged47_round0.console_merge_lines[i].find(
              "formal_assets_present=0") ==
              std::string::npos)
        return check_failed("merged47 segment drift");
    const ImportBatchDeterministicTailConsoleMerge expl =
        render_import_batch_deterministic_tail_console_merge(
            merged47_round0.base,
            merged47_round0.segments);
    if (!expl.ok() || expl.hash != merged47_round0.hash ||
        expl.text != merged47_round0.text)
      return check_failed("merged47 explicit overload drift");
    const ImportBatchDeterministicTailConsoleMerge verified =
        verify_import_batch_deterministic_tail_console_merge_text(
            merged47_round0.base,
            merged47_round0.segments, merged47_round0.text);
    if (!verified.ok() || verified.hash != merged47_round0.hash)
      return check_failed("merged47 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // segment line, a forged deterministic tail
    // line, a forged footer, a forged console merge
    // row, a formal claim and workers!=1,4 refuse by
    // name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged47_round0.segments;
      segments[i].payload += "x";
      const ImportBatchDeterministicTailConsoleMerge bad =
          render_import_batch_deterministic_tail_console_merge(
              merged47_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "merged47 segment tamper not refused");
      std::printf("merged47_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged47_round0.base;
      holder.segment_lines[4][0] = 'H';
      const ImportBatchDeterministicTailConsoleMerge bad =
          render_import_batch_deterministic_tail_console_merge(
              holder, merged47_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("SEGMENT_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged47 forged segment line not refused");
      std::printf("merged47_forged_segment_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged47_round0.base;
      holder.deterministic_hash ^= 1;
      const ImportBatchDeterministicTailConsoleMerge bad =
          render_import_batch_deterministic_tail_console_merge(
              holder, merged47_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("DETERMINISTIC_TAIL_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged47 forged deterministic tail not refused");
      std::printf("merged47_forged_tail_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged47_round0.base;
      holder.footer_line =
          "hash_chain_full_deterministic_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=1";
      const ImportBatchDeterministicTailConsoleMerge bad =
          render_import_batch_deterministic_tail_console_merge(
              holder, merged47_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FOOTER_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged47 forged footer not refused");
      std::printf("merged47_forged_footer_refused: %s\n",
                  bad.error.c_str());
    }
    {
      std::string forged = merged47_round0.text;
      const std::size_t at =
          forged.rfind("console_merge 4 verdict_footer");
      if (at == std::string::npos)
        return check_failed("probe setup: merged47 merge row");
      forged[at] = 'C';
      const ImportBatchDeterministicTailConsoleMerge bad =
          verify_import_batch_deterministic_tail_console_merge_text(
              merged47_round0.base,
              merged47_round0.segments, forged);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged47 forged merge row not refused");
      std::printf("merged47_forged_merge_row_refused: %s\n",
                  bad.error.c_str());
    }
    {
      ImportBatchDeterministicTailConsoleMergeConfig
          formal_cfg;
      formal_cfg.formal_assets_present = 1;
      const ImportBatchDeterministicTailConsoleMerge bad =
          render_import_batch_deterministic_tail_console_merge(
              round_reports[0], {1, 4}, formal_cfg);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FORMAL_ASSETS_PRESENT") ==
              std::string::npos)
        return check_failed("merged47 formal claim not refused");
      std::printf("merged47_formal_refused: %s\n",
                  bad.error.c_str());
    }
    {
      const ImportBatchDeterministicTailConsoleMerge bad =
          render_import_batch_deterministic_tail_console_merge(
              round_reports[0], {1, 2});
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("WORKERS_1_4_REQUIRED") ==
              std::string::npos)
        return check_failed("merged47 workers!=1,4 not refused");
      std::printf("merged47_workers_refused: %s\n",
                  bad.error.c_str());
    }
  }
  std::printf(
      "deterministic_tail_console_merge segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_merge_rows=5 merged47_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "merged47_text_hash=%016llx "
      "merged47_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged47_round0.line_count),
      static_cast<unsigned long long>(
          merged47_round0.chain_hash),
      static_cast<unsigned long long>(
          merged47_round0.deterministic_hash),
      static_cast<unsigned long long>(merged47_round0.hash));


  // Advance48 (C group): advance47 deterministic
  // tail x console merge joined to the hash-chain
  // tail line. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, console merge rows / summary /
  // footer crossed, hash_chain_tail line appended,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchConsoleMergeChainTail merged48_round0 =
      render_import_batch_console_merge_chain_tail(
          round_reports[0], {1, 4});
  if (!merged48_round0.ok())
    return refuse(merged48_round0.error);
  const ImportBatchConsoleMergeChainTail merged48_round1 =
      render_import_batch_console_merge_chain_tail(
          round_reports[1], {1, 4});
  if (!merged48_round1.ok())
    return refuse(merged48_round1.error);
  std::fputs(merged48_round0.text.c_str(), stdout);
  for (const std::string& line : merged48_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged48_round_hashes merged48_round0=%016llx "
      "merged48_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged48_lines=%lld "
      "merged47_lines=%lld console_rows=5 "
      "console_merge_rows=5 segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged48_round0.hash),
      static_cast<unsigned long long>(merged48_round1.hash),
      static_cast<unsigned long long>(
          merged48_round0.chain_hash),
      static_cast<unsigned long long>(
          merged48_round0.deterministic_hash),
      static_cast<long long>(merged48_round0.line_count),
      static_cast<long long>(
          merged48_round0.base_line_count));
  if (merged48_round1.text != merged48_round0.text ||
      merged48_round1.hash != merged48_round0.hash ||
      merged48_round1.chain_hash !=
          merged48_round0.chain_hash ||
      merged48_round0.chain_hash !=
          merged47_round0.chain_hash ||
      merged48_round0.deterministic_hash !=
          merged47_round0.deterministic_hash ||
      merged48_round0.segment_count != 5 ||
      merged48_round0.segments_reverified != 5 ||
      merged48_round0.segments.size() != 5 ||
      merged48_round0.segment_lines.size() != 5 ||
      merged48_round0.console_merge_lines.size() != 5 ||
      merged48_round0.base_line_count !=
          merged47_round0.line_count ||
      merged48_round0.line_count !=
          merged47_round0.line_count + 3 ||
      merged48_round0.console_rows != 5 ||
      merged48_round0.console_merge_rows != 5 ||
      merged48_round0.console_hash !=
          merged47_round0.console_hash ||
      merged48_round0.formal_assets_present != 0 ||
      !merged48_round0.toy_fixture_not_formal ||
      !merged48_round0.deterministic_verdict ||
      !merged48_round0.per_run_hashes_equal ||
      merged48_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged48_round0.per_run_deterministic_hashes[0] !=
          merged48_round0.per_run_deterministic_hashes[1] ||
      merged48_round0.text.rfind(merged47_round0.text, 0) !=
          0 ||
      merged48_round0.chain_tail_line.find(
          "hash_chain_tail segments=5") != 0 ||
      merged48_round0.footer_line !=
          "console_merge_chain_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "console merge chain tail differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged48_round0.text.size()) {
      const std::size_t nl =
          merged48_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged48 line width != 100");
      last_line = merged48_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged48_round0.line_count ||
        last_line != merged48_round0.footer_line)
      return check_failed("merged48 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged48_round0.segments[i].prev_hash,
              merged48_round0.segments[i].name,
              merged48_round0.segments[i].payload) !=
              merged48_round0.segments[i].hash ||
          (i > 0 && merged48_round0.segments[i].prev_hash !=
                        merged48_round0.segments[i - 1].hash) ||
          merged48_round0.console_merge_lines[i].find(
              merged48_round0.segments[i].name) ==
              std::string::npos ||
          merged48_round0.console_merge_lines[i].find(
              "formal_assets_present=0") ==
              std::string::npos)
        return check_failed("merged48 segment drift");
    const ImportBatchConsoleMergeChainTail expl =
        render_import_batch_console_merge_chain_tail(
            merged48_round0.base, merged48_round0.segments);
    if (!expl.ok() || expl.hash != merged48_round0.hash ||
        expl.text != merged48_round0.text)
      return check_failed("merged48 explicit overload drift");
    const ImportBatchConsoleMergeChainTail verified =
        verify_import_batch_console_merge_chain_tail_text(
            merged48_round0.base, merged48_round0.segments,
            merged48_round0.text);
    if (!verified.ok() || verified.hash != merged48_round0.hash)
      return check_failed("merged48 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // console merge row, a forged footer, a forged
    // hash chain tail line, a formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged48_round0.segments;
      segments[i].payload += "x";
      const ImportBatchConsoleMergeChainTail bad =
          render_import_batch_console_merge_chain_tail(
              merged48_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "merged48 segment tamper not refused");
      std::printf("merged48_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged48_round0.base;
      holder.console_merge_lines[4][0] = 'C';
      const ImportBatchConsoleMergeChainTail bad =
          render_import_batch_console_merge_chain_tail(
              holder, merged48_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged48 forged merge row not refused");
      std::printf("merged48_forged_merge_row_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged48_round0.base;
      holder.footer_line =
          "deterministic_tail_console_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=1";
      const ImportBatchConsoleMergeChainTail bad =
          render_import_batch_console_merge_chain_tail(
              holder, merged48_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FOOTER_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged48 forged footer not refused");
      std::printf("merged48_forged_footer_refused: %s\n",
                  bad.error.c_str());
    }
    {
      std::string forged = merged48_round0.text;
      const std::size_t at =
          forged.rfind("hash_chain_tail segments=5");
      if (at == std::string::npos)
        return check_failed("probe setup: merged48 tail line");
      forged[at] = 'H';
      const ImportBatchConsoleMergeChainTail bad =
          verify_import_batch_console_merge_chain_tail_text(
              merged48_round0.base, merged48_round0.segments,
              forged);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CHAIN_TAIL_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged48 forged tail line not refused");
      std::printf("merged48_forged_tail_line_refused: %s\n",
                  bad.error.c_str());
    }
    {
      ImportBatchConsoleMergeChainTailConfig formal_cfg;
      formal_cfg.formal_assets_present = 1;
      const ImportBatchConsoleMergeChainTail bad =
          render_import_batch_console_merge_chain_tail(
              round_reports[0], {1, 4}, formal_cfg);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FORMAL_ASSETS_PRESENT") ==
              std::string::npos)
        return check_failed("merged48 formal claim not refused");
      std::printf("merged48_formal_refused: %s\n",
                  bad.error.c_str());
    }
    {
      const ImportBatchConsoleMergeChainTail bad =
          render_import_batch_console_merge_chain_tail(
              round_reports[0], {1, 2});
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("WORKERS_1_4_REQUIRED") ==
              std::string::npos)
        return check_failed("merged48 workers!=1,4 not refused");
      std::printf("merged48_workers_refused: %s\n",
                  bad.error.c_str());
    }
  }
  std::printf(
      "console_merge_chain_tail segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_merge_rows=5 merged48_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "merged48_text_hash=%016llx "
      "merged48_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged48_round0.line_count),
      static_cast<unsigned long long>(
          merged48_round0.chain_hash),
      static_cast<unsigned long long>(
          merged48_round0.deterministic_hash),
      static_cast<unsigned long long>(merged48_round0.hash));


  // Advance49 (C group): advance48 console merge x
  // hash-chain tail joined to the deterministic
  // merge. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, console merge rows / hash_chain_tail
  // line / summary / footer crossed, five
  // deterministic_merge rows appended,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchHashChainTailDeterministicMerge merged49_round0 =
      render_import_batch_hash_chain_tail_deterministic_merge(
          round_reports[0], {1, 4});
  if (!merged49_round0.ok())
    return refuse(merged49_round0.error);
  const ImportBatchHashChainTailDeterministicMerge merged49_round1 =
      render_import_batch_hash_chain_tail_deterministic_merge(
          round_reports[1], {1, 4});
  if (!merged49_round1.ok())
    return refuse(merged49_round1.error);
  std::fputs(merged49_round0.text.c_str(), stdout);
  for (const std::string& line : merged49_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged49_round_hashes merged49_round0=%016llx "
      "merged49_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged49_lines=%lld "
      "merged48_lines=%lld console_rows=5 "
      "console_merge_rows=5 segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged49_round0.hash),
      static_cast<unsigned long long>(merged49_round1.hash),
      static_cast<unsigned long long>(
          merged49_round0.chain_hash),
      static_cast<unsigned long long>(
          merged49_round0.deterministic_hash),
      static_cast<long long>(merged49_round0.line_count),
      static_cast<long long>(
          merged49_round0.base_line_count));
  if (merged49_round1.text != merged49_round0.text ||
      merged49_round1.hash != merged49_round0.hash ||
      merged49_round1.chain_hash !=
          merged49_round0.chain_hash ||
      merged49_round0.chain_hash !=
          merged48_round0.chain_hash ||
      merged49_round0.deterministic_hash !=
          merged48_round0.deterministic_hash ||
      merged49_round0.segment_count != 5 ||
      merged49_round0.segments_reverified != 5 ||
      merged49_round0.segments.size() != 5 ||
      merged49_round0.segment_lines.size() != 5 ||
      merged49_round0.console_merge_lines.size() != 5 ||
      merged49_round0.deterministic_merge_lines.size() != 5 ||
      merged49_round0.base_line_count !=
          merged48_round0.line_count ||
      merged49_round0.line_count !=
          merged48_round0.line_count + 7 ||
      merged49_round0.console_rows != 5 ||
      merged49_round0.console_merge_rows != 5 ||
      merged49_round0.console_hash !=
          merged48_round0.console_hash ||
      merged49_round0.formal_assets_present != 0 ||
      !merged49_round0.toy_fixture_not_formal ||
      !merged49_round0.deterministic_verdict ||
      !merged49_round0.per_run_hashes_equal ||
      merged49_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged49_round0.per_run_deterministic_hashes[0] !=
          merged49_round0.per_run_deterministic_hashes[1] ||
      merged49_round0.text.rfind(merged48_round0.text, 0) !=
          0 ||
      merged49_round0.chain_tail_line.find(
          "hash_chain_tail segments=5") != 0 ||
      merged49_round0.footer_line !=
          "hash_chain_tail_deterministic_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "hash chain tail deterministic merge differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged49_round0.text.size()) {
      const std::size_t nl =
          merged49_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged49 line width != 100");
      last_line = merged49_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged49_round0.line_count ||
        last_line != merged49_round0.footer_line)
      return check_failed("merged49 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged49_round0.segments[i].prev_hash,
              merged49_round0.segments[i].name,
              merged49_round0.segments[i].payload) !=
              merged49_round0.segments[i].hash ||
          (i > 0 && merged49_round0.segments[i].prev_hash !=
                        merged49_round0.segments[i - 1].hash) ||
          merged49_round0.console_merge_lines[i].find(
              merged49_round0.segments[i].name) ==
              std::string::npos ||
          merged49_round0.console_merge_lines[i].find(
              "formal_assets_present=0") ==
              std::string::npos)
        return check_failed("merged49 segment drift");
    const ImportBatchHashChainTailDeterministicMerge expl =
        render_import_batch_hash_chain_tail_deterministic_merge(
            merged49_round0.base, merged49_round0.segments);
    if (!expl.ok() || expl.hash != merged49_round0.hash ||
        expl.text != merged49_round0.text)
      return check_failed("merged49 explicit overload drift");
    const ImportBatchHashChainTailDeterministicMerge verified =
        verify_import_batch_hash_chain_tail_deterministic_merge_text(
            merged49_round0.base, merged49_round0.segments,
            merged49_round0.text);
    if (!verified.ok() || verified.hash != merged49_round0.hash)
      return check_failed("merged49 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // console merge row, a forged footer, a forged
    // hash chain tail line, a formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged49_round0.segments;
      segments[i].payload += "x";
      const ImportBatchHashChainTailDeterministicMerge bad =
          render_import_batch_hash_chain_tail_deterministic_merge(
              merged49_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "merged49 segment tamper not refused");
      std::printf("merged49_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged49_round0.base;
      holder.console_merge_lines[4][0] = 'C';
      const ImportBatchHashChainTailDeterministicMerge bad =
          render_import_batch_hash_chain_tail_deterministic_merge(
              holder, merged49_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged49 forged merge row not refused");
      std::printf("merged49_forged_merge_row_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged49_round0.base;
      holder.footer_line =
          "console_merge_chain_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=1";
      const ImportBatchHashChainTailDeterministicMerge bad =
          render_import_batch_hash_chain_tail_deterministic_merge(
              holder, merged49_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FOOTER_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged49 forged footer not refused");
      std::printf("merged49_forged_footer_refused: %s\n",
                  bad.error.c_str());
    }
    {
      std::string forged = merged49_round0.text;
      const std::size_t at =
          forged.rfind("deterministic_merge 0 genesis_canonical");
      if (at == std::string::npos)
        return check_failed("probe setup: merged49 tail line");
      forged[at] = 'H';
      const ImportBatchHashChainTailDeterministicMerge bad =
          verify_import_batch_hash_chain_tail_deterministic_merge_text(
              merged49_round0.base, merged49_round0.segments,
              forged);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("DETERMINISTIC_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged49 forged tail line not refused");
      std::printf("merged49_forged_tail_line_refused: %s\n",
                  bad.error.c_str());
    }
    {
      ImportBatchHashChainTailDeterministicMergeConfig formal_cfg;
      formal_cfg.formal_assets_present = 1;
      const ImportBatchHashChainTailDeterministicMerge bad =
          render_import_batch_hash_chain_tail_deterministic_merge(
              round_reports[0], {1, 4}, formal_cfg);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FORMAL_ASSETS_PRESENT") ==
              std::string::npos)
        return check_failed("merged49 formal claim not refused");
      std::printf("merged49_formal_refused: %s\n",
                  bad.error.c_str());
    }
    {
      const ImportBatchHashChainTailDeterministicMerge bad =
          render_import_batch_hash_chain_tail_deterministic_merge(
              round_reports[0], {1, 2});
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("WORKERS_1_4_REQUIRED") ==
              std::string::npos)
        return check_failed("merged49 workers!=1,4 not refused");
      std::printf("merged49_workers_refused: %s\n",
                  bad.error.c_str());
    }
  }
  std::printf(
      "hash_chain_tail_deterministic_merge segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_merge_rows=5 merged49_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "merged49_text_hash=%016llx "
      "merged49_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged49_round0.line_count),
      static_cast<unsigned long long>(
          merged49_round0.chain_hash),
      static_cast<unsigned long long>(
          merged49_round0.deterministic_hash),
      static_cast<unsigned long long>(merged49_round0.hash));

  // Advance50 (C group): advance49 hash-chain tail
  // x deterministic merge joined to the console
  // tail line. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, deterministic_merge rows /
  // console merge rows / hash_chain_tail line /
  // summary / footer crossed, console_tail line
  // appended,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchDeterministicMergeConsoleTail merged50_round0 =
      render_import_batch_deterministic_merge_console_tail(
          round_reports[0], {1, 4});
  if (!merged50_round0.ok())
    return refuse(merged50_round0.error);
  const ImportBatchDeterministicMergeConsoleTail merged50_round1 =
      render_import_batch_deterministic_merge_console_tail(
          round_reports[1], {1, 4});
  if (!merged50_round1.ok())
    return refuse(merged50_round1.error);
  std::fputs(merged50_round0.text.c_str(), stdout);
  for (const std::string& line : merged50_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged50_round_hashes merged50_round0=%016llx "
      "merged50_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged50_lines=%lld "
      "merged49_lines=%lld console_rows=5 "
      "console_merge_rows=5 segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged50_round0.hash),
      static_cast<unsigned long long>(merged50_round1.hash),
      static_cast<unsigned long long>(
          merged50_round0.chain_hash),
      static_cast<unsigned long long>(
          merged50_round0.deterministic_hash),
      static_cast<long long>(merged50_round0.line_count),
      static_cast<long long>(
          merged50_round0.base_line_count));
  if (merged50_round1.text != merged50_round0.text ||
      merged50_round1.hash != merged50_round0.hash ||
      merged50_round1.chain_hash !=
          merged50_round0.chain_hash ||
      merged50_round0.chain_hash !=
          merged49_round0.chain_hash ||
      merged50_round0.deterministic_hash !=
          merged49_round0.deterministic_hash ||
      merged50_round0.segment_count != 5 ||
      merged50_round0.segments_reverified != 5 ||
      merged50_round0.segments.size() != 5 ||
      merged50_round0.segment_lines.size() != 5 ||
      merged50_round0.console_merge_lines.size() != 5 ||
      merged50_round0.deterministic_merge_lines.size() != 5 ||
      merged50_round0.base_line_count !=
          merged49_round0.line_count ||
      merged50_round0.line_count !=
          merged49_round0.line_count + 3 ||
      merged50_round0.console_rows != 5 ||
      merged50_round0.console_merge_rows != 5 ||
      merged50_round0.console_hash !=
          merged49_round0.console_hash ||
      merged50_round0.formal_assets_present != 0 ||
      !merged50_round0.toy_fixture_not_formal ||
      !merged50_round0.deterministic_verdict ||
      !merged50_round0.per_run_hashes_equal ||
      merged50_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged50_round0.per_run_deterministic_hashes[0] !=
          merged50_round0.per_run_deterministic_hashes[1] ||
      merged50_round0.text.rfind(merged49_round0.text, 0) !=
          0 ||
      merged50_round0.chain_tail_line.find(
          "hash_chain_tail segments=5") != 0 ||
      merged50_round0.footer_line !=
          "deterministic_merge_console_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "deterministic merge console tail differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged50_round0.text.size()) {
      const std::size_t nl =
          merged50_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged50 line width != 100");
      last_line = merged50_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged50_round0.line_count ||
        last_line != merged50_round0.footer_line)
      return check_failed("merged50 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged50_round0.segments[i].prev_hash,
              merged50_round0.segments[i].name,
              merged50_round0.segments[i].payload) !=
              merged50_round0.segments[i].hash ||
          (i > 0 && merged50_round0.segments[i].prev_hash !=
                        merged50_round0.segments[i - 1].hash) ||
          merged50_round0.console_merge_lines[i].find(
              merged50_round0.segments[i].name) ==
              std::string::npos ||
          merged50_round0.console_merge_lines[i].find(
              "formal_assets_present=0") ==
              std::string::npos)
        return check_failed("merged50 segment drift");
    const ImportBatchDeterministicMergeConsoleTail expl =
        render_import_batch_deterministic_merge_console_tail(
            merged50_round0.base, merged50_round0.segments);
    if (!expl.ok() || expl.hash != merged50_round0.hash ||
        expl.text != merged50_round0.text)
      return check_failed("merged50 explicit overload drift");
    const ImportBatchDeterministicMergeConsoleTail verified =
        verify_import_batch_deterministic_merge_console_tail_text(
            merged50_round0.base, merged50_round0.segments,
            merged50_round0.text);
    if (!verified.ok() || verified.hash != merged50_round0.hash)
      return check_failed("merged50 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // console merge row, a forged footer, a forged
    // hash chain tail line, a formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged50_round0.segments;
      segments[i].payload += "x";
      const ImportBatchDeterministicMergeConsoleTail bad =
          render_import_batch_deterministic_merge_console_tail(
              merged50_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "merged49 segment tamper not refused");
      std::printf("merged50_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged50_round0.base;
      holder.deterministic_merge_lines[4][0] = 'D';
      const ImportBatchDeterministicMergeConsoleTail bad_det =
          render_import_batch_deterministic_merge_console_tail(
              holder, merged50_round0.segments);
      if (bad_det.ok() || !bad_det.text.empty() ||
          bad_det.error.find(
              "DETERMINISTIC_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged50 forged deterministic row not refused");
      std::printf("merged50_forged_det_row_refused: %s\n",
                  bad_det.error.c_str());
      holder = merged50_round0.base;
      holder.console_merge_lines[4][0] = 'C';
      const ImportBatchDeterministicMergeConsoleTail bad =
          render_import_batch_deterministic_merge_console_tail(
              holder, merged50_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged50 forged merge row not refused");
      std::printf("merged50_forged_merge_row_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged50_round0.base;
      holder.footer_line =
          "hash_chain_tail_deterministic_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=1";
      const ImportBatchDeterministicMergeConsoleTail bad =
          render_import_batch_deterministic_merge_console_tail(
              holder, merged50_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FOOTER_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged50 forged footer not refused");
      std::printf("merged50_forged_footer_refused: %s\n",
                  bad.error.c_str());
    }
    {
      std::string forged = merged50_round0.text;
      const std::size_t at =
          forged.rfind("console_tail chain_hash=");
      if (at == std::string::npos)
        return check_failed("probe setup: merged50 tail line");
      forged[at] = 'H';
      const ImportBatchDeterministicMergeConsoleTail bad =
          verify_import_batch_deterministic_merge_console_tail_text(
              merged50_round0.base, merged50_round0.segments,
              forged);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_TAIL_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged50 forged tail line not refused");
      std::printf("merged50_forged_tail_line_refused: %s\n",
                  bad.error.c_str());
    }
    {
      ImportBatchDeterministicMergeConsoleTailConfig formal_cfg;
      formal_cfg.formal_assets_present = 1;
      const ImportBatchDeterministicMergeConsoleTail bad =
          render_import_batch_deterministic_merge_console_tail(
              round_reports[0], {1, 4}, formal_cfg);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FORMAL_ASSETS_PRESENT") ==
              std::string::npos)
        return check_failed("merged50 formal claim not refused");
      std::printf("merged50_formal_refused: %s\n",
                  bad.error.c_str());
    }
    {
      const ImportBatchDeterministicMergeConsoleTail bad =
          render_import_batch_deterministic_merge_console_tail(
              round_reports[0], {1, 2});
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("WORKERS_1_4_REQUIRED") ==
              std::string::npos)
        return check_failed("merged50 workers!=1,4 not refused");
      std::printf("merged50_workers_refused: %s\n",
                  bad.error.c_str());
    }
  }
  std::printf(
      "deterministic_merge_console_tail segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_merge_rows=5 merged50_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "merged50_text_hash=%016llx "
      "merged50_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged50_round0.line_count),
      static_cast<unsigned long long>(
          merged50_round0.chain_hash),
      static_cast<unsigned long long>(
          merged50_round0.deterministic_hash),
      static_cast<unsigned long long>(merged50_round0.hash));

  // Advance51 (C group): advance50 deterministic
  // merge x console tail joined to the hash-chain
  // full verify. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, deterministic_merge rows /
  // console merge rows / hash_chain_tail line /
  // console_tail line / summary / footer crossed,
  // five chain_full_verify segment lines appended,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchConsoleTailHashChainFullVerify merged51_round0 =
      render_import_batch_console_tail_hash_chain_full_verify(
          round_reports[0], {1, 4});
  if (!merged51_round0.ok())
    return refuse(merged51_round0.error);
  const ImportBatchConsoleTailHashChainFullVerify merged51_round1 =
      render_import_batch_console_tail_hash_chain_full_verify(
          round_reports[1], {1, 4});
  if (!merged51_round1.ok())
    return refuse(merged51_round1.error);
  std::fputs(merged51_round0.text.c_str(), stdout);
  for (const std::string& line : merged51_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged51_round_hashes merged51_round0=%016llx "
      "merged51_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged51_lines=%lld "
      "merged51_lines=%lld console_rows=5 "
      "console_merge_rows=5 segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged51_round0.hash),
      static_cast<unsigned long long>(merged51_round1.hash),
      static_cast<unsigned long long>(
          merged51_round0.chain_hash),
      static_cast<unsigned long long>(
          merged51_round0.deterministic_hash),
      static_cast<long long>(merged51_round0.line_count),
      static_cast<long long>(
          merged51_round0.base_line_count));
  if (merged51_round1.text != merged51_round0.text ||
      merged51_round1.hash != merged51_round0.hash ||
      merged51_round1.chain_hash !=
          merged51_round0.chain_hash ||
      merged51_round0.chain_hash !=
          merged50_round0.chain_hash ||
      merged51_round0.deterministic_hash !=
          merged50_round0.deterministic_hash ||
      merged51_round0.segment_count != 5 ||
      merged51_round0.segments_reverified != 5 ||
      merged51_round0.segments.size() != 5 ||
      merged51_round0.segment_lines.size() != 5 ||
      merged51_round0.console_merge_lines.size() != 5 ||
      merged51_round0.deterministic_merge_lines.size() != 5 ||
      merged51_round0.base_line_count !=
          merged50_round0.line_count ||
      merged51_round0.line_count !=
          merged50_round0.line_count + 7 ||
      merged51_round0.console_rows != 5 ||
      merged51_round0.console_merge_rows != 5 ||
      merged51_round0.console_hash !=
          merged50_round0.console_hash ||
      merged51_round0.formal_assets_present != 0 ||
      !merged51_round0.toy_fixture_not_formal ||
      !merged51_round0.deterministic_verdict ||
      !merged51_round0.per_run_hashes_equal ||
      merged51_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged51_round0.per_run_deterministic_hashes[0] !=
          merged51_round0.per_run_deterministic_hashes[1] ||
      merged51_round0.text.rfind(merged50_round0.text, 0) !=
          0 ||
      merged51_round0.chain_tail_line.find(
          "hash_chain_tail segments=5") != 0 ||
      merged51_round0.chain_full_verify_lines.size() != 5 ||
      merged51_round0.footer_line !=
          "console_tail_hash_chain_full_verify_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "console tail hash chain full verify differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged51_round0.text.size()) {
      const std::size_t nl =
          merged51_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged51 line width != 100");
      last_line = merged51_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged51_round0.line_count ||
        last_line != merged51_round0.footer_line)
      return check_failed("merged51 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged51_round0.segments[i].prev_hash,
              merged51_round0.segments[i].name,
              merged51_round0.segments[i].payload) !=
              merged51_round0.segments[i].hash ||
          (i > 0 && merged51_round0.segments[i].prev_hash !=
                        merged51_round0.segments[i - 1].hash) ||
          merged51_round0.console_merge_lines[i].find(
              merged51_round0.segments[i].name) ==
              std::string::npos ||
          merged51_round0.console_merge_lines[i].find(
              "formal_assets_present=0") ==
              std::string::npos)
        return check_failed("merged51 segment drift");
    const ImportBatchConsoleTailHashChainFullVerify expl =
        render_import_batch_console_tail_hash_chain_full_verify(
            merged51_round0.base, merged51_round0.segments);
    if (!expl.ok() || expl.hash != merged51_round0.hash ||
        expl.text != merged51_round0.text)
      return check_failed("merged51 explicit overload drift");
    const ImportBatchConsoleTailHashChainFullVerify verified =
        verify_import_batch_console_tail_hash_chain_full_verify_text(
            merged51_round0.base, merged51_round0.segments,
            merged51_round0.text);
    if (!verified.ok() || verified.hash != merged51_round0.hash)
      return check_failed("merged51 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // console merge row, a forged footer, a forged
    // hash chain tail line, a formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged51_round0.segments;
      segments[i].payload += "x";
      const ImportBatchConsoleTailHashChainFullVerify bad =
          render_import_batch_console_tail_hash_chain_full_verify(
              merged51_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "merged50 segment tamper not refused");
      std::printf("merged51_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged51_round0.base;
      holder.deterministic_merge_lines[4][0] = 'D';
      const ImportBatchConsoleTailHashChainFullVerify bad_det =
          render_import_batch_console_tail_hash_chain_full_verify(
              holder, merged51_round0.segments);
      if (bad_det.ok() || !bad_det.text.empty() ||
          bad_det.error.find(
              "DETERMINISTIC_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged51 forged deterministic row not refused");
      std::printf("merged51_forged_det_row_refused: %s\n",
                  bad_det.error.c_str());
      holder = merged51_round0.base;
      holder.console_merge_lines[4][0] = 'C';
      const ImportBatchConsoleTailHashChainFullVerify bad =
          render_import_batch_console_tail_hash_chain_full_verify(
              holder, merged51_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged51 forged merge row not refused");
      std::printf("merged51_forged_merge_row_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged51_round0.base;
      holder.footer_line =
          "deterministic_merge_console_tail_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=1";
      const ImportBatchConsoleTailHashChainFullVerify bad =
          render_import_batch_console_tail_hash_chain_full_verify(
              holder, merged51_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FOOTER_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged51 forged footer not refused");
      std::printf("merged51_forged_footer_refused: %s\n",
                  bad.error.c_str());
    }
    {
      std::string forged = merged51_round0.text;
      const std::size_t at =
          forged.rfind("chain_full_verify 4 ");
      if (at == std::string::npos)
        return check_failed("probe setup: merged51 tail line");
      forged[at] = 'H';
      const ImportBatchConsoleTailHashChainFullVerify bad =
          verify_import_batch_console_tail_hash_chain_full_verify_text(
              merged51_round0.base, merged51_round0.segments,
              forged);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CHAIN_FULL_VERIFY_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged51 forged tail line not refused");
      std::printf("merged51_forged_tail_line_refused: %s\n",
                  bad.error.c_str());
    }
    {
      ImportBatchConsoleTailHashChainFullVerifyConfig formal_cfg;
      formal_cfg.formal_assets_present = 1;
      const ImportBatchConsoleTailHashChainFullVerify bad =
          render_import_batch_console_tail_hash_chain_full_verify(
              round_reports[0], {1, 4}, formal_cfg);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FORMAL_ASSETS_PRESENT") ==
              std::string::npos)
        return check_failed("merged51 formal claim not refused");
      std::printf("merged51_formal_refused: %s\n",
                  bad.error.c_str());
    }
    {
      const ImportBatchConsoleTailHashChainFullVerify bad =
          render_import_batch_console_tail_hash_chain_full_verify(
              round_reports[0], {1, 2});
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("WORKERS_1_4_REQUIRED") ==
              std::string::npos)
        return check_failed("merged51 workers!=1,4 not refused");
      std::printf("merged51_workers_refused: %s\n",
                  bad.error.c_str());
    }
  }
  std::printf(
      "console_tail_hash_chain_full_verify segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_merge_rows=5 merged51_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "merged51_text_hash=%016llx "
      "merged51_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged51_round0.line_count),
      static_cast<unsigned long long>(
          merged51_round0.chain_hash),
      static_cast<unsigned long long>(
          merged51_round0.deterministic_hash),
      static_cast<unsigned long long>(merged51_round0.hash));


  // Advance52 (D group): advance51 console tail x
  // hash-chain full verify joined to the console
  // / deterministic merge. Both real-thread rounds
  // (workers={1,4}, DONE6/FAILED2) must merge to
  // identical text/hash; all five segments fully
  // re-verified, chain_full_verify rows /
  // deterministic_merge rows / console merge
  // rows / hash_chain_tail line /
  // console_tail line / summary / footer crossed,
  // five deterministic_console segment rows
  // appended,
  // footer formal_assets_present=0 last (toy
  // fixture, not formal, written out).
  const ImportBatchHashChainFullVerifyConsoleMerge merged52_round0 =
      render_import_batch_hash_chain_full_verify_console_merge(
          round_reports[0], {1, 4});
  if (!merged52_round0.ok())
    return refuse(merged52_round0.error);
  const ImportBatchHashChainFullVerifyConsoleMerge merged52_round1 =
      render_import_batch_hash_chain_full_verify_console_merge(
          round_reports[1], {1, 4});
  if (!merged52_round1.ok())
    return refuse(merged52_round1.error);
  std::fputs(merged52_round0.text.c_str(), stdout);
  for (const std::string& line : merged52_round0.lines)
    std::printf("%s\n", line.c_str());
  std::printf(
      "merged52_round_hashes merged52_round0=%016llx "
      "merged52_round1=%016llx chain_hash=%016llx "
      "deterministic_hash=%016llx merged52_lines=%lld "
      "merged51_lines=%lld console_rows=5 "
      "console_merge_rows=5 segments=5 "
      "segments_reverified=5 formal_assets_present=0 "
      "toy_fixture_not_formal=true\n",
      static_cast<unsigned long long>(merged52_round0.hash),
      static_cast<unsigned long long>(merged52_round1.hash),
      static_cast<unsigned long long>(
          merged52_round0.chain_hash),
      static_cast<unsigned long long>(
          merged52_round0.deterministic_hash),
      static_cast<long long>(merged52_round0.line_count),
      static_cast<long long>(
          merged52_round0.base_line_count));
  if (merged52_round1.text != merged52_round0.text ||
      merged52_round1.hash != merged52_round0.hash ||
      merged52_round1.chain_hash !=
          merged52_round0.chain_hash ||
      merged52_round0.chain_hash !=
          merged51_round0.chain_hash ||
      merged52_round0.deterministic_hash !=
          merged51_round0.deterministic_hash ||
      merged52_round0.segment_count != 5 ||
      merged52_round0.segments_reverified != 5 ||
      merged52_round0.segments.size() != 5 ||
      merged52_round0.segment_lines.size() != 5 ||
      merged52_round0.console_merge_lines.size() != 5 ||
      merged52_round0.deterministic_merge_lines.size() != 5 ||
      merged52_round0.base_line_count !=
          merged51_round0.line_count ||
      merged52_round0.line_count !=
          merged51_round0.line_count + 7 ||
      merged52_round0.console_rows != 5 ||
      merged52_round0.console_merge_rows != 5 ||
      merged52_round0.console_hash !=
          merged51_round0.console_hash ||
      merged52_round0.formal_assets_present != 0 ||
      !merged52_round0.toy_fixture_not_formal ||
      !merged52_round0.deterministic_verdict ||
      !merged52_round0.per_run_hashes_equal ||
      merged52_round0.per_run_deterministic_hashes.size() !=
          2 ||
      merged52_round0.per_run_deterministic_hashes[0] !=
          merged52_round0.per_run_deterministic_hashes[1] ||
      merged52_round0.text.rfind(merged51_round0.text, 0) !=
          0 ||
      merged52_round0.chain_tail_line.find(
          "hash_chain_tail segments=5") != 0 ||
      merged52_round0.chain_full_verify_lines.size() != 5 ||
      merged52_round0.deterministic_console_lines.size() != 5 ||
      merged52_round0.footer_line !=
          "hash_chain_full_verify_console_merge_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=0")
    return check_failed(
        "hash chain full verify console merge differs across rounds");
  {
    std::size_t pos = 0;
    std::int64_t text_lines = 0;
    std::string last_line;
    while (pos < merged52_round0.text.size()) {
      const std::size_t nl =
          merged52_round0.text.find('\n', pos);
      if (nl == std::string::npos || nl - pos != 100)
        return check_failed("merged52 line width != 100");
      last_line = merged52_round0.text.substr(pos, nl - pos);
      ++text_lines;
      pos = nl + 1;
    }
    while (!last_line.empty() && last_line.back() == ' ')
      last_line.pop_back();
    if (text_lines != merged52_round0.line_count ||
        last_line != merged52_round0.footer_line)
      return check_failed("merged52 footer drift");
    for (std::size_t i = 0; i < 5; ++i)
      if (import_batch_hash_chain_segment_hash(
              merged52_round0.segments[i].prev_hash,
              merged52_round0.segments[i].name,
              merged52_round0.segments[i].payload) !=
              merged52_round0.segments[i].hash ||
          (i > 0 && merged52_round0.segments[i].prev_hash !=
                        merged52_round0.segments[i - 1].hash) ||
          merged52_round0.console_merge_lines[i].find(
              merged52_round0.segments[i].name) ==
              std::string::npos ||
          merged52_round0.console_merge_lines[i].find(
              "formal_assets_present=0") ==
              std::string::npos)
        return check_failed("merged52 segment drift");
    const ImportBatchHashChainFullVerifyConsoleMerge expl =
        render_import_batch_hash_chain_full_verify_console_merge(
            merged52_round0.base, merged52_round0.segments);
    if (!expl.ok() || expl.hash != merged52_round0.hash ||
        expl.text != merged52_round0.text)
      return check_failed("merged52 explicit overload drift");
    const ImportBatchHashChainFullVerifyConsoleMerge verified =
        verify_import_batch_hash_chain_full_verify_console_merge_text(
            merged52_round0.base, merged52_round0.segments,
            merged52_round0.text);
    if (!verified.ok() || verified.hash != merged52_round0.hash)
      return check_failed("merged52 handed-text verify drift");
    // Probes: tampering any segment, a forged
    // console merge row, a forged footer, a forged
    // hash chain tail line, a formal claim and
    // workers!=1,4 refuse by name with no text.
    for (std::size_t i = 0; i < 5; ++i) {
      auto segments = merged52_round0.segments;
      segments[i].payload += "x";
      const ImportBatchHashChainFullVerifyConsoleMerge bad =
          render_import_batch_hash_chain_full_verify_console_merge(
              merged52_round0.base, segments);
      if (bad.ok() || !bad.text.empty() ||
          !bad.lines.empty() ||
          bad.error.find("SEGMENT_DISAGREE") ==
              std::string::npos)
        return check_failed(
            "merged52 segment tamper not refused");
      std::printf("merged52_segment_tamper_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged52_round0.base;
      holder.deterministic_merge_lines[4][0] = 'D';
      const ImportBatchHashChainFullVerifyConsoleMerge bad_det =
          render_import_batch_hash_chain_full_verify_console_merge(
              holder, merged52_round0.segments);
      if (bad_det.ok() || !bad_det.text.empty() ||
          bad_det.error.find(
              "DETERMINISTIC_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged52 forged deterministic row not refused");
      std::printf("merged52_forged_det_row_refused: %s\n",
                  bad_det.error.c_str());
      holder = merged52_round0.base;
      holder.console_merge_lines[4][0] = 'C';
      const ImportBatchHashChainFullVerifyConsoleMerge bad =
          render_import_batch_hash_chain_full_verify_console_merge(
              holder, merged52_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("CONSOLE_MERGE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged52 forged merge row not refused");
      std::printf("merged52_forged_merge_row_refused: %s\n",
                  bad.error.c_str());
    }
    {
      auto holder = merged52_round0.base;
      holder.footer_line =
          "console_tail_hash_chain_full_verify_footer "
          "toy_fixture_not_formal=true "
          "formal_assets_present=1";
      const ImportBatchHashChainFullVerifyConsoleMerge bad =
          render_import_batch_hash_chain_full_verify_console_merge(
              holder, merged52_round0.segments);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FOOTER_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged52 forged footer not refused");
      std::printf("merged52_forged_footer_refused: %s\n",
                  bad.error.c_str());
    }
    {
      std::string forged = merged52_round0.text;
      const std::size_t at =
          forged.rfind("det_console 4 ");
      if (at == std::string::npos)
        return check_failed("probe setup: merged52 tail line");
      forged[at] = 'H';
      const ImportBatchHashChainFullVerifyConsoleMerge bad =
          verify_import_batch_hash_chain_full_verify_console_merge_text(
              merged52_round0.base, merged52_round0.segments,
              forged);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("DETERMINISTIC_CONSOLE_LINE_MISMATCH") ==
              std::string::npos)
        return check_failed(
            "merged52 forged tail line not refused");
      std::printf("merged52_forged_tail_line_refused: %s\n",
                  bad.error.c_str());
    }
    {
      ImportBatchHashChainFullVerifyConsoleMergeConfig formal_cfg;
      formal_cfg.formal_assets_present = 1;
      const ImportBatchHashChainFullVerifyConsoleMerge bad =
          render_import_batch_hash_chain_full_verify_console_merge(
              round_reports[0], {1, 4}, formal_cfg);
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("FORMAL_ASSETS_PRESENT") ==
              std::string::npos)
        return check_failed("merged52 formal claim not refused");
      std::printf("merged52_formal_refused: %s\n",
                  bad.error.c_str());
    }
    {
      const ImportBatchHashChainFullVerifyConsoleMerge bad =
          render_import_batch_hash_chain_full_verify_console_merge(
              round_reports[0], {1, 2});
      if (bad.ok() || !bad.text.empty() ||
          bad.error.find("WORKERS_1_4_REQUIRED") ==
              std::string::npos)
        return check_failed("merged52 workers!=1,4 not refused");
      std::printf("merged52_workers_refused: %s\n",
                  bad.error.c_str());
    }
  }
  std::printf(
      "hash_chain_full_verify_console_merge segments=5 "
      "segments_reverified=5 console_rows=5 "
      "console_merge_rows=5 merged52_lines=%lld "
      "chain_hash=%016llx deterministic_hash=%016llx "
      "merged52_text_hash=%016llx "
      "merged52_text_equal_rounds=true footer_last=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged52_round0.line_count),
      static_cast<unsigned long long>(
          merged52_round0.chain_hash),
      static_cast<unsigned long long>(
          merged52_round0.deterministic_hash),
      static_cast<unsigned long long>(merged52_round0.hash));



  std::printf(
      "M11_HASH_CHAIN_FULL_VERIFY_CONSOLE_MERGE52_DEMO_OK items=8 "
      "done=6 failed=2 workers=1,4 rounds=2 "
      "deterministic=true per_run_hashes_equal=true "
      "sections=3 lines=%lld merged_lines=%lld "
      "console_lines=8 segment_rows=5 "
      "link_ok=5 chain_hash=%016llx "
      "deterministic_hash=%016llx merged_hash=%016llx "
      "report_hash=%016llx text_hash=%016llx "
      "report_text_equal_rounds=true verify_segments=5 "
      "verify_sections=3 verify_hash=%016llx "
      "verify_text_equal_rounds=true segment_tamper_probes=5 "
      "merged_text_lines=%lld merged_text_hash=%016llx "
      "merged_scope_hash=%016llx "
      "merged_hash_scope=lines_before_merged_hash_line "
      "merged_text_equal_rounds=true "
      "rows_agree_merged_console=true "
      "tail_segments=5 tail_lines=%lld "
      "tail_chain_hash=%016llx tail_text_hash=%016llx "
      "tail_text_equal_rounds=true "
      "tail_line_last=true chain_hash_reverified=true "
      "console_segments=5 console_rows=5 "
      "console_rows_aligned=true console_lines=%lld "
      "console_chain_hash=%016llx "
      "console_text_hash=%016llx "
      "console_text_equal_rounds=true footer_last=true "
      "tail40_segments=5 tail40_lines=%lld "
      "tail40_chain_hash=%016llx "
      "tail40_deterministic_hash=%016llx "
      "tail40_text_hash=%016llx "
      "tail40_text_equal_rounds=true "
      "merged41_segments=5 merged41_console_rows=5 "
      "merged41_lines=%lld merged41_chain_hash=%016llx "
      "merged41_console_hash=%016llx "
      "merged41_text_hash=%016llx "
      "merged41_text_equal_rounds=true "
      "merged42_segments=5 merged42_segments_reverified=5 "
      "merged42_console_rows=5 merged42_lines=%lld "
      "merged42_chain_hash=%016llx "
      "merged42_console_hash=%016llx "
      "merged42_text_hash=%016llx "
      "merged42_text_equal_rounds=true "
      "merged43_segments=5 "
      "merged43_segments_reverified=5 "
      "merged43_lines=%lld "
      "merged43_deterministic_lines=%lld "
      "merged43_chain_hash=%016llx "
      "merged43_deterministic_hash=%016llx "
      "merged43_text_hash=%016llx "
      "merged43_text_equal_rounds=true "
      "merged44_segments=5 "
      "merged44_segments_reverified=5 "
      "merged44_console_rows=5 merged44_lines=%lld "
      "merged44_chain_hash=%016llx "
      "merged44_console_hash=%016llx "
      "merged44_deterministic_hash=%016llx "
      "merged44_text_hash=%016llx "
      "merged44_text_equal_rounds=true "
      "merged45_segments=5 "
      "merged45_segments_reverified=5 "
      "merged45_segments_listed=5 "
      "merged45_console_rows=5 merged45_lines=%lld "
      "merged45_chain_hash=%016llx "
      "merged45_console_hash=%016llx "
      "merged45_deterministic_hash=%016llx "
      "merged45_text_hash=%016llx "
      "merged45_text_equal_rounds=true "
      "merged46_segments=5 "
      "merged46_segments_reverified=5 "
      "merged46_console_rows=5 merged46_lines=%lld "
      "merged46_chain_hash=%016llx "
      "merged46_console_hash=%016llx "
      "merged46_deterministic_hash=%016llx "
      "merged46_text_hash=%016llx "
      "merged46_text_equal_rounds=true "
      "merged47_segments=5 "
      "merged47_segments_reverified=5 "
      "merged47_console_rows=5 "
      "merged47_console_merge_rows=5 merged47_lines=%lld "
      "merged47_chain_hash=%016llx "
      "merged47_console_hash=%016llx "
      "merged47_deterministic_hash=%016llx "
      "merged47_text_hash=%016llx "
      "merged47_text_equal_rounds=true "
      "merged48_segments=5 "
      "merged48_segments_reverified=5 "
      "merged48_console_rows=5 "
      "merged48_console_merge_rows=5 merged48_lines=%lld "
      "merged48_chain_hash=%016llx "
      "merged48_console_hash=%016llx "
      "merged48_deterministic_hash=%016llx "
      "merged48_text_hash=%016llx "
      "merged48_text_equal_rounds=true "
      "merged49_segments=5 "
      "merged49_segments_reverified=5 "
      "merged49_console_rows=5 "
      "merged49_console_merge_rows=5 "
      "merged49_deterministic_merge_rows=5 "
      "merged49_lines=%lld "
      "merged49_chain_hash=%016llx "
      "merged49_console_hash=%016llx "
      "merged49_deterministic_hash=%016llx "
      "merged49_text_hash=%016llx "
      "merged49_text_equal_rounds=true "
      "merged50_segments=5 "
      "merged50_segments_reverified=5 "
      "merged50_console_rows=5 "
      "merged50_console_merge_rows=5 "
      "merged50_deterministic_merge_rows=5 "
      "merged50_lines=%lld "
      "merged50_chain_hash=%016llx "
      "merged50_console_hash=%016llx "
      "merged50_deterministic_hash=%016llx "
      "merged50_text_hash=%016llx "
      "merged50_text_equal_rounds=true "
      "merged51_segments=5 "
      "merged51_segments_reverified=5 "
      "merged51_console_rows=5 "
      "merged51_console_merge_rows=5 "
      "merged51_deterministic_merge_rows=5 "
      "merged51_chain_full_verify_rows=5 "
      "merged51_lines=%lld "
      "merged51_chain_hash=%016llx "
      "merged51_console_hash=%016llx "
      "merged51_deterministic_hash=%016llx "
      "merged51_text_hash=%016llx "
      "merged51_text_equal_rounds=true "
      "merged52_segments=5 "
      "merged52_segments_reverified=5 "
      "merged52_console_rows=5 "
      "merged52_console_merge_rows=5 "
      "merged52_deterministic_merge_rows=5 "
      "merged52_chain_full_verify_rows=5 "
      "merged52_deterministic_console_rows=5 "
      "merged52_lines=%lld "
      "merged52_chain_hash=%016llx "
      "merged52_console_hash=%016llx "
      "merged52_deterministic_hash=%016llx "
      "merged52_text_hash=%016llx "
      "merged52_text_equal_rounds=true "
      "formal_assets_present=0 toy_fixture=true "
      "toy_fixture_not_formal=true "
      "real_thread_batch=true real_gpu=NOT_VERIFIED\n",
      static_cast<long long>(merged.line_count),
      static_cast<long long>(merged.merged_line_count),
      static_cast<unsigned long long>(merged.chain_hash),
      static_cast<unsigned long long>(
          merged.deterministic_hash),
      static_cast<unsigned long long>(merged.merged_hash),
      static_cast<unsigned long long>(merged.report_hash),
      static_cast<unsigned long long>(merged.hash),
      static_cast<unsigned long long>(verify.hash),
      static_cast<long long>(merged36.line_count),
      static_cast<unsigned long long>(merged36.hash),
      static_cast<unsigned long long>(merged36.merged_hash),
      static_cast<long long>(tail_round0.line_count),
      static_cast<unsigned long long>(
          tail_round0.chain_hash),
      static_cast<unsigned long long>(tail_round0.hash),
      static_cast<long long>(console_round0.line_count),
      static_cast<unsigned long long>(
          console_round0.chain_hash),
      static_cast<unsigned long long>(console_round0.hash),
      static_cast<long long>(tail40_round0.line_count),
      static_cast<unsigned long long>(tail40_round0.chain_hash),
      static_cast<unsigned long long>(
          tail40_round0.deterministic_hash),
      static_cast<unsigned long long>(tail40_round0.hash),
      static_cast<long long>(merged41_round0.line_count),
      static_cast<unsigned long long>(
          merged41_round0.chain_hash),
      static_cast<unsigned long long>(
          merged41_round0.console_hash),
      static_cast<unsigned long long>(merged41_round0.hash),
      static_cast<long long>(merged42_round0.line_count),
      static_cast<unsigned long long>(
          merged42_round0.chain_hash),
      static_cast<unsigned long long>(
          merged42_round0.console_hash),
      static_cast<unsigned long long>(merged42_round0.hash),
      static_cast<long long>(merged43_round0.line_count),
      static_cast<long long>(
          merged43_round0.deterministic_line_count),
      static_cast<unsigned long long>(
          merged43_round0.chain_hash),
      static_cast<unsigned long long>(
          merged43_round0.deterministic_hash),
      static_cast<unsigned long long>(merged43_round0.hash),
      static_cast<long long>(merged44_round0.line_count),
      static_cast<unsigned long long>(
          merged44_round0.chain_hash),
      static_cast<unsigned long long>(
          merged44_round0.console_hash),
      static_cast<unsigned long long>(
          merged44_round0.deterministic_hash),
      static_cast<unsigned long long>(merged44_round0.hash),
      static_cast<long long>(merged45_round0.line_count),
      static_cast<unsigned long long>(
          merged45_round0.chain_hash),
      static_cast<unsigned long long>(
          merged45_round0.console_hash),
      static_cast<unsigned long long>(
          merged45_round0.deterministic_hash),
      static_cast<unsigned long long>(merged45_round0.hash),
      static_cast<long long>(merged46_round0.line_count),
      static_cast<unsigned long long>(
          merged46_round0.chain_hash),
      static_cast<unsigned long long>(
          merged46_round0.console_hash),
      static_cast<unsigned long long>(
          merged46_round0.deterministic_hash),
      static_cast<unsigned long long>(merged46_round0.hash),
      static_cast<long long>(merged47_round0.line_count),
      static_cast<unsigned long long>(
          merged47_round0.chain_hash),
      static_cast<unsigned long long>(
          merged47_round0.console_hash),
      static_cast<unsigned long long>(
          merged47_round0.deterministic_hash),
      static_cast<unsigned long long>(merged47_round0.hash),
      static_cast<long long>(merged48_round0.line_count),
      static_cast<unsigned long long>(
          merged48_round0.chain_hash),
      static_cast<unsigned long long>(
          merged48_round0.console_hash),
      static_cast<unsigned long long>(
          merged48_round0.deterministic_hash),
      static_cast<unsigned long long>(merged48_round0.hash),
      static_cast<long long>(merged49_round0.line_count),
      static_cast<unsigned long long>(
          merged49_round0.chain_hash),
      static_cast<unsigned long long>(
          merged49_round0.console_hash),
      static_cast<unsigned long long>(
          merged49_round0.deterministic_hash),
      static_cast<unsigned long long>(merged49_round0.hash),
      static_cast<long long>(merged50_round0.line_count),
      static_cast<unsigned long long>(
          merged50_round0.chain_hash),
      static_cast<unsigned long long>(
          merged50_round0.console_hash),
      static_cast<unsigned long long>(
          merged50_round0.deterministic_hash),
      static_cast<unsigned long long>(merged50_round0.hash),
      static_cast<long long>(merged51_round0.line_count),
      static_cast<unsigned long long>(
          merged51_round0.chain_hash),
      static_cast<unsigned long long>(
          merged51_round0.console_hash),
      static_cast<unsigned long long>(
          merged51_round0.deterministic_hash),
      static_cast<unsigned long long>(merged51_round0.hash),
      static_cast<long long>(merged52_round0.line_count),
      static_cast<unsigned long long>(
          merged52_round0.chain_hash),
      static_cast<unsigned long long>(
          merged52_round0.console_hash),
      static_cast<unsigned long long>(
          merged52_round0.deterministic_hash),
      static_cast<unsigned long long>(merged52_round0.hash));
  return 0;
}
