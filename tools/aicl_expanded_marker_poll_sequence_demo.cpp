// Shuttleforge AICL expanded-marker poll sequence
// demo (advance29, 2026-12-26): real .aicl scripts
// (three packages, one real AiclHotReloader per
// script, vendored AICL runtime, AiPolicy default
// offline -- online_allowed asserted false and
// authorize() asserted denied, A3 online channel
// untouched, a3_online_authorized=false) driven
// healthy -> broken -> Enter-expanded ->
// fixed/healed through the real poll + Enter toggle
// path, with every step rendered as advance28
// expanded-marker panel text ([v] expanded / [>]
// collapsed per row) and the whole sequence asserted
// by build_aicl_expanded_marker_poll_sequence():
// each step's marker sequence and expanded id set
// must match the hard-coded expectation for that
// phase, and the panel text must carry the markers
// in panel order.
//
//   1 healthy: all ALL_LOADED, Enter on the healthy
//      focused row refuses by name, all [>].
//   2 broken-unexpanded: hud.aicl breaks (game
//      PARTIAL isolated, hud rolls back to active
//      v1), still all [>].
//   3 enter-expanded: Enter expands script:hud,
//      nav to pkg:game, Enter expands it too;
//      exactly those two rows carry [v].
//   4 healed-pruned: hud.aicl fixed (all
//      ALL_LOADED, hud v2), poll prunes both healed
//      expansions by name, all [>] again.
//
// Probes: a flipped expected marker sequence and an
// AiPolicy-widened claim must refuse by name with no
// partial sequence. No GUI, no terminal control, no
// file watcher (polling is explicit batch reload).
// Carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.
//
// Build (single demo TU + vendored runtime sources,
// serial, low memory; same line as advance26):
//   g++ -std=c++20 -O0 -Wall -Wextra -I include
//     -isystem third_party/aicl
//     tools/aicl_expanded_marker_poll_sequence_demo.cpp
//     third_party/aicl/util.cpp third_party/aicl/lexer.cpp
//     third_party/aicl/parser.cpp
//     third_party/aicl/compiler.cpp
//     third_party/aicl/vm.cpp third_party/aicl/stdlib.cpp
//     third_party/aicl/ai.cpp
//     src/framework/aicl_runtime.cpp -pthread
//     -o /tmp/aicl_expanded_marker_poll_sequence_demo
// Usage: aicl_expanded_marker_poll_sequence_demo
//   [temp-dir] (default: fresh temp dir, removed on
//   exit; explicit dir is left for inspection)
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/aicl_hot_reload.h"
#include "weftforge/render/m8_m11_advance29.h"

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
      "AICL_EXPANDED_MARKER_POLL_SEQUENCE_DEMO_FAILED:%s\n",
      error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "AICL_EXPANDED_MARKER_POLL_SEQUENCE_DEMO_CHECK_"
      "FAILED:%s\n",
      what);
  return 3;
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
// Expected marker sequence from panel row order and
// the hard-coded expanded set for the phase (never
// from the toggle's own expanded set).
std::string expected_sequence(
    const std::vector<AiclPanelRow>& rows,
    const std::set<std::string>& expanded) {
  std::string sequence;
  for (const AiclPanelRow& row : rows)
    sequence += expanded.count(row.id) ? "[v]" : "[>]";
  return sequence;
}

}  // namespace

int main(int argc, char** argv) {
  // AiPolicy caliber first: default offline, online
  // authorization denied, A3 not widened by any step.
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
          "wf_aicl_expanded_marker_poll_sequence_demo";
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  struct Cleanup {
    fs::path dir;
    bool keep;
    ~Cleanup() {
      if (!keep) {
        std::error_code ec;
        fs::remove_all(dir, ec);
      }
    }
  } cleanup{dir, keep_dir};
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
  std::vector<AiclExpandedMarkerPollStepInput> steps;
  AiclPanelPollDiff last_poll_diff;
  std::vector<std::string> prev_expanded;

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
    last_poll_diff = diff;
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

  // Record one marker step: expansion diff folded
  // from the last poll diff + this transition's
  // toggle events; expectation hard-coded per phase.
  auto record = [&](const char* label,
                    const std::vector<std::string>& events,
                    const std::vector<std::string>&
                        expected_expanded) -> int {
    AiclPanelExpansionDiffInput diff_in;
    diff_in.base = last_poll_diff;
    diff_in.prev_expanded_ids = prev_expanded;
    diff_in.next_expanded_ids = toggle.expanded_ids();
    diff_in.events = events;
    const AiclPanelExpansionDiff diff =
        diff_aicl_panel_expansion(diff_in);
    if (!diff.ok()) return fail(diff.error);
    AiclExpandedMarkerPollStepInput in;
    in.label = label;
    in.rows = toggle.rows();
    in.selected_id = toggle.selected_id();
    in.focused_id = toggle.focused_id();
    in.expanded_ids = toggle.expanded_ids();
    in.expected_expanded_ids = expected_expanded;
    in.expected_marker_sequence = expected_sequence(
        in.rows,
        std::set<std::string>(expected_expanded.begin(),
                              expected_expanded.end()));
    in.diff = diff;
    std::printf(
        "record step=%s rows=%zu expanded=%zu "
        "expected_marker_sequence=%s\n",
        label, in.rows.size(), in.expanded_ids.size(),
        in.expected_marker_sequence.c_str());
    prev_expanded = toggle.expanded_ids();
    steps.push_back(std::move(in));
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
  // 1. Healthy: Enter refuses by name, all [>].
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
  if (int rc = record("healthy", events, {})) return rc;

  // 2. hud breaks: game PARTIAL, hud rolled back to
  //    v1, still all [>].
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
  if (int rc = record("broken-unexpanded", events, {}))
    return rc;
  const AiclPanelPollDiff broken_diff = last_poll_diff;

  // 3. Enter expands script:hud, nav up to pkg:game,
  //    Enter expands it too, back to script:hud.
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
  last_poll_diff = broken_diff;  // expansion base diff
  if (int rc = record("enter-expanded", expand_events,
                      {"pkg:game", "script:hud"}))
    return rc;

  // 4. hud fixed: v2, all ALL_LOADED, poll prunes
  //    both healed expansions, all [>] again.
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
  if (int rc = record("healed-pruned", events, {})) return rc;
  const AiclPanelEnterToggleResult healthy_again =
      toggle.handle_key_name("Enter");
  if (healthy_again.ok() ||
      !contains(healthy_again.error, "EXPAND_HEALTHY_ROW"))
    return fail("DEMO_HEALTHY_ENTER_AFTER_FIX_UNEXPECTED:" +
                healthy_again.error);
  std::printf("healthy_enter_refused: %s\n",
              healthy_again.error.c_str());

  // Whole-sequence marker assertion + panel texts.
  const AiclExpandedMarkerPollSequence seq =
      build_aicl_expanded_marker_poll_sequence(steps);
  if (!seq.ok()) return fail(seq.error);
  for (const AiclExpandedMarkerPollStep& step : seq.steps) {
    std::printf("=== step %s marker_sequence=%s ===\n",
                step.label.c_str(),
                step.marker_sequence.c_str());
    std::fputs(step.marker_text.text.c_str(), stdout);
    if (!contains(step.marker_text.text,
                  "a3_online_authorized=false") ||
        step.marker_text.ai_policy_widened ||
        step.marker_text.a3_online_authorized)
      return check_failed("step policy flags drift");
  }
  for (const std::string& line : seq.lines)
    std::printf("%s\n", line.c_str());
  if (seq.step_count != 4 || seq.ai_policy_widened ||
      seq.a3_online_authorized)
    return check_failed("sequence shape drift");
  const std::int64_t want_expanded[4] = {0, 0, 2, 0};
  for (std::size_t i = 0; i < seq.steps.size(); ++i) {
    if (seq.steps[i].marker_text.expanded_count !=
        want_expanded[i])
      return check_failed("step expanded count drift");
    int v_count = 0;
    const std::string& s = seq.steps[i].marker_sequence;
    for (std::size_t at = s.find("[v]"); at != std::string::npos;
         at = s.find("[v]", at + 3))
      ++v_count;
    if (v_count != want_expanded[i])
      return check_failed("step [v] marker count drift");
  }
  if (!contains(seq.steps[2].marker_text.text,
                "diff [v] id=script:hud fields=expanded "
                "cause=ENTER_EXPAND") ||
      !contains(seq.steps[3].marker_text.text,
                "cause=ENTER_TOGGLE_PRUNED"))
    return check_failed("diff marker lines drift");

  // Probe 1: flipped expected marker sequence refuses.
  std::vector<AiclExpandedMarkerPollStepInput> flipped = steps;
  flipped[2].expected_marker_sequence =
      std::string(flipped[2].rows.size() * 3, 'x');
  const AiclExpandedMarkerPollSequence flipped_r =
      build_aicl_expanded_marker_poll_sequence(flipped);
  if (flipped_r.ok() || !flipped_r.steps.empty() ||
      !contains(flipped_r.error, "MARKER_SEQUENCE_MISMATCH"))
    return check_failed("flipped marker sequence not refused");
  std::printf("marker_sequence_mismatch_refused: %s\n",
              flipped_r.error.c_str());
  // Probe 2: AiPolicy-widened claim refuses.
  AiclExpandedMarkerPollSequenceConfig widened_cfg;
  widened_cfg.ai_policy_widened = true;
  const AiclExpandedMarkerPollSequence widened_r =
      build_aicl_expanded_marker_poll_sequence(steps,
                                               widened_cfg);
  if (widened_r.ok() || !widened_r.steps.empty() ||
      !contains(widened_r.error, "AI_POLICY_WIDENED"))
    return check_failed("widened claim not refused");
  std::printf("ai_policy_widened_refused: %s\n",
              widened_r.error.c_str());

  std::printf(
      "AICL_EXPANDED_MARKER_POLL_SEQUENCE_DEMO_OK rows=8 "
      "steps=4 healthy_marker_sequence=%s "
      "broken_marker_sequence=%s "
      "enter_expanded_marker_sequence=%s "
      "healed_marker_sequence=%s "
      "enter_expand=pkg:game,script:hud pruned_on_fix=2 "
      "fixed_version=2 sequence_hash=%016llx "
      "ai_policy_widened=false "
      "a3_online_authorized=false\n",
      seq.marker_sequences[0].c_str(),
      seq.marker_sequences[1].c_str(),
      seq.marker_sequences[2].c_str(),
      seq.marker_sequences[3].c_str(),
      static_cast<unsigned long long>(seq.hash));
  return 0;
}
