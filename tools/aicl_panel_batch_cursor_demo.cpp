// Shuttleforge AICL panel batch cursor demo
// (advance23, 2026-12-26): multi-package batch loading
// wired to the panel poll + keyboard cursor sequence.
// Three real packages (core-lib: base+util, game:
// hud+menu depending on core-lib, solo-lib: solo) of
// real .aicl scripts in a temp directory, loaded
// through advance10 aicl_batch_load_packages with the
// documented real loader adapter (one AiclHotReloader
// per script file, vendored AICL runtime, AiPolicy
// default offline; A3 online channel untouched,
// nothing widened), reduced by advance11
// aicl_package_console_rows, merged by
// AiclEditorPanelModel, diffed by AiclPanelPollDiffer,
// navigated by AiclWidgetKeyboardNav and rendered by
// render_aicl_panel_cursor_text after every batch poll
// / key step. Sequence: all packages ALL_LOADED with
// focus on pkg:game -> hud.aicl breaks (game PARTIAL
// isolated, core-lib/solo-lib stay ALL_LOADED, hud v1
// stays active behind the rollback, focus survives on
// pkg:game) -> keyboard cursor moves off and
// NextError returns to the PARTIAL row -> hud.aicl
// fixed (all ALL_LOADED again) -> NextError named
// refusal with the snapshot byte-unchanged. Collected
// steps are validated as one advance23 batch cursor
// sequence; any step landing outside its expected
// named outcome / focus exits nonzero with a DEMO_
// named error. No GUI, no terminal control, no file
// watcher (polling is explicit batch reload).
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory; same line as the batch demo):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -isystem third_party/aicl
//     tools/aicl_panel_batch_cursor_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_batch_cursor_demo
// Usage: aicl_panel_batch_cursor_demo [temp-dir]
//   (default: a fresh directory under the system temp
//   dir, removed on exit; an explicit dir is created
//   if needed and left in place for inspection)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/aicl_hot_reload.h"
#include "weftforge/render/m8_m11_advance23.h"

namespace fs = std::filesystem;
using namespace wf::milestone;
using wf::framework::AiclPackageDependency;
using wf::framework::AiclPackageManifest;

namespace {

bool write_script(const fs::path& path,
                  const std::string& content) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << content;
  return out.good();
}

int fail(const std::string& error) {
  std::fprintf(stderr,
               "AICL_PANEL_BATCH_CURSOR_DEMO_FAILED:%s\n",
               error.c_str());
  return 1;
}

AiclPackageManifest make_manifest(
    const std::string& name,
    const std::vector<std::pair<std::string, std::string>>&
        scripts,
    const std::vector<AiclPackageDependency>& deps = {}) {
  AiclPackageManifest m;
  m.name = name;
  m.version = "1.0.0";
  for (const auto& [path, src] : scripts)
    m.scripts.push_back({path, formal_asset_sha256_hex(src)});
  m.dependencies = deps;
  return m;
}

}  // namespace

int main(int argc, char** argv) {
  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_aicl_panel_batch_cursor_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::error_code ec;
  fs::create_directories(dir, ec);
  if (ec)
    return fail("DEMO_TEMP_DIR_CREATE_FAILED:" + dir.string());

  const std::string base_src =
      "ENGINE_LOG(\"base loaded\")\nLET a = 1\n";
  const std::string util_src =
      "ENGINE_LOG(\"util loaded\")\nLET u = 1\n";
  const std::string hud_good =
      "ENGINE_LOG(\"hud v1\")\nLET h = 1\n";
  const std::string hud_broken = "LET = broken\n";
  const std::string hud_fixed =
      "ENGINE_LOG(\"hud v2\")\nLET h = 2\n";
  const std::string menu_src =
      "ENGINE_LOG(\"menu loaded\")\nLET m = 1\n";
  const std::string solo_src =
      "ENGINE_LOG(\"solo loaded\")\nLET s = 1\n";
  const std::vector<std::pair<std::string, std::string>>
      fixed_scripts = {{"base.aicl", base_src},
                       {"util.aicl", util_src},
                       {"menu.aicl", menu_src},
                       {"solo.aicl", solo_src}};
  for (const auto& [path, src] : fixed_scripts)
    if (!write_script(dir / path, src))
      return fail("DEMO_SCRIPT_WRITE_FAILED:" + path);

  // Real loader adapter (advance10 documented glue):
  // one hot reloader per script, kept across polls so
  // unchanged scripts report NoChange and a broken hud
  // rolls back to its active version.
  std::map<std::string,
           std::unique_ptr<wf::aicl_host::AiclHotReloader>>
      reloaders;
  AiclBatchLoader loader;
  loader.load = [&](const AiclBatchScript& s) {
    AiclScriptLoadResult r;
    const std::string full = (dir / s.path).string();
    std::ifstream in(full, std::ios::binary);
    if (!in) {
      r.error = "AICL_BATCH_SCRIPT_FILE_MISSING:" + s.path;
      return r;
    }
    const std::string bytes(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>());
    r.actual_content_hash = formal_asset_sha256_hex(bytes);
    auto& slot = reloaders[s.path];
    if (!slot)
      slot = std::make_unique<wf::aicl_host::AiclHotReloader>(
          full);
    const wf::aicl_host::ReloadResult res = slot->poll();
    if (res.outcome !=
            wf::aicl_host::ReloadOutcome::Reloaded &&
        res.outcome != wf::aicl_host::ReloadOutcome::NoChange)
      r.error = res.message;
    return r;
  };
  loader.unload = [&](const AiclBatchScript& s) {
    reloaders.erase(s.path);
    return std::string("");
  };

  AiclEditorPanelModel panel;
  AiclPanelPollDiffer differ;
  AiclWidgetKeyboardNav nav;
  std::vector<AiclPanelBatchCursorStep> steps;
  // Batch state carried into key-only steps.
  std::vector<std::pair<std::string, std::string>>
      last_statuses;
  std::int64_t last_loaded = 0;
  std::int64_t last_failed = 0;
  std::int64_t last_skipped = 0;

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
    AiclPanelBatchCursorStep step;
    step.label = label;
    step.snapshot = std::move(snap);
    step.package_statuses = last_statuses;
    step.batch_loaded = last_loaded;
    step.batch_failed = last_failed;
    step.batch_skipped = last_skipped;
    steps.push_back(std::move(step));
    return 0;
  };

  // One batch poll: reload packages -> package rows ->
  // panel rebuild -> diff -> nav apply (seed on first
  // poll, focus on pkg:game) with named expectations.
  auto poll = [&](const char* step, const std::string& hud_src,
                  const std::map<std::string, std::string>&
                      expect_status,
                  std::size_t expect_loaded,
                  std::size_t expect_failed) -> int {
    if (!write_script(dir / "hud.aicl", hud_src))
      return fail("DEMO_SCRIPT_WRITE_FAILED:hud.aicl");
    const std::vector<AiclPackageManifest> manifests = {
        make_manifest("game",
                      {{"hud.aicl", hud_src},
                       {"menu.aicl", menu_src}},
                      {{"core-lib", "1.0.0"}}),
        make_manifest("core-lib",
                      {{"base.aicl", base_src},
                       {"util.aicl", util_src}}),
        make_manifest("solo-lib", {{"solo.aicl", solo_src}}),
    };
    const AiclBatchLoadResult batch = aicl_batch_load_packages(
        manifests, {}, AiclBatchRollbackPolicy::KeepGood,
        loader);
    if (!batch.ok()) return fail(batch.error);
    const AiclPackageConsoleSummary summary =
        aicl_package_console_rows(batch);
    panel.rebuild(summary, {});
    const AiclPanelPollDiff diff = differ.poll(panel.rows());
    if (!diff.ok()) return fail(diff.error);
    std::printf(
        "poll %s loaded=%zu failed=%zu skipped=%zu order=",
        step, batch.loaded_count, batch.failed_count,
        batch.skipped_count);
    for (std::size_t i = 0;
         i < batch.package_load_order.size(); ++i)
      std::printf("%s%s", i ? "," : "",
                  batch.package_load_order[i].c_str());
    std::printf(" diff sequence=%lld added=%zu changed=%zu "
                "removed=%zu unchanged=%lld\n",
                static_cast<long long>(diff.sequence),
                diff.added.size(), diff.changed.size(),
                diff.removed.size(),
                static_cast<long long>(diff.unchanged));
    if (!nav.seeded()) {
      const AiclSelectionFocusResult seeded = nav.reset(
          panel.rows(), "pkg:game", "pkg:game", 2);
      if (!seeded.ok()) return fail(seeded.error);
    } else {
      const AiclSelectionFocusResult applied =
          nav.apply(diff, panel.rows());
      if (!applied.ok()) return fail(applied.error);
    }
    if (batch.loaded_count != expect_loaded ||
        batch.failed_count != expect_failed ||
        batch.skipped_count != 0)
      return fail(std::string("DEMO_BATCH_COUNTS_UNEXPECTED:") +
                  step + ":loaded=" +
                  std::to_string(batch.loaded_count) +
                  ":failed=" +
                  std::to_string(batch.failed_count));
    last_statuses.clear();
    for (const AiclPanelRow& row : panel.rows())
      last_statuses.emplace_back(row.title, row.status);
    last_loaded = static_cast<std::int64_t>(batch.loaded_count);
    last_failed = static_cast<std::int64_t>(batch.failed_count);
    last_skipped =
        static_cast<std::int64_t>(batch.skipped_count);
    if (summary.rows.size() != expect_status.size())
      return fail(std::string("DEMO_PACKAGE_ROWS_UNEXPECTED:") +
                  step);
    for (const AiclPackageConsoleRow& row : summary.rows) {
      const auto it = expect_status.find(row.package_name);
      const std::string status =
          aicl_package_status_name(row.status);
      if (it == expect_status.end() || it->second != status)
        return fail(
            std::string("DEMO_PACKAGE_STATUS_UNEXPECTED:") +
            step + ":" + row.package_name + "=" + status +
            ":expected=" +
            (it == expect_status.end() ? "?" : it->second));
    }
    return 0;
  };
  auto key = [&](AiclNavKey k, const std::string& expect_focus,
                 const char* label) -> int {
    const AiclKeyboardNavResult moved = nav.handle_key(k);
    if (!moved.ok()) return fail(moved.error);
    if (moved.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    std::printf("key %s focus %s -> %s\n",
                aicl_nav_key_name(k),
                moved.focused_before.c_str(),
                moved.focused_after.c_str());
    return snapshot_step(label, expect_focus.c_str());
  };

  // 1. All good: 5 scripts, 3 packages ALL_LOADED,
  //    focus seeded on pkg:game.
  if (int rc = poll("1-all-good", hud_good,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0))
    return rc;
  if (int rc = snapshot_step("1-all-good", "pkg:game"))
    return rc;
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:1-all-good:1");

  // 2. hud breaks: failure isolated to game (PARTIAL,
  //    menu still loaded); core-lib/solo-lib untouched
  //    ALL_LOADED; hud v1 stays active; focus survives
  //    on pkg:game through the poll diff.
  if (int rc = poll("2-one-bad", hud_broken,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "PARTIAL"},
                     {"solo-lib", "ALL_LOADED"}},
                    4, 1))
    return rc;
  if (nav.focused_id() != "pkg:game")
    return fail("DEMO_FOCUS_LOST:2-one-bad:" +
                nav.focused_id());
  if (int rc = snapshot_step("2-game-partial", "pkg:game"))
    return rc;
  if (steps.back().snapshot.text.find("PARTIAL") ==
      std::string::npos)
    return fail("DEMO_PARTIAL_NOT_IN_SNAPSHOT");
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1)
    return fail("DEMO_HUD_ROLLBACK_LOST:2-one-bad");

  // 3. Keyboard cursor moves off game to its neighbour
  //    (direction from the actual panel row order).
  std::size_t game_index = panel.rows().size();
  for (std::size_t i = 0; i < panel.rows().size(); ++i)
    if (panel.rows()[i].id == "pkg:game") game_index = i;
  if (game_index == panel.rows().size())
    return fail("DEMO_GAME_ROW_MISSING");
  const bool move_up = game_index > 0;
  const std::string neighbour =
      panel.rows()[move_up ? game_index - 1 : game_index + 1]
          .id;
  if (int rc = key(move_up ? AiclNavKey::ArrowUp
                           : AiclNavKey::ArrowDown,
                   neighbour, "3-key-off-game"))
    return rc;

  // 4. NextError: from above game it lands on the
  //    PARTIAL row (first_error non-empty); from below
  //    there is no next error and it refuses by name,
  //    then the cursor steps back up to game.
  if (move_up) {
    if (int rc = key(AiclNavKey::NextError, "pkg:game",
                     "4-next-error-game"))
      return rc;
  } else {
    const AiclKeyboardNavResult refused =
        nav.handle_key(AiclNavKey::NextError);
    if (refused.ok() ||
        refused.error.find("AICL_KEY_NAV_NO_NEXT_ERROR") != 0)
      return fail("DEMO_NEXT_ERROR_UNEXPECTED:" +
                  refused.error);
    std::printf("key NextError refused: %s\n",
                refused.error.c_str());
    if (int rc = key(AiclNavKey::ArrowUp, "pkg:game",
                     "4-key-back-game"))
      return rc;
  }

  // 5. hud fixed (new content): reloads as v2, every
  //    package ALL_LOADED again, focus stays on game.
  if (int rc = poll("5-fixed", hud_fixed,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0))
    return rc;
  if (int rc = snapshot_step("5-fixed", "pkg:game"))
    return rc;
  if (reloaders.at("hud.aicl")->version() != 2)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:5-fixed:2");

  // 6. No error rows left: NextError refuses by name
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
          snapshot_step("6-next-error-refused", "pkg:game"))
    return rc;
  if (steps.back().snapshot.text !=
      steps[steps.size() - 2].snapshot.text)
    return fail("DEMO_REFUSED_KEY_MOVED_SNAPSHOT");

  const AiclPanelBatchCursorSequence sequence =
      build_aicl_panel_batch_cursor_sequence(steps);
  if (!sequence.ok()) return fail(sequence.error);
  for (const std::string& line : sequence.lines)
    std::printf("%s\n", line.c_str());
  if (!keep_dir) {
    std::error_code rm_ec;
    fs::remove_all(dir, rm_ec);
  }
  std::printf("AICL_PANEL_BATCH_CURSOR_DEMO_OK steps=%zu "
              "partial_isolated=game focus_survived=pkg:game "
              "ai_policy_widened=false\n",
              sequence.steps.size());
  return 0;
}
