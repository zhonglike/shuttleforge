// Shuttleforge AICL panel Enter-expand + poll-heal-
// prune snapshot sequence demo (advance26,
// 2026-12-26): the advance24/25 multi-package panel
// (three real packages of real .aicl scripts, one
// real AiclHotReloader per script, vendored AICL
// runtime, AiPolicy default offline -- online_allowed
// asserted false and authorize() asserted denied, A3
// online channel untouched, nothing widened) driven
// through the pure-data AiclPanelErrorDetailToggle
// keyboard model, with every phase recorded as a
// snapshot step and the whole sequence asserted by
// verify_aicl_panel_enter_poll_snapshot_sequence():
//
//   1 healthy-unexpanded: all ALL_LOADED, hud v1,
//      Enter on the healthy focused row refuses by
//      name, snapshot expanded=0.
//   2 broken-unexpanded: hud.aicl breaks (game
//      PARTIAL isolated, hud rolls back to active
//      v1), poll registers the caller-supplied detail
//      inputs, snapshot still expanded=0.
//   3 enter-expanded: Enter expands script:hud
//      (verbatim named error, error_code=E_PARSE,
//      location=not_reported_by_runtime,
//      rollback_state=ACTIVE_VERSION_KEPT
//      active_version=1), nav to pkg:game, Enter
//      expands it too (panel order), back to hud.
//   4 healed-pruned: hud.aicl fixed (all ALL_LOADED,
//      hud v2), the poll apply prunes both healed
//      expansions by name (ENTER_TOGGLE_PRUNED:...:
//      reason=row_healed:via=poll), snapshot
//      expanded=0, Enter refuses as healthy again.
//
// The sequence verifier recomputes every snapshot
// hash, checks expanded blocks / focus / needles,
// and requires every vanished expansion to be named
// by its prune event. Any step landing outside its
// expected named outcome exits nonzero with a DEMO_
// named error. No GUI, no terminal control, no file
// watcher (polling is explicit batch reload).
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory; same line as advance24/25):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -isystem third_party/aicl
//     tools/aicl_panel_enter_poll_sequence_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_panel_enter_poll_sequence_demo
// Usage: aicl_panel_enter_poll_sequence_demo [temp-dir]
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
#include "weftforge/render/m8_m11_advance26.h"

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
  std::fprintf(
      stderr,
      "AICL_PANEL_ENTER_POLL_SEQUENCE_DEMO_FAILED:%s\n",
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
  // AiPolicy caliber first: default offline, online
  // authorization denied, A3 not widened by this demo
  // or by any step below.
  const wf::aicl_host::HotReloadConfig default_cfg;
  if (default_cfg.ai_policy.online_allowed)
    return fail("DEMO_AI_POLICY_ONLINE_ALLOWED_BY_DEFAULT");
  if (default_cfg.ai_policy.authorize("ASK") !=
      wf::aicl_host::AiclError::AiOnlineDenied)
    return fail("DEMO_AI_POLICY_AUTHORIZE_NOT_DENIED");
  std::printf(
      "ai_policy default online_allowed=false "
      "authorize=AiOnlineDenied a3_online_authorized=false\n");

  const bool keep_dir = argc > 1;
  fs::path dir;
  if (keep_dir) {
    dir = argv[1];
  } else {
    dir = fs::temp_directory_path() /
          "wf_aicl_panel_enter_poll_sequence_demo";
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
  // one hot reloader per script, last ReloadResult
  // kept so script console rows carry the real
  // outcome. HotReloadConfig default: AiPolicy
  // offline (asserted above).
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
  std::vector<AiclPanelEnterPollSnapshotStep> steps;

  // One poll: write hud, batch-load, rebuild panel,
  // diff, seed/apply the toggle. Returns the toggle
  // events of the seed/apply for the snapshot step.
  auto poll = [&](const char* step, const std::string& hud_src,
                  const std::map<std::string, std::string>&
                      expect_status,
                  std::size_t expect_loaded,
                  std::size_t expect_failed,
                  const std::vector<AiclPanelErrorDetailInput>&
                      detail_inputs,
                  std::vector<std::string>& events_out) -> int {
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
    AiclPanelEnterToggleResult applied;
    if (!toggle.seeded()) {
      applied = toggle.reset(panel.rows(), "script:hud",
                             "script:hud", 2, detail_inputs);
    } else {
      applied = toggle.apply(diff, panel.rows(), detail_inputs);
    }
    if (!applied.ok()) return fail(applied.error);
    if (applied.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    events_out = applied.events;
    for (const std::string& event : applied.events)
      std::printf("poll_event %s\n", event.c_str());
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

  auto record = [&](const char* label,
                    std::vector<std::string> events,
                    std::vector<std::string> expected_expanded,
                    std::vector<std::string> needles,
                    std::vector<std::string> forbidden) -> int {
    AiclPanelEnterPollSnapshotStep s;
    s.label = label;
    s.snapshot = toggle.render();
    s.events = std::move(events);
    s.expected_expanded_ids = std::move(expected_expanded);
    s.check_focus = true;
    s.expected_focused_id = "script:hud";
    s.expected_text_needles = std::move(needles);
    s.forbidden_text_needles = std::move(forbidden);
    if (!s.snapshot.ok()) return fail(s.snapshot.error);
    if (s.snapshot.ai_policy_widened)
      return fail("DEMO_AI_POLICY_WIDENED");
    std::printf("=== step %s focus=%s expanded=%lld ===\n",
                label, s.snapshot.focused_id.c_str(),
                static_cast<long long>(
                    s.snapshot.expanded_count));
    std::fputs(s.snapshot.text.c_str(), stdout);
    for (const std::string& line : s.snapshot.detail_lines)
      std::printf("%s\n", line.c_str());
    steps.push_back(std::move(s));
    return 0;
  };

  auto key = [&](const char* name, const char* expect_action,
                 const char* expect_focus,
                 std::vector<std::string>* events_out) -> int {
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
    if (events_out != nullptr)
      events_out->insert(events_out->end(), r.events.begin(),
                         r.events.end());
    return 0;
  };

  std::vector<std::string> events;
  // 1. Healthy: focus script:hud, Enter refuses by
  //    name, snapshot expanded=0.
  if (int rc = poll("1-healthy", hud_good,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0, {}, events))
    return rc;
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
  if (int rc = record("healthy-unexpanded", events, {},
                      {"expanded=0", "ai_policy_widened=false"},
                      {"ERROR DETAIL"}))
    return rc;

  // 2. hud breaks: game PARTIAL isolated, hud rolled
  //    back to active v1, detail inputs registered by
  //    the poll apply; snapshot still expanded=0.
  const std::string hud_path = (dir / "hud.aicl").string();
  if (int rc = poll("2-broken", hud_broken,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "PARTIAL"},
                     {"solo-lib", "ALL_LOADED"}},
                    4, 1,
                    {{"script:hud", "ACTIVE_VERSION_KEPT", 1,
                      hud_path},
                     {"pkg:game", "NOT_APPLICABLE", -1, ""}},
                    events))
    return rc;
  if (!reloaders.at("hud.aicl")->has_active() ||
      reloaders.at("hud.aicl")->version() != 1 ||
      last_result.at("hud.aicl").outcome !=
          wf::aicl_host::ReloadOutcome::RolledBack)
    return fail("DEMO_HUD_ROLLBACK_LOST:2-broken");
  if (int rc = record("broken-unexpanded", events, {},
                      {"PARTIAL", "expanded=0"},
                      {"ERROR DETAIL"}))
    return rc;

  // 3. Enter expands script:hud, nav up x4 to
  //    pkg:game, Enter expands it too (panel order),
  //    PageDown + ArrowDown x2 back to script:hud.
  std::vector<std::string> expand_events;
  if (int rc = key("Enter", "EXPANDED", "script:hud",
                   &expand_events))
    return rc;
  for (const char* focus :
       {"script:util", "script:base", "pkg:solo-lib",
        "pkg:game"})
    if (int rc = key("ArrowUp", "FOCUS_MOVED", focus, nullptr))
      return rc;
  if (int rc = key("Enter", "EXPANDED", "pkg:game",
                   &expand_events))
    return rc;
  if (toggle.expanded_ids() !=
      (std::vector<std::string>{"pkg:game", "script:hud"}))
    return fail("DEMO_EXPANDED_ORDER_UNEXPECTED");
  if (int rc = key("PageDown", "FOCUS_MOVED", "script:base",
                   nullptr))
    return rc;
  if (int rc = key("ArrowDown", "FOCUS_MOVED", "script:util",
                   nullptr))
    return rc;
  if (int rc = key("ArrowDown", "FOCUS_MOVED", "script:hud",
                   nullptr))
    return rc;
  if (int rc = record(
          "enter-expanded", expand_events,
          {"pkg:game", "script:hud"},
          {"ERROR DETAIL id=script:hud",
           "ERROR DETAIL id=pkg:game", "error_code=E_PARSE",
           "location=not_reported_by_runtime",
           "rollback_state=ACTIVE_VERSION_KEPT",
           "active_version=1", "expanded=2",
           "ai_policy_widened=false"},
          {}))
    return rc;

  // 4. hud fixed: v2 active, all ALL_LOADED, poll
  //    apply prunes both healed expansions by name.
  if (int rc = poll("4-healed", hud_fixed,
                    {{"core-lib", "ALL_LOADED"},
                     {"game", "ALL_LOADED"},
                     {"solo-lib", "ALL_LOADED"}},
                    5, 0, {}, events))
    return rc;
  if (reloaders.at("hud.aicl")->version() != 2)
    return fail("DEMO_HUD_VERSION_UNEXPECTED:4-healed:2");
  if (!toggle.expanded_ids().empty())
    return fail("DEMO_EXPANDED_NOT_PRUNED:4-healed");
  bool pruned_game = false;
  bool pruned_hud = false;
  for (const std::string& e : events) {
    if (contains(e, "ENTER_TOGGLE_PRUNED:pkg:game"))
      pruned_game = true;
    if (contains(e, "ENTER_TOGGLE_PRUNED:script:hud"))
      pruned_hud = true;
  }
  if (!pruned_game || !pruned_hud)
    return fail("DEMO_PRUNE_EVENTS_MISSING:4-healed");
  if (int rc = record("healed-pruned", events, {},
                      {"expanded=0", "ai_policy_widened=false"},
                      {"ERROR DETAIL"}))
    return rc;
  const AiclPanelEnterToggleResult healthy_again =
      toggle.handle_key_name("Enter");
  if (healthy_again.ok() ||
      !contains(healthy_again.error, "EXPAND_HEALTHY_ROW"))
    return fail("DEMO_HEALTHY_ENTER_AFTER_FIX_UNEXPECTED:" +
                healthy_again.error);
  std::printf("healthy_enter_refused: %s\n",
              healthy_again.error.c_str());

  // Whole-sequence assertion over the recorded
  // snapshots (hash recompute, blocks, focus,
  // needles, prune naming, healed final state).
  const AiclPanelEnterPollSnapshotSequence seq =
      verify_aicl_panel_enter_poll_snapshot_sequence(steps);
  if (!seq.ok()) return fail(seq.error);
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  if (seq.step_count != 4 || seq.pruned_ids.size() != 2 ||
      seq.ai_policy_widened || seq.a3_online_authorized)
    return fail("DEMO_SEQUENCE_SHAPE_UNEXPECTED");

  if (!keep_dir) {
    std::error_code rm_ec;
    fs::remove_all(dir, rm_ec);
  }
  std::printf(
      "AICL_PANEL_ENTER_POLL_SEQUENCE_DEMO_OK rows=8 "
      "steps=4 partial_isolated=game "
      "enter_expand=pkg:game,script:hud "
      "pruned_on_fix=2 error_code=E_PARSE "
      "location=not_reported_by_runtime "
      "rollback_state=ACTIVE_VERSION_KEPT active_version=1 "
      "fixed_version=2 sequence_hash=%016llx "
      "ai_policy_widened=false "
      "a3_online_authorized=false\n",
      static_cast<unsigned long long>(seq.hash));
  return 0;
}
