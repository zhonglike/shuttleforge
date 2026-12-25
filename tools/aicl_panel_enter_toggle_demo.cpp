// Shuttleforge AICL panel error-detail Enter toggle
// demo (advance25, 2026-12-26): the advance24
// multi-package panel (three real packages of real
// .aicl scripts, one real AiclHotReloader per script,
// vendored AICL runtime, AiPolicy default offline; A3
// online channel untouched, nothing widened) driven
// through the pure-data AiclPanelErrorDetailToggle
// keyboard model. Sequence: all ALL_LOADED with focus
// on script:hud (Enter on the healthy row refuses by
// name) -> hud.aicl breaks (game PARTIAL isolated, hud
// rolls back to active v1; the poll apply registers
// the caller-supplied detail inputs) -> Enter expands
// script:hud (verbatim named error, error_code=
// E_PARSE, location=not_reported_by_runtime,
// rollback_state=ACTIVE_VERSION_KEPT active_version=1)
// -> Enter collapses -> Enter re-expands -> ArrowUp to
// healthy script:util, Enter refuses with the expanded
// set intact -> NextError back to script:hud ->
// ArrowUp x4 to pkg:game, Enter expands it too (panel
// order) -> ArrowUp to healthy pkg:core-lib, Enter
// refuses intact -> NextError to pkg:game -> PageDown
// + ArrowDown x2 back to script:hud -> hud.aicl
// fixed (all ALL_LOADED, hud v2; the poll apply prunes
// both healed expansions by name) -> Enter refuses as
// healthy, NextError named refusal. Any step landing
// outside its expected named outcome / focus /
// expanded set exits nonzero with a DEMO_ named error.
// No GUI, no terminal control, no file watcher
// (polling is explicit batch reload).
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory; same line as the advance24
// demo):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -isystem third_party/aicl
//     tools/aicl_panel_enter_toggle_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_enter_toggle_demo
// Usage: aicl_panel_enter_toggle_demo [temp-dir]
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
#include "weftforge/render/m8_m11_advance25.h"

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
               "AICL_PANEL_ENTER_TOGGLE_DEMO_FAILED:%s\n",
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
          "wf_aicl_panel_enter_toggle_demo";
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
  AiclPanelErrorDetailToggle toggle;

  auto poll = [&](const char* step, const std::string& hud_src,
                  const std::map<std::string, std::string>&
                      expect_status,
                  std::size_t expect_loaded,
                  std::size_t expect_failed,
                  const std::vector<AiclPanelErrorDetailInput>&
                      detail_inputs) -> int {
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
    if (!toggle.seeded()) {
      const AiclPanelEnterToggleResult seeded = toggle.reset(
          panel.rows(), "script:hud", "script:hud", 2,
          detail_inputs);
      if (!seeded.ok()) return fail(seeded.error);
    } else {
      const AiclPanelEnterToggleResult applied =
          toggle.apply(diff, panel.rows(), detail_inputs);
      if (!applied.ok()) return fail(applied.error);
      for (const std::string& event : applied.events)
        std::printf("poll_event %s\n", event.c_str());
      if (applied.ai_policy_widened)
        return fail("DEMO_AI_POLICY_WIDENED");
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

  auto key = [&](const char* name,
                 const char* expect_action,
                 const char* expect_focus) -> int {
    const AiclPanelEnterToggleResult r =
        toggle.handle_key_name(name);
    if (!r.ok()) return fail(r.error);
    if (r.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    std::printf("key %s action=%s focus %s -> %s expanded=%zu\n",
                name, r.action.c_str(),
                r.focused_before.c_str(),
                r.focused_after.c_str(),
                r.expanded_ids.size());
    if (r.action != expect_action ||
        r.focused_after != expect_focus)
      return fail(std::string("DEMO_KEY_UNEXPECTED:") + name +
                  ":action=" + r.action +
                  ":focus=" + r.focused_after);
    return 0;
  };

  auto render = [&](const char* label,
                    std::int64_t expect_expanded) -> int {
    const AiclPanelExpandedCursorText snap = toggle.render();
    if (!snap.ok()) return fail(snap.error);
    if (snap.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    std::printf("=== step %s focus=%s expanded=%lld ===\n",
                label, snap.focused_id.c_str(),
                static_cast<long long>(snap.expanded_count));
    std::fputs(snap.text.c_str(), stdout);
    for (const std::string& line : snap.detail_lines)
      std::printf("%s\n", line.c_str());
    if (snap.expanded_count != expect_expanded)
      return fail(std::string("DEMO_RENDER_EXPANDED_"
                              "UNEXPECTED:") +
                  label);
    return 0;
  };

  // 1. All good: focus on script:hud; Enter on the
  //    healthy row refuses by name, nothing expands.
  if (int rc = poll("1-all-good", hud_good,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0, {}))
    return rc;
  if (toggle.focused_id() != "script:hud" ||
      !toggle.expanded_ids().empty())
    return fail("DEMO_STEP1_SHAPE_UNEXPECTED");
  const AiclPanelEnterToggleResult healthy_enter =
      toggle.handle_key_name("Enter");
  if (healthy_enter.ok() ||
      !contains(healthy_enter.error,
                "EXPAND_HEALTHY_ROW:script:hud") ||
      !toggle.expanded_ids().empty())
    return fail("DEMO_HEALTHY_ENTER_UNEXPECTED:" +
                healthy_enter.error);
  std::printf("healthy_enter_refused: %s\n",
              healthy_enter.error.c_str());

  // 2. hud breaks: game PARTIAL isolated, hud rolled
  //    back to active v1, detail inputs registered by
  //    the poll apply from the real reloader state.
  const std::string hud_path = (dir / "hud.aicl").string();
  if (int rc = poll("2-one-bad", hud_broken,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "PARTIAL"},
                     {"solo-lib", "ALL_LOADED"}},
                    4, 1,
                    {{"script:hud", "ACTIVE_VERSION_KEPT", 1,
                      hud_path},
                     {"pkg:game", "NOT_APPLICABLE", -1, ""}}))
    return rc;
  if (toggle.focused_id() != "script:hud")
    return fail("DEMO_FOCUS_LOST:2-one-bad:" +
                toggle.focused_id());
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1 ||
      last_result.at("hud.aicl").outcome !=
          wf::aicl_host::ReloadOutcome::RolledBack)
    return fail("DEMO_HUD_ROLLBACK_LOST:2-one-bad");

  // 3. Enter expand / collapse / re-expand script:hud.
  if (int rc = key("Enter", "EXPANDED", "script:hud"))
    return rc;
  if (int rc = render("3-hud-expanded", 1)) return rc;
  {
    const AiclPanelExpandedCursorText snap = toggle.render();
    for (const char* needle :
         {"ERROR DETAIL id=script:hud", "error_code=E_PARSE",
          "location=not_reported_by_runtime",
          "rollback_state=ACTIVE_VERSION_KEPT",
          "active_version=1", "ai_policy_widened=false"})
      if (!contains(snap.text, needle))
        return fail(std::string("DEMO_STEP3_TEXT_MISSING:") +
                    needle);
  }
  if (int rc = key("Enter", "COLLAPSED", "script:hud"))
    return rc;
  if (int rc = render("3-hud-collapsed", 0)) return rc;
  if (int rc = key("Enter", "EXPANDED", "script:hud"))
    return rc;

  // 4. Panel order: pkg:core-lib, pkg:game,
  //    pkg:solo-lib, script:base, script:util,
  //    script:hud, script:menu, script:solo. ArrowUp
  //    to healthy script:util: Enter refuses with the
  //    hud expansion intact; NextError returns to hud;
  //    ArrowUp x4 to pkg:game, Enter expands it too
  //    (expanded set in panel order).
  if (int rc = key("ArrowUp", "FOCUS_MOVED", "script:util"))
    return rc;
  const AiclPanelEnterToggleResult healthy_util =
      toggle.handle_key_name("Enter");
  if (healthy_util.ok() ||
      !contains(healthy_util.error,
                "EXPAND_HEALTHY_ROW:script:util") ||
      healthy_util.expanded_ids.size() != 1)
    return fail("DEMO_HEALTHY_UTIL_ENTER_UNEXPECTED:" +
                healthy_util.error);
  std::printf("healthy_enter_refused: %s\n",
              healthy_util.error.c_str());
  if (int rc = key("NextError", "FOCUS_MOVED", "script:hud"))
    return rc;
  if (int rc = key("ArrowUp", "FOCUS_MOVED", "script:util"))
    return rc;
  if (int rc = key("ArrowUp", "FOCUS_MOVED", "script:base"))
    return rc;
  if (int rc = key("ArrowUp", "FOCUS_MOVED", "pkg:solo-lib"))
    return rc;
  if (int rc = key("ArrowUp", "FOCUS_MOVED", "pkg:game"))
    return rc;
  if (int rc = key("Enter", "EXPANDED", "pkg:game"))
    return rc;
  if (toggle.expanded_ids() !=
      (std::vector<std::string>{"pkg:game", "script:hud"}))
    return fail("DEMO_EXPANDED_ORDER_UNEXPECTED");
  if (int rc = render("4-both-expanded", 2)) return rc;
  if (int rc = key("ArrowUp", "FOCUS_MOVED", "pkg:core-lib"))
    return rc;
  const AiclPanelEnterToggleResult healthy_core =
      toggle.handle_key_name("Enter");
  if (healthy_core.ok() ||
      !contains(healthy_core.error,
                "EXPAND_HEALTHY_ROW:pkg:core-lib") ||
      healthy_core.expanded_ids.size() != 2)
    return fail("DEMO_HEALTHY_CORE_ENTER_UNEXPECTED:" +
                healthy_core.error);
  std::printf("healthy_enter_refused: %s\n",
              healthy_core.error.c_str());
  if (int rc = key("NextError", "FOCUS_MOVED", "pkg:game"))
    return rc;
  // PageDown (page_size=2) to script:base, then
  // ArrowDown x2 back to script:hud; expanded set
  // preserved across every nav key.
  if (int rc = key("PageDown", "FOCUS_MOVED", "script:base"))
    return rc;
  if (int rc = key("ArrowDown", "FOCUS_MOVED", "script:util"))
    return rc;
  if (int rc = key("ArrowDown", "FOCUS_MOVED", "script:hud"))
    return rc;
  if (toggle.expanded_ids() !=
      (std::vector<std::string>{"pkg:game", "script:hud"}))
    return fail("DEMO_EXPANDED_NOT_PRESERVED_ACROSS_NAV");

  // 5. hud fixed: v2 active, all ALL_LOADED, the poll
  //    apply prunes both healed expansions by name;
  //    Enter refuses as healthy, NextError refuses.
  if (int rc = poll("5-fixed", hud_fixed,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0, {}))
    return rc;
  if (reloaders.at("hud.aicl")->version() != 2)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:5-fixed:2");
  if (!toggle.expanded_ids().empty())
    return fail("DEMO_EXPANDED_NOT_PRUNED:5-fixed");
  if (toggle.focused_id() != "script:hud")
    return fail("DEMO_FOCUS_LOST:5-fixed:" +
                toggle.focused_id());
  if (int rc = render("5-fixed", 0)) return rc;
  const AiclPanelEnterToggleResult healthy_again =
      toggle.handle_key_name("Enter");
  if (healthy_again.ok() ||
      !contains(healthy_again.error, "EXPAND_HEALTHY_ROW"))
    return fail("DEMO_HEALTHY_ENTER_AFTER_FIX_UNEXPECTED:" +
                healthy_again.error);
  std::printf("healthy_enter_refused: %s\n",
              healthy_again.error.c_str());
  const AiclPanelEnterToggleResult no_error =
      toggle.handle_key_name("NextError");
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
      "AICL_PANEL_ENTER_TOGGLE_DEMO_OK rows=8 "
      "partial_isolated=game enter_expand=script:hud,"
      "pkg:game enter_collapse=script:hud "
      "healthy_enter_refused=true pruned_on_fix=2 "
      "error_code=E_PARSE "
      "location=not_reported_by_runtime "
      "rollback_state=ACTIVE_VERSION_KEPT active_version=1 "
      "fixed_version=2 ai_policy_widened=false\n");
  return 0;
}
