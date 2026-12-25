// Shuttleforge AICL panel error-detail expansion demo
// (advance24, 2026-12-26): multi-package batch loading
// plus per-script console rows merged into one panel,
// with the cursor row's error detail expanded through
// render_aicl_panel_expanded_cursor_text(). Three real
// packages (core-lib: base+util, game: hud+menu
// depending on core-lib, solo-lib: solo) of real .aicl
// scripts in a temp directory, loaded through
// advance10 aicl_batch_load_packages with one real
// AiclHotReloader per script (vendored AICL runtime,
// AiPolicy default offline; A3 online channel
// untouched, nothing widened). Panel rows are the
// advance11 package rows plus script rows built from
// each reloader's real last ReloadResult. Sequence:
// all ALL_LOADED with focus on script:hud (expanding
// the healthy hud row refuses by name) -> hud.aicl
// breaks (game PARTIAL isolated, hud rolls back to
// active v1, focus survives) -> expand script:hud
// (verbatim named error, error_code=E_PARSE,
// location=not_reported_by_runtime -- the runtime
// message carries no line and none is invented --
// rollback_state=ACTIVE_VERSION_KEPT active_version=1)
// and pkg:game (NOT_APPLICABLE) -> keyboard cursor
// moves off and NextError returns -> hud.aicl fixed
// (all ALL_LOADED, hud v2, expanding hud refuses as
// healthy again, NextError named refusal). Any step
// landing outside its expected named outcome / focus
// exits nonzero with a DEMO_ named error. No GUI, no
// terminal control, no file watcher (polling is
// explicit batch reload).
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory; same line as the batch demo):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -isystem third_party/aicl
//     tools/aicl_panel_error_detail_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_error_detail_demo
// Usage: aicl_panel_error_detail_demo [temp-dir]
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
#include "weftforge/render/m8_m11_advance24.h"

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
               "AICL_PANEL_ERROR_DETAIL_DEMO_FAILED:%s\n",
               error.c_str());
  return 1;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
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
          "wf_aicl_panel_error_detail_demo";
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
  const std::string hud_broken =
      "ENGINE_LOG(\"hud v2 candidate\")\nLET = broken\n";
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
  const std::vector<std::string> script_paths = {
      "base.aicl", "util.aicl", "hud.aicl", "menu.aicl",
      "solo.aicl"};

  // Real loader adapter (advance10 documented glue):
  // one hot reloader per script, last ReloadResult kept
  // so script console rows carry the real outcome.
  std::map<std::string,
           std::unique_ptr<wf::aicl_host::AiclHotReloader>>
      reloaders;
  std::map<std::string, wf::aicl_host::ReloadResult>
      last_result;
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
    last_result[s.path] = res;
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
    // Script console rows from the real reloaders.
    std::vector<wf::aicl_host::AiclConsoleRow> script_rows;
    for (const std::string& path : script_paths) {
      wf::aicl_host::AiclConsoleRow row;
      row.name = path.substr(0, path.size() - 5);
      row.script_path = (dir / path).string();
      const auto& reloader = reloaders.at(path);
      row.has_active = reloader->has_active();
      row.version = reloader->version();
      const wf::aicl_host::ReloadResult& res =
          last_result.at(path);
      row.outcome =
          wf::aicl_host::reload_outcome_name(res.outcome);
      row.message = res.message;
      row.unrestored_entities = res.unrestored_entities;
      script_rows.push_back(row);
    }
    panel.rebuild(summary, script_rows);
    const AiclPanelPollDiff diff = differ.poll(panel.rows());
    if (!diff.ok()) return fail(diff.error);
    std::printf(
        "poll %s loaded=%zu failed=%zu skipped=%zu rows=%zu "
        "hud_outcome=%s hud_version=%llu\n",
        step, batch.loaded_count, batch.failed_count,
        batch.skipped_count, panel.rows().size(),
        wf::aicl_host::reload_outcome_name(
            last_result.at("hud.aicl").outcome),
        static_cast<unsigned long long>(
            reloaders.at("hud.aicl")->version()));
    if (!nav.seeded()) {
      const AiclSelectionFocusResult seeded = nav.reset(
          panel.rows(), "script:hud", "script:hud", 2);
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
                  step);
    for (const AiclPackageConsoleRow& row : summary.rows) {
      const auto it = expect_status.find(row.package_name);
      const std::string status =
          aicl_package_status_name(row.status);
      if (it == expect_status.end() || it->second != status)
        return fail(
            std::string("DEMO_PACKAGE_STATUS_UNEXPECTED:") +
            step + ":" + row.package_name + "=" + status);
    }
    return 0;
  };

  auto render_expanded = [&](
      const char* label,
      const std::vector<AiclPanelErrorDetailInput>& expanded,
      AiclPanelExpandedCursorText& out) -> int {
    out = render_aicl_panel_expanded_cursor_text(nav,
                                                 panel.rows(),
                                                 expanded);
    if (!out.ok()) return fail(out.error);
    if (out.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    std::printf("=== step %s focus=%s expanded=%lld ===\n",
                label, out.focused_id.c_str(),
                static_cast<long long>(out.expanded_count));
    std::fputs(out.text.c_str(), stdout);
    for (const std::string& line : out.detail_lines)
      std::printf("%s\n", line.c_str());
    return 0;
  };

  // 1. All good: focus on script:hud; expanding the
  //    healthy row refuses by name, no text.
  if (int rc = poll("1-all-good", hud_good,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0))
    return rc;
  AiclPanelExpandedCursorText snap;
  if (int rc = render_expanded("1-all-good", {}, snap))
    return rc;
  if (snap.focused_id != "script:hud" ||
      snap.expanded_count != 0 || snap.row_count != 8)
    return fail("DEMO_STEP1_SHAPE_UNEXPECTED");
  const AiclPanelExpandedCursorText healthy_expand =
      render_aicl_panel_expanded_cursor_text(
          nav, panel.rows(),
          {{"script:hud", "NOT_APPLICABLE", -1, ""}});
  if (healthy_expand.ok() || !healthy_expand.text.empty() ||
      !contains(healthy_expand.error,
                "EXPAND_HEALTHY_ROW:script:hud"))
    return fail("DEMO_HEALTHY_EXPAND_UNEXPECTED:" +
                healthy_expand.error);
  std::printf("healthy_expand_refused: %s\n",
              healthy_expand.error.c_str());

  // 2. hud breaks: game PARTIAL isolated, hud rolled
  //    back to active v1, focus survives on script:hud.
  if (int rc = poll("2-one-bad", hud_broken,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "PARTIAL"},
                     {"solo-lib", "ALL_LOADED"}},
                    4, 1))
    return rc;
  if (nav.focused_id() != "script:hud")
    return fail("DEMO_FOCUS_LOST:2-one-bad:" +
                nav.focused_id());
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1 ||
      last_result.at("hud.aicl").outcome !=
          wf::aicl_host::ReloadOutcome::RolledBack)
    return fail("DEMO_HUD_ROLLBACK_LOST:2-one-bad");
  const std::string hud_path = (dir / "hud.aicl").string();
  if (int rc = render_expanded(
          "2-hud-broken-expanded",
          {{"script:hud", "ACTIVE_VERSION_KEPT", 1, hud_path},
           {"pkg:game", "NOT_APPLICABLE", -1, ""}},
          snap))
    return rc;
  if (snap.expanded_count != 2 ||
      snap.detail_lines.size() != 2)
    return fail("DEMO_STEP2_EXPANDED_SHAPE_UNEXPECTED");
  for (const char* needle :
       {"ERROR DETAIL id=pkg:game",
        "ERROR DETAIL id=script:hud", "error_code=E_PARSE",
        "location=not_reported_by_runtime",
        "rollback_state=ACTIVE_VERSION_KEPT",
        "active_version=1", "rollback_state=NOT_APPLICABLE",
        "ai_policy_widened=false", "PARTIAL"})
    if (!contains(snap.text, needle))
      return fail(std::string("DEMO_STEP2_TEXT_MISSING:") +
                  needle);
  if (!contains(snap.detail_lines[1], "id=script:hud") ||
      !contains(snap.detail_lines[1], "E_PARSE"))
    return fail("DEMO_STEP2_DETAIL_LINE_UNEXPECTED");

  // 3. Cursor off hud and NextError back to it.
  const AiclKeyboardNavResult up =
      nav.handle_key(AiclNavKey::ArrowUp);
  if (!up.ok()) return fail(up.error);
  std::printf("key ArrowUp focus %s -> %s\n",
              up.focused_before.c_str(),
              up.focused_after.c_str());
  const AiclKeyboardNavResult next =
      nav.handle_key(AiclNavKey::NextError);
  if (!next.ok() || next.focused_after != "script:hud")
    return fail("DEMO_NEXT_ERROR_UNEXPECTED:" + next.error +
                ":" + next.focused_after);
  std::printf("key NextError focus %s -> %s\n",
              next.focused_before.c_str(),
              next.focused_after.c_str());
  if (int rc = render_expanded(
          "3-next-error-hud",
          {{"script:hud", "ACTIVE_VERSION_KEPT", 1, hud_path}},
          snap))
    return rc;
  if (snap.focused_id != "script:hud" ||
      snap.expanded_count != 1)
    return fail("DEMO_STEP3_SHAPE_UNEXPECTED");

  // 4. hud fixed: v2 active, all ALL_LOADED, expanding
  //    hud refuses as healthy, NextError refuses.
  if (int rc = poll("4-fixed", hud_fixed,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0))
    return rc;
  if (reloaders.at("hud.aicl")->version() != 2)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:4-fixed:2");
  if (int rc = render_expanded("4-fixed", {}, snap))
    return rc;
  if (snap.focused_id != "script:hud")
    return fail("DEMO_FOCUS_LOST:4-fixed:" + snap.focused_id);
  const AiclPanelExpandedCursorText healthy_again =
      render_aicl_panel_expanded_cursor_text(
          nav, panel.rows(),
          {{"script:hud", "NOT_APPLICABLE", -1, ""}});
  if (healthy_again.ok() ||
      !contains(healthy_again.error, "EXPAND_HEALTHY_ROW"))
    return fail("DEMO_HEALTHY_EXPAND_AFTER_FIX_UNEXPECTED:" +
                healthy_again.error);
  std::printf("healthy_expand_refused: %s\n",
              healthy_again.error.c_str());
  const AiclKeyboardNavResult no_error =
      nav.handle_key(AiclNavKey::NextError);
  if (no_error.ok() ||
      !contains(no_error.error, "AICL_KEY_NAV_NO_NEXT_ERROR"))
    return fail("DEMO_NEXT_ERROR_AFTER_FIX_UNEXPECTED:" +
                no_error.error);
  std::printf("key NextError refused: %s\n",
              no_error.error.c_str());

  if (!keep_dir) {
    std::error_code rm_ec;
    fs::remove_all(dir, rm_ec);
  }
  std::printf(
      "AICL_PANEL_ERROR_DETAIL_DEMO_OK rows=8 "
      "partial_isolated=game expanded=script:hud,pkg:game "
      "error_code=E_PARSE "
      "location=not_reported_by_runtime "
      "rollback_state=ACTIVE_VERSION_KEPT active_version=1 "
      "fixed_version=2 ai_policy_widened=false\n");
  return 0;
}
