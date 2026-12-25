// Shuttleforge AICL panel poll demo (2026-12-26,
// fifteenth cut): the advance14 panel text rendering
// wired to the REAL console poll loop -- a real .aicl
// script in a temp directory, the real AiclHotReloader
// (vendored AICL runtime, AiPolicy default offline;
// A3 online channel untouched, nothing widened)
// behind AiclConsoleModel, merged by
// AiclEditorPanelModel, diffed by AiclPanelPollDiffer
// and rendered by render_aicl_panel_console. Sequence:
// good script -> break it (rollback, previous version
// stays active) -> fix it (new version loads). Each
// step prints the text snapshot to stdout; any step
// that does not land in the expected named outcome
// exits nonzero with a DEMO_ named error. No GUI, no
// terminal control, no file watcher (polling is
// explicit, as in aicl_console.h).
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -I third_party/aicl tools/aicl_panel_poll_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_poll_demo
// Usage: aicl_panel_poll_demo [temp-dir]
//   (default: a fresh directory under the system temp
//   dir, removed on exit; an explicit dir is created
//   if needed and left in place for inspection)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_console.h"
#include "weftforge/render/m8_m11_advance14.h"

namespace fs = std::filesystem;
using namespace wf::milestone;

namespace {

bool write_script(const fs::path& path,
                  const std::string& content) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << content;
  return out.good();
}

int fail(const std::string& error) {
  std::fprintf(stderr, "AICL_PANEL_POLL_DEMO_FAILED:%s\n",
               error.c_str());
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_aicl_panel_poll_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::error_code ec;
  fs::create_directories(dir, ec);
  if (ec) return fail("DEMO_TEMP_DIR_CREATE_FAILED:" +
                      dir.string());
  const fs::path script = dir / "hud.aicl";

  wf::aicl_host::AiclConsoleModel console;
  const std::string add_error =
      console.add_script("hud", script.string());
  if (!add_error.empty()) return fail(add_error);

  AiclEditorPanelModel panel;
  AiclPanelPollDiffer differ;

  // One poll of the real console -> panel rebuild ->
  // diff -> text snapshot, printed verbatim.
  auto poll_and_render = [&](const char* step,
                             const char* expect_outcome,
                             std::uint64_t expect_version)
      -> int {
    const std::vector<wf::aicl_host::AiclConsoleRow> rows =
        console.poll_all();
    if (rows.size() != 1)
      return fail("DEMO_ROW_COUNT_UNEXPECTED");
    panel.rebuild(AiclPackageConsoleSummary{}, rows);
    const AiclPanelPollDiff diff = differ.poll(panel.rows());
    if (!diff.ok()) return fail(diff.error);
    AiclPanelConsoleRenderConfig render_cfg;
    render_cfg.title_width = 12;
    render_cfg.status_width = 28;  // full outcome names
    render_cfg.detail_width = 40;
    const AiclPanelConsoleSnapshot snap =
        render_aicl_panel_console(panel.rows(), diff,
                                  render_cfg);
    if (!snap.ok()) return fail(snap.error);
    std::printf("=== step %s outcome=%s version=%llu ===\n",
                step, rows[0].outcome.c_str(),
                static_cast<unsigned long long>(
                    rows[0].version));
    std::fputs(snap.text.c_str(), stdout);
    char hash_buf[32];
    std::snprintf(hash_buf, sizeof(hash_buf), "%016llx",
                  static_cast<unsigned long long>(snap.hash));
    std::printf("snapshot_hash=%s diff_hash=%016llx\n",
                hash_buf,
                static_cast<unsigned long long>(diff.hash));
    if (rows[0].outcome != expect_outcome)
      return fail(std::string("DEMO_OUTCOME_UNEXPECTED:") +
                  step + ":" + rows[0].outcome +
                  ":expected=" + expect_outcome);
    if (rows[0].version != expect_version)
      return fail(std::string("DEMO_VERSION_UNEXPECTED:") +
                  step + ":" +
                  std::to_string(rows[0].version));
    return 0;
  };

  // 1. Good script: loads, version 1, panel row OK.
  if (!write_script(script,
                    "ENGINE_LOG(\"hud v1\")\nLET a = 1\n"))
    return fail("DEMO_SCRIPT_WRITE_FAILED:good");
  if (int rc = poll_and_render("1-good",
                               "AICL_HOT_RELOAD_OK", 1))
    return rc;

  // 2. Break it: candidate fails, rollback keeps v1
  //    active; the panel row turns WARN with the named
  //    rollback error and the diff marks it changed.
  if (!write_script(script, "LET = broken\n"))
    return fail("DEMO_SCRIPT_WRITE_FAILED:broken");
  if (int rc = poll_and_render("2-broken",
                               "AICL_HOT_RELOAD_ROLLED_BACK",
                               1))
    return rc;

  // 3. Fix it (different content): reloads as version 2,
  //    panel row back to OK, diff marks the change.
  if (!write_script(script,
                    "ENGINE_LOG(\"hud v2\")\nLET a = 2\n"))
    return fail("DEMO_SCRIPT_WRITE_FAILED:fixed");
  if (int rc = poll_and_render("3-fixed",
                               "AICL_HOT_RELOAD_OK", 2))
    return rc;

  // 4. No change: hash-identical poll, row unchanged.
  if (int rc = poll_and_render("4-unchanged",
                               "AICL_HOT_RELOAD_NO_CHANGE",
                               2))
    return rc;

  const wf::aicl_host::AiclConsoleSummary summary =
      console.summary();
  std::printf(
      "console_summary scripts=%zu active=%zu healthy=%zu "
      "rolled_back=%zu load_failed=%zu missing=%zu\n",
      summary.scripts, summary.active, summary.healthy,
      summary.rolled_back, summary.load_failed,
      summary.missing);
  if (!keep_dir) {
    std::error_code rm_ec;
    fs::remove_all(dir, rm_ec);
  }
  std::printf("AICL_PANEL_POLL_DEMO_OK\n");
  return 0;
}
