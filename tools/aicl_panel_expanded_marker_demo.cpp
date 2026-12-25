// Shuttleforge AICL panel expanded-marker text demo
// (advance28, 2026-12-26): pure-data panel rows
// (pkg:game + script:hud broken, script:menu
// healthy) through the real advance13 poll differ
// and advance27 expansion diff, then
// render_aicl_panel_expanded_marker_text() renders
// [v]/[>] expansion markers per row line with the
// diff folded in as fields=expanded lines,
// cross-validated against the rendered expanded
// set. Collapse back to [>] is rendered too.
// Probes: unknown expanded id, diff/rendered
// after-state mismatch and an AiPolicy-widened
// claim must refuse by name with no text. AiPolicy
// is never widened and the A3 online channel stays
// unauthorized (asserted in every snapshot footer);
// this demo does not drive the vendored .aicl
// runtime (advance27 demo covers that), no GUI, no
// terminal control. Carrier 0/4, template 0/7,
// READY NONE, formal_assets=0.
//
// Build: g++ -std=c++20 -Iinclude -O1 -Wall -Wextra
//   tools/aicl_panel_expanded_marker_demo.cpp
//   -pthread -o /tmp/aicl_panel_expanded_marker_demo
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance28.h"

using namespace wf::milestone;

namespace {
int refuse(const std::string& error) {
  std::fprintf(stderr,
               "AICL_PANEL_EXPANDED_MARKER_DEMO_FAILED:%s\n",
               error.c_str());
  return 2;
}
int check_failed(const char* what) {
  std::fprintf(
      stderr,
      "AICL_PANEL_EXPANDED_MARKER_DEMO_CHECK_FAILED:%s\n",
      what);
  return 3;
}
bool contains(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos;
}
AiclPanelRow panel_row(const char* id, const char* status,
                       bool error) {
  AiclPanelRow row;
  row.id = id;
  row.kind = std::string(id).rfind("pkg:", 0) == 0
                 ? AiclPanelRowKind::Package
                 : AiclPanelRowKind::Script;
  row.title = id;
  row.status = status;
  row.status_class = error ? AiclPanelStatusClass::Warn
                           : AiclPanelStatusClass::Ok;
  row.detail = error ? "failed=1" : "loaded=1/1";
  if (error) row.error = "hud.aicl:2:5 E_PARSE broken";
  return row;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 1)
    return refuse(std::string("AICL_DEMO_UNEXPECTED_ARG:") +
                  argv[1]);
  const std::vector<AiclPanelRow> healthy = {
      panel_row("pkg:game", "ALL_LOADED", false),
      panel_row("script:hud", "AICL_HOT_RELOAD_OK", false),
      panel_row("script:menu", "AICL_HOT_RELOAD_OK", false)};
  const std::vector<AiclPanelRow> broken = {
      panel_row("pkg:game", "PARTIAL", true),
      panel_row("script:hud", "AICL_HOT_RELOAD_ROLLED_BACK",
                true),
      panel_row("script:menu", "AICL_HOT_RELOAD_OK", false)};
  AiclPanelPollDiffer differ;
  differ.poll(healthy);
  const AiclPanelPollDiff broken_diff = differ.poll(broken);
  if (!broken_diff.ok()) return refuse(broken_diff.error);

  AiclPanelExpansionDiffInput expand_in;
  expand_in.base = broken_diff;
  expand_in.prev_expanded_ids = {};
  expand_in.next_expanded_ids = {"pkg:game", "script:hud"};
  expand_in.events = {"ENTER_EXPAND:pkg:game:expanded=1",
                      "ENTER_EXPAND:script:hud:expanded=2"};
  const AiclPanelExpansionDiff expanded =
      diff_aicl_panel_expansion(expand_in);
  if (!expanded.ok()) return refuse(expanded.error);
  const AiclPanelExpandedMarkerText text =
      render_aicl_panel_expanded_marker_text(
          broken, "pkg:game", "script:hud",
          {"script:hud", "pkg:game"}, expanded);
  if (!text.ok()) return refuse(text.error);
  std::printf("%s", text.text.c_str());
  for (const std::string& line : text.lines)
    std::printf("%s\n", line.c_str());
  if (text.expanded_count != 2 || text.collapsed_count != 1 ||
      text.markers.size() != 3 ||
      text.markers[0].marker != "[v]" ||
      text.markers[1].marker != "[v]" ||
      text.markers[2].marker != "[>]" ||
      text.diff_expansion_changes != 2 ||
      text.ai_policy_widened || text.a3_online_authorized ||
      !contains(text.text, "fields=expanded") ||
      !contains(text.text, "a3_online_authorized=false"))
    return check_failed("expanded marker shape drift");

  // Collapse hud: marker back to [>], diff line names
  // fields=expanded cause=ENTER_COLLAPSE.
  AiclPanelExpansionDiffInput collapse_in;
  collapse_in.base = AiclPanelPollDiff{};
  collapse_in.prev_expanded_ids = {"pkg:game", "script:hud"};
  collapse_in.next_expanded_ids = {"pkg:game"};
  collapse_in.events = {"ENTER_COLLAPSE:script:hud:expanded=1"};
  const AiclPanelExpansionDiff collapsed =
      diff_aicl_panel_expansion(collapse_in);
  if (!collapsed.ok()) return refuse(collapsed.error);
  const AiclPanelExpandedMarkerText after =
      render_aicl_panel_expanded_marker_text(
          broken, "", "", {"pkg:game"}, collapsed);
  if (!after.ok()) return refuse(after.error);
  std::printf("%s", after.text.c_str());
  if (after.markers[1].marker != "[>]" ||
      !contains(after.text,
                "diff [>] id=script:hud fields=expanded "
                "cause=ENTER_COLLAPSE"))
    return check_failed("collapse marker drift");

  // Probe 1: unknown expanded id refuses by name.
  const AiclPanelExpandedMarkerText unknown =
      render_aicl_panel_expanded_marker_text(
          broken, "", "", {"script:nope"});
  if (unknown.ok() || !unknown.text.empty() ||
      !contains(unknown.error,
                "EXPANDED_ID_UNKNOWN:id=script:nope"))
    return check_failed("unknown expanded id not refused");
  std::printf("unknown_expanded_id_refused: %s\n",
              unknown.error.c_str());
  // Probe 2: diff after-state vs rendered set.
  const AiclPanelExpandedMarkerText mismatch =
      render_aicl_panel_expanded_marker_text(
          broken, "", "", {"pkg:game"}, expanded);
  if (mismatch.ok() || !mismatch.text.empty() ||
      !contains(mismatch.error, "DIFF_AFTER_STATE_MISMATCH"))
    return check_failed("after-state mismatch not refused");
  std::printf("after_state_mismatch_refused: %s\n",
              mismatch.error.c_str());
  // Probe 3: AiPolicy-widened claim refuses by name.
  AiclPanelExpandedMarkerConfig widened_cfg;
  widened_cfg.ai_policy_widened = true;
  const AiclPanelExpandedMarkerText widened =
      render_aicl_panel_expanded_marker_text(
          broken, "", "", {}, {}, widened_cfg);
  if (widened.ok() || !widened.text.empty() ||
      !contains(widened.error, "AI_POLICY_WIDENED"))
    return check_failed("widened claim not refused");
  std::printf("ai_policy_widened_refused: %s\n",
              widened.error.c_str());

  std::printf(
      "AICL_PANEL_EXPANDED_MARKER_DEMO_OK rows=3 "
      "expanded=2 collapsed=1 markers=[v],[>] "
      "diff_expansion_changes=2 fields=expanded "
      "ai_policy_widened=false a3_online_authorized=false\n");
  return 0;
}
