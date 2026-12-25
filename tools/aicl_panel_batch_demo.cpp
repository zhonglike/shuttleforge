// Shuttleforge AICL panel batch demo (2026-12-26,
// sixteenth cut): multi-package batch loading wired to
// the editor panel text sequence. Three real packages
// (core-lib: base+util, game: hud+menu depending on
// core-lib, solo-lib: solo) of real .aicl scripts in a
// temp directory, loaded through the advance10
// aicl_batch_load_packages with the documented real
// loader adapter (one AiclHotReloader per script file,
// vendored AICL runtime, AiPolicy default offline; A3
// online channel untouched, nothing widened), reduced
// by advance11 aicl_package_console_rows, merged by
// AiclEditorPanelModel, diffed by AiclPanelPollDiffer
// and rendered by render_aicl_panel_console. Sequence:
// all packages good -> hud.aicl breaks (game goes
// PARTIAL, core-lib/solo-lib stay ALL_LOADED: failure
// isolated to its package) -> hud.aicl fixed (all
// ALL_LOADED again). Manifest content hashes are the
// real SHA-256 of the script bytes at each step (the
// broken step ships a hash-locked bad script, so the
// failure is the real runtime load failure, not a hash
// mismatch). Each step prints the panel text snapshot;
// any step landing outside its expected named outcome
// exits nonzero with a DEMO_ named error. No GUI, no
// terminal control, no file watcher.
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory; same line as the poll demo):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -I third_party/aicl tools/aicl_panel_batch_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_batch_demo
// Usage: aicl_panel_batch_demo [temp-dir]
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
#include "weftforge/render/m8_m11_advance14.h"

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
  std::fprintf(stderr, "AICL_PANEL_BATCH_DEMO_FAILED:%s\n",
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
          "wf_aicl_panel_batch_demo";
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
  // one hot reloader per script, kept across steps so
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

  // One batch load -> package rows -> panel rebuild ->
  // diff -> text snapshot, with named expectations:
  // per-package status and batch loaded/failed counts.
  auto run_step =
      [&](const char* step, const std::string& hud_src,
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
    AiclPanelConsoleRenderConfig render_cfg;
    render_cfg.title_width = 12;
    render_cfg.status_width = 16;
    render_cfg.detail_width = 48;
    const AiclPanelConsoleSnapshot snap =
        render_aicl_panel_console(panel.rows(), diff,
                                  render_cfg);
    if (!snap.ok()) return fail(snap.error);
    std::printf(
        "=== step %s loaded=%zu failed=%zu skipped=%zu "
        "order=",
        step, batch.loaded_count, batch.failed_count,
        batch.skipped_count);
    for (std::size_t i = 0;
         i < batch.package_load_order.size(); ++i)
      std::printf("%s%s", i ? "," : "",
                  batch.package_load_order[i].c_str());
    std::printf(" ===\n");
    std::fputs(snap.text.c_str(), stdout);
    std::printf("snapshot_hash=%016llx diff_hash=%016llx\n",
                static_cast<unsigned long long>(snap.hash),
                static_cast<unsigned long long>(diff.hash));
    if (batch.loaded_count != expect_loaded ||
        batch.failed_count != expect_failed ||
        batch.skipped_count != 0)
      return fail(std::string("DEMO_BATCH_COUNTS_UNEXPECTED:") +
                  step + ":loaded=" +
                  std::to_string(batch.loaded_count) +
                  ":failed=" +
                  std::to_string(batch.failed_count));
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

  // 1. All good: 5 scripts, 3 packages ALL_LOADED.
  if (int rc = run_step("1-all-good", hud_good,
                        {{"core-lib", "ALL_LOADED"},
                         {"game", "ALL_LOADED"},
                         {"solo-lib", "ALL_LOADED"}},
                        5, 0))
    return rc;
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:1-all-good:1");

  // 2. hud breaks: real load failure isolated to game
  //    (PARTIAL, menu still loaded); core-lib and
  //    solo-lib untouched ALL_LOADED; hud v1 stays
  //    active behind the rollback.
  if (int rc = run_step("2-one-bad", hud_broken,
                        {{"core-lib", "ALL_LOADED"},
                         {"game", "PARTIAL"},
                         {"solo-lib", "ALL_LOADED"}},
                        4, 1))
    return rc;
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1)
    return fail("DEMO_HUD_ROLLBACK_LOST:2-one-bad");

  // 3. hud fixed (new content): reloads as v2, every
  //    package ALL_LOADED again.
  if (int rc = run_step("3-fixed", hud_fixed,
                        {{"core-lib", "ALL_LOADED"},
                         {"game", "ALL_LOADED"},
                         {"solo-lib", "ALL_LOADED"}},
                        5, 0))
    return rc;
  if (reloaders.at("hud.aicl")->version() != 2)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:3-fixed:2");

  if (!keep_dir) {
    std::error_code rm_ec;
    fs::remove_all(dir, rm_ec);
  }
  std::printf("AICL_PANEL_BATCH_DEMO_OK\n");
  return 0;
}
