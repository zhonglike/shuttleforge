// AICL editor console data-layer tests (2026-12-25,
// eighth cut): registry, poll rows over the real A2 hot
// reloader + vendored runtime, named outcomes for bad /
// missing scripts, log tail, summary counts. No GUI.
// Built only with WF_ENABLE_AICL=ON (parent registers).
#include "catch_amalgamated.hpp"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "weftforge/framework/aicl_console.h"

using namespace wf::aicl_host;
namespace fs = std::filesystem;

namespace {
struct TempDir {
  fs::path path;
  TempDir() {
    static std::atomic<int> counter{0};
    path = fs::temp_directory_path() /
           ("wf_aicl_console_" +
            std::to_string(std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count()) +
            "_" + std::to_string(counter.fetch_add(1)));
    fs::create_directories(path);
  }
  ~TempDir() {
    std::error_code ec;
    fs::remove_all(path, ec);
  }
};
void write_file(const fs::path& p, const std::string& content) {
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  out << content;
}
}  // namespace

TEST_CASE("aicl console registry named refusals",
          "[aicl][console]") {
  AiclConsoleModel console;
  REQUIRE(console.size() == 0);
  REQUIRE(console.add_script("", "x.aicl") ==
          "AICL_CONSOLE_NAME_EMPTY");
  REQUIRE(console.add_script("main", "") ==
          "AICL_CONSOLE_PATH_EMPTY");
  REQUIRE(console.add_script("main", "scripts/main.aicl").empty());
  REQUIRE(console.add_script("main", "other.aicl") ==
          "AICL_CONSOLE_DUPLICATE_SCRIPT:main");
  REQUIRE(console.has_script("main"));
  REQUIRE(console.reloader("main") != nullptr);
  REQUIRE(console.reloader("ghost") == nullptr);
  AiclConsoleRow ghost = console.poll_one("ghost");
  REQUIRE(ghost.outcome == "AICL_CONSOLE_UNKNOWN_SCRIPT");
  REQUIRE(!ghost.healthy());
  REQUIRE(console.remove_script("ghost") ==
          "AICL_CONSOLE_UNKNOWN_SCRIPT:ghost");
  REQUIRE(console.remove_script("main").empty());
  REQUIRE(console.size() == 0);
}

TEST_CASE("aicl console poll rows over real hot reload",
          "[aicl][console]") {
  TempDir dir;
  const fs::path good = dir.path / "good.aicl";
  const fs::path bad = dir.path / "bad.aicl";
  const fs::path missing = dir.path / "missing.aicl";
  write_file(good, "ENGINE_LOG(\"console hello\")\nLET a = 1\n");
  write_file(bad, "LET = 3\n");

  AiclConsoleModel console;
  REQUIRE(console.add_script("good", good.string()).empty());
  REQUIRE(console.add_script("bad", bad.string()).empty());
  REQUIRE(console.add_script("missing", missing.string()).empty());

  std::vector<AiclConsoleRow> rows = console.poll_all();
  REQUIRE(rows.size() == 3);
  REQUIRE(rows[0].name == "good");
  REQUIRE(rows[0].outcome == "AICL_HOT_RELOAD_OK");
  REQUIRE(rows[0].has_active);
  REQUIRE(rows[0].version == 1);
  REQUIRE(rows[0].healthy());
  REQUIRE(rows[0].content_hash_hex.size() == 16);
  REQUIRE(rows[0].content_hash_hex ==
          aicl_hash_hex(aicl_content_hash(
              "ENGINE_LOG(\"console hello\")\nLET a = 1\n")));
  bool saw_log = false;
  for (const std::string& line : rows[0].log_tail)
    if (line.find("console hello") != std::string::npos)
      saw_log = true;
  REQUIRE(saw_log);

  REQUIRE(rows[1].outcome == "AICL_HOT_RELOAD_LOAD_FAILED");
  REQUIRE(!rows[1].has_active);
  REQUIRE(!rows[1].healthy());
  REQUIRE(rows[2].outcome == "AICL_HOT_RELOAD_FILE_MISSING");
  REQUIRE(!rows[2].healthy());

  AiclConsoleSummary s = console.summary();
  REQUIRE(s.scripts == 3);
  REQUIRE(s.active == 1);
  REQUIRE(s.healthy == 1);
  REQUIRE(s.load_failed == 1);
  REQUIRE(s.missing == 1);
  REQUIRE(s.rolled_back == 0);

  // Unchanged poll: NoChange row, still healthy, no version bump.
  AiclConsoleRow again = console.poll_one("good");
  REQUIRE(again.outcome == "AICL_HOT_RELOAD_NO_CHANGE");
  REQUIRE(again.version == 1);
  REQUIRE(again.healthy());

  // Break the good script: candidate rolls back, v1 stays
  // active, row names the rollback and summary counts it.
  write_file(good, "LET = broken\n");
  AiclConsoleRow rolled = console.poll_one("good");
  REQUIRE(rolled.outcome == "AICL_HOT_RELOAD_ROLLED_BACK");
  REQUIRE(rolled.has_active);
  REQUIRE(rolled.version == 1);
  REQUIRE(!rolled.healthy());
  REQUIRE(console.summary().rolled_back == 1);

  // Fix it: reload succeeds, version bumps, healthy again.
  write_file(good, "ENGINE_LOG(\"console fixed\")\nLET a = 2\n");
  AiclConsoleRow fixed = console.poll_one("good");
  REQUIRE(fixed.outcome == "AICL_HOT_RELOAD_OK");
  REQUIRE(fixed.version == 2);
  REQUIRE(fixed.healthy());
  REQUIRE(console.summary().rolled_back == 0);

  // rows() reflects state without polling.
  std::vector<AiclConsoleRow> snap = console.rows();
  REQUIRE(snap.size() == 3);
  REQUIRE(snap[0].version == 2);
  REQUIRE(snap[0].outcome == "AICL_HOT_RELOAD_OK");
}
