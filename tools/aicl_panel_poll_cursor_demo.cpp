// Shuttleforge AICL panel poll cursor demo (advance22,
// 2026-12-26): the advance21 panel text cursor wired to
// the REAL console poll loop -- three real .aicl
// scripts in a temp directory, the real
// AiclHotReloader (vendored AICL runtime, AiPolicy
// default offline; A3 online channel untouched,
// nothing widened) behind AiclConsoleModel, merged by
// AiclEditorPanelModel, diffed by AiclPanelPollDiffer,
// navigated by AiclWidgetKeyboardNav and rendered by
// render_aicl_panel_cursor_text after every poll / key
// step. Sequence: all good -> ArrowDown to quest ->
// break quest (rollback, v1 stays active, focus
// survives on the error row) -> ArrowDown/ArrowUp
// cursor moves -> fix quest (v2 loads) -> NextError
// named refusal with the snapshot byte-unchanged ->
// ArrowUp to hud. The collected snapshots are
// validated as one advance22 cursor sequence; any
// step landing outside its expected named outcome /
// focus exits nonzero with a DEMO_ named error. No
// GUI, no terminal control, no file watcher (polling
// is explicit, as in aicl_console.h).
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -isystem third_party/aicl
//     tools/aicl_panel_poll_cursor_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_poll_cursor_demo
// Usage: aicl_panel_poll_cursor_demo [temp-dir]
//   (default: a fresh directory under the system temp
//   dir, removed on exit; an explicit dir is created
//   if needed and left in place for inspection)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "weftforge/framework/aicl_console.h"
#include "weftforge/render/m8_m11_advance22.h"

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
  std::fprintf(stderr,
               "AICL_PANEL_POLL_CURSOR_DEMO_FAILED:%s\n",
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
          "wf_aicl_panel_poll_cursor_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::error_code ec;
  fs::create_directories(dir, ec);
  if (ec)
    return fail("DEMO_TEMP_DIR_CREATE_FAILED:" + dir.string());

  const char* names[] = {"hud", "quest", "minimap"};
  wf::aicl_host::AiclConsoleModel console;
  for (const char* name : names) {
    const std::string add_error = console.add_script(
        name, (dir / (std::string(name) + ".aicl")).string());
    if (!add_error.empty()) return fail(add_error);
    if (!write_script(dir / (std::string(name) + ".aicl"),
                      std::string("ENGINE_LOG(\"") + name +
                          " v1\")\nLET a = 1\n"))
      return fail(std::string("DEMO_SCRIPT_WRITE_FAILED:") +
                  name);
  }

  AiclEditorPanelModel panel;
  AiclPanelPollDiffer differ;
  AiclWidgetKeyboardNav nav;
  std::vector<AiclPanelCursorSequenceStep> steps;

  auto snapshot_step = [&](const char* label,
                           const char* expect_focus) -> int {
    AiclPanelCursorText snap =
        render_aicl_panel_cursor_text(nav, panel.rows());
    if (!snap.ok()) return fail(snap.error);
    if (snap.focused_id != expect_focus)
      return fail(std::string("DEMO_FOCUS_UNEXPECTED:") +
                  label + ":" + snap.focused_id +
                  ":expected=" + expect_focus);
    if (snap.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    std::printf("=== step %s focus=%s selected=%s ===\n",
                label, snap.focused_id.c_str(),
                snap.selected_id.c_str());
    std::fputs(snap.text.c_str(), stdout);
    steps.push_back({label, std::move(snap)});
    return 0;
  };

  // One real poll of all three scripts -> panel
  // rebuild -> diff -> nav apply (seed on first poll).
  auto poll = [&](const char* step,
                  const std::map<std::string, std::string>&
                      expect_outcomes,
                  const std::map<std::string, std::uint64_t>&
                      expect_versions) -> int {
    const std::vector<wf::aicl_host::AiclConsoleRow> rows =
        console.poll_all();
    if (rows.size() != 3)
      return fail("DEMO_ROW_COUNT_UNEXPECTED");
    for (const auto& row : rows) {
      std::printf("poll %s script=%s outcome=%s version=%llu\n",
                  step, row.name.c_str(),
                  row.outcome.c_str(),
                  static_cast<unsigned long long>(row.version));
      const auto outcome = expect_outcomes.find(row.name);
      if (outcome == expect_outcomes.end() ||
          row.outcome != outcome->second)
        return fail("DEMO_OUTCOME_UNEXPECTED:" +
                    std::string(step) + ":" + row.name + ":" +
                    row.outcome);
      const auto version = expect_versions.find(row.name);
      if (version == expect_versions.end() ||
          row.version != version->second)
        return fail("DEMO_VERSION_UNEXPECTED:" +
                    std::string(step) + ":" + row.name);
    }
    panel.rebuild(AiclPackageConsoleSummary{}, rows);
    const AiclPanelPollDiff diff = differ.poll(panel.rows());
    if (!diff.ok()) return fail(diff.error);
    std::printf(
        "diff %s sequence=%lld added=%zu changed=%zu "
        "removed=%zu unchanged=%lld\n",
        step, static_cast<long long>(diff.sequence),
        diff.added.size(), diff.changed.size(),
        diff.removed.size(),
        static_cast<long long>(diff.unchanged));
    if (!nav.seeded()) {
      const AiclSelectionFocusResult seeded = nav.reset(
          panel.rows(), "script:hud", "script:hud", 2);
      if (!seeded.ok()) return fail(seeded.error);
    } else {
      const AiclSelectionFocusResult applied =
          nav.apply(diff, panel.rows());
      if (!applied.ok()) return fail(applied.error);
    }
    return 0;
  };
  auto key = [&](AiclNavKey k, const char* expect_focus,
                 const char* label) -> int {
    const AiclKeyboardNavResult moved = nav.handle_key(k);
    if (!moved.ok()) return fail(moved.error);
    if (moved.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    return snapshot_step(label, expect_focus);
  };

  // 1. All good: v1 everywhere, cursor on hud.
  if (int rc = poll("1-good",
                    {{"hud", "AICL_HOT_RELOAD_OK"},
                     {"quest", "AICL_HOT_RELOAD_OK"},
                     {"minimap", "AICL_HOT_RELOAD_OK"}},
                    {{"hud", 1}, {"quest", 1}, {"minimap", 1}}))
    return rc;
  if (int rc = snapshot_step("1-good", "script:hud"))
    return rc;
  // 2. Keyboard cursor down to quest.
  if (int rc = key(AiclNavKey::ArrowDown, "script:quest",
                   "2-key-down-quest"))
    return rc;
  // 3. Break the focused script: rollback keeps v1
  //    active, focus survives on the error row.
  if (!write_script(dir / "quest.aicl", "LET = broken\n"))
    return fail("DEMO_SCRIPT_WRITE_FAILED:broken");
  if (int rc = poll("3-broken",
                    {{"hud", "AICL_HOT_RELOAD_NO_CHANGE"},
                     {"quest", "AICL_HOT_RELOAD_ROLLED_BACK"},
                     {"minimap", "AICL_HOT_RELOAD_NO_CHANGE"}},
                    {{"hud", 1}, {"quest", 1}, {"minimap", 1}}))
    return rc;
  if (int rc = snapshot_step("3-broken-quest", "script:quest"))
    return rc;
  if (steps.back().snapshot.text.find("WARN") ==
      std::string::npos)
    return fail("DEMO_ROLLBACK_NOT_IN_SNAPSHOT");
  // 4-5. Cursor moves away and back over the error row.
  if (int rc = key(AiclNavKey::ArrowDown, "script:minimap",
                   "4-key-down-minimap"))
    return rc;
  if (int rc = key(AiclNavKey::ArrowUp, "script:quest",
                   "5-key-up-quest"))
    return rc;
  // 6. Fix quest: reloads as v2, focus stays.
  if (!write_script(dir / "quest.aicl",
                    "ENGINE_LOG(\"quest v2\")\nLET a = 2\n"))
    return fail("DEMO_SCRIPT_WRITE_FAILED:fixed");
  if (int rc = poll("6-fixed",
                    {{"hud", "AICL_HOT_RELOAD_NO_CHANGE"},
                     {"quest", "AICL_HOT_RELOAD_OK"},
                     {"minimap", "AICL_HOT_RELOAD_NO_CHANGE"}},
                    {{"hud", 1}, {"quest", 2}, {"minimap", 1}}))
    return rc;
  if (int rc = snapshot_step("6-fixed-quest", "script:quest"))
    return rc;
  // 7. No error rows left: NextError refuses by name
  //    and the snapshot is byte-unchanged.
  const AiclKeyboardNavResult no_error =
      nav.handle_key(AiclNavKey::NextError);
  if (no_error.ok())
    return fail("DEMO_NEXT_ERROR_UNEXPECTEDLY_OK");
  std::printf("key NextError refused: %s\n",
              no_error.error.c_str());
  if (no_error.error.find("AICL_KEY_NAV_NO_NEXT_ERROR") != 0)
    return fail("DEMO_NEXT_ERROR_WRONG_REFUSAL:" +
                no_error.error);
  if (int rc =
          snapshot_step("7-next-error-refused", "script:quest"))
    return rc;
  if (steps.back().snapshot.text !=
      steps[steps.size() - 2].snapshot.text)
    return fail("DEMO_REFUSED_KEY_MOVED_SNAPSHOT");
  // 8. Cursor back up to hud.
  if (int rc = key(AiclNavKey::ArrowUp, "script:hud",
                   "8-key-up-hud"))
    return rc;

  const AiclPanelCursorSequence sequence =
      build_aicl_panel_cursor_sequence(steps);
  if (!sequence.ok()) return fail(sequence.error);
  for (const std::string& line : sequence.lines)
    std::printf("%s\n", line.c_str());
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
  std::printf("AICL_PANEL_POLL_CURSOR_DEMO_OK steps=%zu "
              "ai_policy_widened=false\n",
              sequence.steps.size());
  return 0;
}
