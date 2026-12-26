// Eighty-fifth cut B group: editor step 33 tenth
// batch of real ImGui panel rendering
// (editor_panels85) -- CJK font gap plan,
// Localization, Build packaging, Network session,
// Scene document, Save slots and Plugin manifests
// (the first seven remaining stubs in registry
// sorted order) drawn from their data layers
// (cjk53, l10n62, build61, network63, scenedoc59,
// save63, plugin58) in a headless ImGui context:
// each panel submits real vertices/draw commands
// for real rows, edits through the data APIs change
// what is drawn, refusals are named and leave
// documents untouched, empty documents draw their
// named empty states, and the stub count drops from
// 12 to 5 (implemented 53 -> 60 of 65; none of the
// seven was already implemented, checked against
// every earlier batch). Honest caliber kept: CJK
// bundled=false redistributed=false merged=false,
// localization exported=false written=false
// applied=false, build built=false packaged=false,
// network transport_attached=false
// socket_opened=false, scene written=false
// loaded_from_file=false uploaded=false, save
// written_to_disk=false loaded=false, plugin
// loaded=false executed=false. A3 stays
// unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own
// main, single TU. The VM has no DISPLAY:
// real-window GUI rendering and real clicks
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor85.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf85/t85editor
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels85.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace p76 = wf::editor::panels76;
namespace p77 = wf::editor::panels77;
namespace p78 = wf::editor::panels78;
namespace p79 = wf::editor::panels79;
namespace p80 = wf::editor::panels80;
namespace p81 = wf::editor::panels81;
namespace p82 = wf::editor::panels82;
namespace p83 = wf::editor::panels83;
namespace p84 = wf::editor::panels84;
namespace p85 = wf::editor::panels85;
namespace cjk53 = wf::editor::cjk53;
namespace l10n62 = wf::editor::l10n62;
namespace build61 = wf::editor::build61;
namespace network63 = wf::editor::network63;
namespace scenedoc59 = wf::editor::scenedoc59;
namespace save63 = wf::editor::save63;
namespace plugin58 = wf::editor::plugin58;

template <typename Draw>
p85::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p85::collect_frame_stats();
}

std::string title_of(const reg::PanelRegistry& registry,
                     const char* panel_id) {
  const reg::PanelEntry* entry =
      reg::find_panel(registry, panel_id);
  return entry ? win::window_title(*entry) : "";
}

void test_registry_counts() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  check(!p85::kRealWindowVerified,
        "panels85 caliber flag false");
  check(!p85::kA3OnlineAuthorized && !p85::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p85::kRenderedCount == 7,
        "seven newly rendered stub panels");
  check(p76::kImplementedTotal == 10 &&
            p77::kImplementedTotal == 15 &&
            p78::kImplementedTotal == 20 &&
            p79::kImplementedTotal == 25 &&
            p80::kImplementedTotal == 30 &&
            p81::kImplementedTotal == 34 &&
            p82::kImplementedTotal == 40 &&
            p83::kImplementedTotal == 46 &&
            p84::kImplementedTotal == 53,
        "earlier batch totals unchanged");
  check(p85::kImplementedTotal == 60,
        "implemented total 53+7=60");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p85::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p85::stub_remaining_count(registry) == 5,
        "stub remaining 65-60=5");
  check(p84::stub_remaining_count(registry) == 12,
        "panels84 stub count still 12 on its own caliber");
  const char* expected_ids[7] = {
      "cjk_font", "localization", "build", "network",
      "scene_doc", "save", "plugin"};
  const char* expected_names[7] = {
      "CJK font gap plan", "Localization",
      "Build packaging", "Network session",
      "Scene document", "Save slots", "Plugin manifests"};
  for (int i = 0; i < 7; ++i) {
    check(std::strcmp(p85::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p85::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p85::is_rendered85(expected_ids[i]),
          "rendered id recognised");
    check(!p84::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p85::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(entry != nullptr &&
              entry->title == expected_names[i],
          "panel name is the registry title");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  // The seven are the first seven of the remaining
  // stub set in registry sorted order.
  win::PanelVisibility all_visible;
  for (const reg::PanelEntry& entry : registry.panels)
    all_visible.visible_ids.push_back(entry.panel_id);
  std::sort(all_visible.visible_ids.begin(),
            all_visible.visible_ids.end());
  const std::vector<reg::PanelEntry> stubs84 =
      p84::stub_panels84(registry, all_visible);
  check(stubs84.size() == 12, "12 stubs before this batch");
  for (int i = 0; i < 7; ++i)
    check(stubs84[static_cast<std::size_t>(i)].panel_id ==
              expected_ids[i],
          "batch is first seven stubs in sorted order");
  check(p85::stub_panels85(registry, all_visible).size() ==
            5,
        "5 stubs remain with everything visible");
  check(!p85::is_rendered85("profiler") &&
            !p85::is_rendered_any("profiler"),
        "profiler still a stub");
  check(p85::stub_panels85(registry, all_visible)[0]
                .panel_id == "profiler",
        "next remaining stub is profiler");
  check(p85::is_rendered_any("outliner_drag") &&
            p85::is_rendered_any("script_vm") &&
            p85::is_rendered_any("ai_assist") &&
            p85::is_rendered_any("cjk_font") &&
            p85::is_rendered_any("plugin"),
        "rendered-any spans all batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p85::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the seven");
  check(p85::stub_panels85(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p85::RenderedPanel& panel :
       p85::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::set_visible(registry, &visibility, "profiler",
                         true)
            .empty(),
        "open profiler stub");
  check(win::visible_count(visibility) == 13,
        "visible 5+7+1=13");
  check(p84::stub_panels84(registry, visibility).size() == 8,
        "panels84 stub set counts seven plus profiler");
  check(p85::stub_panels85(registry, visibility).size() == 1,
        "panels85 stub set drops to profiler only");
  check(p85::stub_panels85(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p85::rendered_visible(registry, visibility).size() ==
            7,
        "seven rendered panels visible");
  const std::string description =
      p85::describe_panels85(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=60") &&
            contains(description, "rendered85=7") &&
            contains(description, "stubs_remaining=5") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "rendered_shown=7") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 13 &&
            shown.shown == 13,
        "shown equals visible");
}

void test_cjk_font(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "cjk_font");
  p85::CjkFontState state;
  p85::CjkFontResult result;
  p85::FrameStats stats = frame([&] {
    result = p85::draw_cjk_font_gap_plan(title.c_str(),
                                         &state);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "cjk font submits vertices/draw commands");
  check(result.draw.visible && result.candidate_rows == 5 &&
            result.range_rows == 8,
        "linux candidates and required ranges drawn");
  check(!result.probed && !result.selected_found &&
            result.selection_error.empty(),
        "unprobed empty state named, nothing assumed");
  check(result.covered_ranges == 1 &&
            result.missing_ranges == 7 &&
            contains(result.coverage_error,
                     "CjkGlyphCoverageMissing") &&
            contains(result.coverage_error, "cjk_unified"),
        "only latin covered, CJK ranges missing by name");
  check(contains(result.merge_error, "CjkFontMergeNoPath"),
        "merge plan without selection refused by name");
  check(!result.bundled && !result.redistributed &&
            !result.copied && !result.merged,
        "cjk caliber flags false");

  // Injected probe: only the WenQuanYi candidate is
  // usable, so selection lands there after 4 tries.
  const auto fake_probe =
      [](const std::string& path) {
        cjk53::FontProbeResult probe;
        probe.path = path;
        if (path.find("wqy") != std::string::npos) {
          probe.exists = true;
          probe.is_regular_file = true;
          probe.size_bytes = 123456;
        }
        return probe;
      };
  check(p85::probe_cjk_font(&state, fake_probe).empty(),
        "probe selects the usable candidate");
  check(state.selection.ok() && state.selection.tried == 4 &&
            contains(state.selection.selected.path, "wqy"),
        "first usable candidate wins");
  std::snprintf(state.sample, sizeof(state.sample), "A%s",
                "\xe4\xb8\xad");
  stats = frame([&] {
    result = p85::draw_cjk_font_gap_plan(title.c_str(),
                                         &state);
  });
  check(stats.vertices > 0 && result.probed &&
            result.selected_found &&
            result.selection_error.empty(),
        "probed selection drawn");
  check(result.missing_codepoints == 1,
        "sample CJK codepoint missing from embedded font");
  check(contains(result.merge_error,
                 "CjkGlyphCoverageMissing"),
        "merge still refused on coverage, not path");

  // Nothing usable: named missing refusal.
  const auto empty_probe =
      [](const std::string& path) {
        cjk53::FontProbeResult probe;
        probe.path = path;
        return probe;
      };
  check(contains(p85::probe_cjk_font(&state, empty_probe),
                 "CjkFontMissing"),
        "no usable font refused by name");
  stats = frame([&] {
    result = p85::draw_cjk_font_gap_plan(title.c_str(),
                                         &state);
  });
  check(!result.selected_found &&
            contains(result.selection_error, "CjkFontMissing"),
        "missing font state drawn by name");

  // Invalid UTF-8 sample is a named refusal.
  state.sample[0] = static_cast<char>(0xff);
  state.sample[1] = '\0';
  stats = frame([&] {
    result = p85::draw_cjk_font_gap_plan(title.c_str(),
                                         &state);
  });
  check(contains(result.sample_error, "Utf8Invalid"),
        "invalid sample refused by name");

  // Platform switch changes the candidate rows.
  state.platform_index = 1;
  state.probed = false;
  state.probes.clear();
  state.selection = cjk53::CjkFontSelection{};
  state.sample[0] = '\0';
  stats = frame([&] {
    result = p85::draw_cjk_font_gap_plan(title.c_str(),
                                         &state);
  });
  check(result.candidate_rows == 4 && !result.probed,
        "windows candidate rows drawn unprobed");

  check(contains(p85::refuse_bundle_cjk_font(),
                 "CjkFontRedistributionRefused"),
        "bundling a system font refused by name");
  check(contains(p85::refuse_merge_cjk_atlas(state),
                 "CjkFontAtlasMergeRefused") &&
            contains(p85::refuse_merge_cjk_atlas(state),
                     "NOT_VERIFIED"),
        "atlas merge refused by name");
  check(contains(p85::probe_cjk_font(nullptr),
                 "Panels85NullRefused"),
        "null cjk state refused by name");
  p85::CjkFontResult null_result;
  stats = frame([&] {
    null_result =
        p85::draw_cjk_font_gap_plan(title.c_str(), nullptr);
  });
  check(contains(null_result.draw.error,
                 "Panels85NullRefused"),
        "null cjk draw refused by name");
}

void test_localization(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "localization");
  p85::LocalizationState state;
  l10n62::LocPanel panel;
  p85::LocalizationResult result;
  p85::FrameStats stats = frame([&] {
    result = p85::draw_localization(title.c_str(), &state,
                                    &panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "localization submits vertices/draw commands");
  check(result.locale_rows == 0 && result.entry_rows == 0 &&
            contains(result.validate_error,
                     "LocReferenceLocaleNotListed"),
        "empty localization names the reference gap");
  check(!result.exported && !result.written &&
            !result.applied,
        "localization caliber flags false");

  const l10n62::LocPanel before = panel;
  check(contains(p85::author_locale(&panel, "zh-CN"),
                 "LocReferenceLocaleNotListed") &&
            panel == before,
        "non-reference first locale refused, doc untouched");
  check(p85::author_locale(&panel, "en").empty(),
        "reference locale authored");
  check(p85::author_locale(&panel, "zh-CN").empty(),
        "second locale authored");
  check(p85::author_loc_entry(&panel, "en", "menu.start",
                              "Start {0}")
            .empty(),
        "reference entry authored");
  stats = frame([&] {
    result = p85::draw_localization(title.c_str(), &state,
                                    &panel);
  });
  check(result.locale_rows == 2 && result.entry_rows == 1 &&
            result.coverage_rows == 2 &&
            result.missing_rows == 1 &&
            result.validate_error.empty(),
        "locale/entry/coverage/missing rows drawn");

  const l10n62::ExportResult strict =
      l10n62::export_manifest(panel, false);
  check(contains(strict.error, "LocExportIncomplete"),
        "strict export refused while incomplete");
  state.last_export = l10n62::export_manifest(panel, true);
  state.has_export = true;
  check(state.last_export.ok() &&
            state.last_export.digest.size() == 16 &&
            state.last_export.missing == 1,
        "incomplete manifest built as data with digest");
  stats = frame([&] {
    result = p85::draw_localization(title.c_str(), &state,
                                    &panel);
  });
  check(result.manifest_lines > 0 &&
            result.export_digest ==
                state.last_export.digest &&
            !result.exported && !result.written,
        "manifest preview drawn, nothing exported/written");

  check(p85::author_loc_entry(&panel, "zh-CN", "menu.start",
                              "start")
            .empty(),
        "translation authored");
  stats = frame([&] {
    result = p85::draw_localization(title.c_str(), &state,
                                    &panel);
  });
  check(result.missing_rows == 0 &&
            result.mismatch_rows == 1,
        "placeholder mismatch row drawn");
  l10n62::LocEntry fixed;
  fixed.locale = "zh-CN";
  fixed.key = "menu.start";
  fixed.text = "start {0}";
  check(l10n62::update_entry(&panel, fixed).empty(),
        "translation placeholder fixed");
  stats = frame([&] {
    result = p85::draw_localization(title.c_str(), &state,
                                    &panel);
  });
  check(result.mismatch_rows == 0 && result.entry_rows == 2,
        "report complete after fix");

  const l10n62::LocPanel settled = panel;
  check(contains(l10n62::remove_locale(&panel, "en"),
                 "LocLocaleIsReference") &&
            panel == settled,
        "removing reference refused, doc untouched");
  check(contains(p85::author_loc_entry(&panel, "en",
                                       "menu.start", "dup"),
                 "LocEntryDuplicate") &&
            panel == settled,
        "duplicate entry refused, doc untouched");
  check(contains(p85::refuse_write_loc_manifest(panel),
                 "LocManifestWriteRefused"),
        "manifest write refused by name");
  check(contains(p85::refuse_apply_locale(panel),
                 "LocApplyRefused") &&
            contains(p85::refuse_apply_locale(panel),
                     "NOT_VERIFIED"),
        "applying a locale refused by name");
  check(contains(p85::author_locale(nullptr, "en"),
                 "Panels85NullRefused"),
        "null localization refused by name");
}

void test_build(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "build");
  p85::BuildState state;
  build61::BuildPanel panel;
  p85::BuildResult result;
  p85::FrameStats stats = frame([&] {
    result =
        p85::draw_build_packaging(title.c_str(), &state,
                                  &panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "build submits vertices/draw commands");
  check(result.profile_rows == 0 && result.bake_rows == 0 &&
            contains(result.manifest_error,
                     "BuildNoActiveProfile") &&
            contains(result.plan_error, "BuildNoActiveProfile"),
        "empty build names the missing active profile");
  check(!result.built && !result.packaged &&
            !result.written,
        "build caliber flags false");

  check(p85::author_build_profile(&state, &panel).empty(),
        "profile authored on user action");
  check(p85::author_bake_entry(&state, &panel).empty(),
        "bake entry authored on user action");
  check(build61::set_active_profile(
            &panel, panel.profiles.front().id)
            .empty(),
        "profile activated");
  stats = frame([&] {
    result =
        p85::draw_build_packaging(title.c_str(), &state,
                                  &panel);
  });
  check(result.profile_rows == 1 && result.bake_rows == 1 &&
            result.enabled_bakes == 1 &&
            result.manifest_lines > 0 &&
            result.manifest_digest.size() == 16 &&
            result.plan_steps == 5 &&
            result.plan_error.empty(),
        "profile/bake/manifest/plan rows drawn");

  build61::BakeEntry disabled = panel.bake_entries.front();
  disabled.enabled = false;
  check(build61::update_bake_entry(&panel, disabled).empty(),
        "bake entry disabled");
  stats = frame([&] {
    result =
        p85::draw_build_packaging(title.c_str(), &state,
                                  &panel);
  });
  check(result.enabled_bakes == 0 &&
            contains(result.plan_error,
                     "BuildNoEnabledBakeEntries") &&
            result.manifest_error.empty(),
        "plan refused with no enabled bake entries");
  disabled.enabled = true;
  check(build61::update_bake_entry(&panel, disabled).empty(),
        "bake entry re-enabled");

  const build61::BuildPanel settled = panel;
  build61::BuildProfile bad = panel.profiles.front();
  bad.config = build61::BuildConfig::Release;
  bad.development_build = true;
  check(contains(build61::update_profile(&panel, bad),
                 "BuildDevelopmentInRelease") &&
            panel == settled,
        "release development build refused, doc untouched");
  check(contains(build61::remove_profile(
                     &panel, panel.active_profile_id),
                 "BuildProfileActive") &&
            panel == settled,
        "removing active profile refused, doc untouched");
  check(contains(p85::refuse_execute_build(panel),
                 "BuildExecutionRefused") &&
            contains(p85::refuse_execute_build(panel),
                     "NOT_VERIFIED"),
        "executing a build refused by name");
  check(contains(p85::author_build_profile(nullptr, &panel),
                 "Panels85NullRefused"),
        "null build state refused by name");
}

void test_network(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "network");
  p85::NetworkState state;
  network63::NetworkPanel panel;
  p85::NetworkResult result;
  p85::FrameStats stats = frame([&] {
    result =
        p85::draw_network_session(title.c_str(), &state,
                                  &panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "network submits vertices/draw commands");
  check(result.entry_rows == 0 && result.cost_rows == 0 &&
            result.session_state == "offline" &&
            result.total_bytes_per_sec == 0.0 &&
            !result.over_budget,
        "offline empty network drawn at defaults");
  check(!result.transport_attached && !result.socket_opened,
        "network caliber flags false");

  const network63::NetworkPanel before = panel;
  check(contains(network63::transition_session(
                     &panel, network63::SessionState::Client),
                 "NetSessionTransitionInvalid") &&
            panel == before,
        "offline to client refused, doc untouched");
  check(contains(network63::transition_session(
                     &panel,
                     network63::SessionState::Connecting),
                 "NetServerAddressMissing") &&
            panel == before,
        "connecting without address refused by name");
  network63::SessionConfig config = panel.config;
  config.server_address = "127.0.0.1:7777";
  check(network63::set_config(&panel, config).empty(),
        "server address configured while offline");
  check(network63::transition_session(
            &panel, network63::SessionState::Connecting)
            .empty(),
        "model moves to connecting");
  const network63::NetworkPanel connecting = panel;
  check(contains(network63::set_config(&panel, config),
                 "NetConfigLockedWhileActive") &&
            panel == connecting,
        "config locked while active, doc untouched");
  check(network63::transition_session(
            &panel, network63::SessionState::Client)
            .empty(),
        "model moves to client");
  stats = frame([&] {
    result =
        p85::draw_network_session(title.c_str(), &state,
                                  &panel);
  });
  check(result.session_state == "client" &&
            !result.transport_attached &&
            !result.socket_opened,
        "client model drawn, still no transport");
  check(network63::transition_session(
            &panel, network63::SessionState::Offline)
            .empty(),
        "model returns offline");

  check(p85::author_replication_entry(&state, &panel)
            .empty(),
        "replication entry authored");
  check(p85::author_replication_entry(&state, &panel)
            .empty(),
        "second replication entry authored");
  stats = frame([&] {
    result =
        p85::draw_network_session(title.c_str(), &state,
                                  &panel);
  });
  check(result.entry_rows == 2 && result.cost_rows == 2 &&
            std::abs(result.total_bytes_per_sec - 1120.0) <
                0.001,
        "entry and cost rows drawn with estimate");

  const network63::NetworkPanel settled = panel;
  network63::ReplicationEntry bad = panel.entries.front();
  bad.reliability = network63::Reliability::Reliable;
  check(contains(network63::update_entry(&panel, bad),
                 "NetEntryReliableFrequencyTooHigh") &&
            panel == settled,
        "reliable at snapshot rate refused, doc untouched");

  config = panel.config;
  config.budget_bytes_per_sec = 1000;
  check(network63::set_config(&panel, config).empty(),
        "budget lowered while offline");
  stats = frame([&] {
    result =
        p85::draw_network_session(title.c_str(), &state,
                                  &panel);
  });
  check(result.over_budget,
        "over-budget estimate drawn as such");
  check(contains(network63::open_transport(panel),
                 "NetTransportExecutionRefused") &&
            contains(network63::open_transport(panel),
                     "NOT_VERIFIED"),
        "opening transport refused by name");
  check(contains(
            p85::author_replication_entry(nullptr, &panel),
            "Panels85NullRefused"),
        "null network state refused by name");
}

void test_scene_doc(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "scene_doc");
  p85::SceneDocState state;
  scenedoc59::SceneDocument doc;
  p85::SceneDocResult result;
  p85::FrameStats stats = frame([&] {
    result =
        p85::draw_scene_document(title.c_str(), &state, &doc);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "scene doc submits vertices/draw commands");
  check(result.asset_rows == 0 && result.entity_rows == 0 &&
            contains(result.validate_error,
                     "SceneDocNameInvalid") &&
            contains(result.save_error, "SceneDocNameInvalid"),
        "unnamed empty scene doc names the gap");
  check(!result.written && !result.loaded_from_file &&
            !result.uploaded && !result.roundtrip_ok,
        "scene doc caliber flags false");

  const scenedoc59::SceneDocument before = doc;
  check(contains(p85::author_scene_asset(&state, &doc),
                 "SceneDocNameInvalid") &&
            doc == before,
        "authoring before naming refused, doc untouched");
  check(p85::set_scene_doc_name(&doc, "Level One").empty(),
        "document named");
  check(p85::author_scene_asset(&state, &doc).empty(),
        "asset authored on user action");
  check(p85::author_scene_entity(&state, &doc).empty(),
        "entity authored on user action");
  const std::string asset_id = doc.assets.front().id;
  const std::string entity_id = doc.entities.front().id;
  check(p85::scene_doc_edit(
            &doc,
            [&](scenedoc59::SceneDocument* next) {
              next->entities.front().asset_refs.push_back(
                  asset_id);
            })
            .empty(),
        "entity references the asset");
  stats = frame([&] {
    result =
        p85::draw_scene_document(title.c_str(), &state, &doc);
  });
  check(result.asset_rows == 1 && result.entity_rows == 1 &&
            result.text_lines > 0 && result.roundtrip_ok &&
            result.validate_error.empty() &&
            result.save_error.empty(),
        "asset/entity/text rows drawn, round-trip ok");

  const scenedoc59::SceneDocument settled = doc;
  check(contains(
            p85::scene_doc_edit(
                &doc,
                [&](scenedoc59::SceneDocument* next) {
                  next->assets.clear();
                }),
            "SceneDocAssetRefDangling") &&
            doc == settled,
        "removing referenced asset refused, doc untouched");

  check(p85::author_scene_entity(&state, &doc).empty(),
        "second entity authored");
  const std::string second_id = doc.entities.back().id;
  check(p85::scene_doc_edit(
            &doc,
            [&](scenedoc59::SceneDocument* next) {
              next->entities.front().parent_id = second_id;
            })
            .empty(),
        "first entity parented to second");
  const scenedoc59::SceneDocument parented = doc;
  check(contains(
            p85::scene_doc_edit(
                &doc,
                [&](scenedoc59::SceneDocument* next) {
                  next->entities.back().parent_id = entity_id;
                }),
            "SceneDocParentCycle") &&
            doc == parented,
        "parent cycle refused by name, doc untouched");

  // Older document migrates step by step.
  scenedoc59::SceneDocument old;
  old.version = 1;
  old.name = "Old Level";
  scenedoc59::EntityEntry legacy;
  legacy.id = "legacy_1";
  legacy.name = "legacy_1";
  legacy.layer = "";
  legacy.visible = false;
  old.entities.push_back(legacy);
  p85::SceneDocState old_state;
  check(p85::migrate_scene_doc(&old_state, &old).empty() &&
            old.version == scenedoc59::kCurrentVersion &&
            old_state.migration_steps.size() == 2 &&
            old.entities.front().layer == "default" &&
            old.entities.front().visible,
        "v1 document migrates to current with named steps");
  stats = frame([&] {
    result = p85::draw_scene_document(title.c_str(),
                                      &old_state, &old);
  });
  check(result.migration_rows == 2 && result.roundtrip_ok,
        "migration rows drawn, migrated doc round-trips");

  check(contains(p85::refuse_scene_doc_file_io(doc),
                 "SceneDocFileIoRefused") &&
            contains(p85::refuse_scene_doc_file_io(doc),
                     "NOT_VERIFIED"),
        "scene file IO refused by name");
  check(contains(p85::refuse_scene_doc_gpu_upload(doc),
                 "SceneDocGpuUploadRefused") &&
            contains(p85::refuse_scene_doc_gpu_upload(doc),
                     "NOT_VERIFIED"),
        "GPU upload refused by name");
  check(contains(p85::author_scene_asset(nullptr, &doc),
                 "Panels85NullRefused"),
        "null scene doc state refused by name");
}

void test_save(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "save");
  p85::SaveState state;
  save63::SavePanel panel;
  p85::SaveResult result;
  p85::FrameStats stats = frame([&] {
    result = p85::draw_save_slots(title.c_str(), &state,
                                  &panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "save slots submits vertices/draw commands");
  check(result.slot_rows == 0 && result.occupied == 0 &&
            result.migration_rows == 0 &&
            result.validate_error.empty(),
        "empty save panel drawn, validates empty");
  check(!result.written_to_disk && !result.loaded,
        "save caliber flags false");

  const save63::SavePanel before = panel;
  check(contains(p85::author_save_slot(&state, &panel),
                 "SaveSlotPayloadEmpty") &&
            panel == before,
        "empty payload refused by name, doc untouched");
  std::snprintf(state.name_input, sizeof(state.name_input),
                "Hero");
  std::snprintf(state.payload_input,
                sizeof(state.payload_input), "hero=1");
  check(p85::author_save_slot(&state, &panel).empty(),
        "slot authored from typed payload");
  check(panel.slots.size() == 1 &&
            save63::verify_slot(panel, panel.slots.front().id)
                .empty(),
        "authored slot checksum verifies");
  stats = frame([&] {
    result = p85::draw_save_slots(title.c_str(), &state,
                                  &panel);
  });
  check(result.slot_rows == 1 && result.occupied == 1 &&
            result.selected_verify_error.empty() &&
            result.selected_load_error.empty(),
        "slot row drawn with verify/load-plan ok");

  const save63::SavePanel settled = panel;
  save63::Slot overwrite = panel.slots.front();
  overwrite.payload = "hero=2";
  check(contains(save63::write_slot(&panel, overwrite, false),
                 "SaveSlotOverwriteNotConfirmed") &&
            panel == settled,
        "unconfirmed overwrite refused, doc untouched");
  check(contains(save63::delete_slot(
                     &panel, panel.slots.front().id, false),
                 "SaveSlotDeleteNotConfirmed") &&
            panel == settled,
        "unconfirmed delete refused, doc untouched");
  check(save63::write_slot(&panel, overwrite, true).empty() &&
            panel.slots.front().payload == "hero=2",
        "confirmed overwrite stored in memory");

  // Tampered payload is named, never restored over a
  // good slot.
  save63::Slot tampered = panel.slots.front();
  tampered.payload = "hero=999";
  save63::SavePanel fresh;
  check(contains(save63::restore_slot(&fresh, tampered, true),
                 "SaveChecksumMismatch") &&
            fresh.slots.empty(),
        "tampered restore refused, target untouched");
  panel.slots.front().payload = "hero=999";
  stats = frame([&] {
    result = p85::draw_save_slots(title.c_str(), &state,
                                  &panel);
  });
  check(contains(result.selected_verify_error,
                 "SaveChecksumMismatch") &&
            contains(result.selected_load_error,
                     "SaveChecksumMismatch"),
        "tampered slot drawn as checksum mismatch");
  panel.slots.front().payload = "hero=2";

  // Older schema slot needs the recorded migration
  // chain before a load plan exists.
  save63::Slot old_slot;
  old_slot.id = "old_slot";
  old_slot.name = "Old";
  old_slot.version = 1;
  old_slot.payload = "legacy=1";
  check(save63::write_slot(&panel, old_slot, false).empty(),
        "older schema slot stored");
  check(contains(save63::plan_load(panel, "old_slot").error,
                 "SaveMigrationStepMissing"),
        "load plan names the missing migration step");
  check(save63::register_migration_step(&panel, 1).empty(),
        "migration step 1 recorded");
  check(contains(save63::register_migration_step(&panel, 1),
                 "SaveMigrationStepDuplicate"),
        "duplicate migration step refused by name");
  check(save63::register_migration_step(&panel, 2).empty(),
        "migration step 2 recorded");
  const save63::LoadPlan plan =
      save63::plan_load(panel, "old_slot");
  check(plan.ok() && plan.migration.steps.size() == 2,
        "complete chain yields a load plan");
  state.selected_slot = "old_slot";
  stats = frame([&] {
    result = p85::draw_save_slots(title.c_str(), &state,
                                  &panel);
  });
  check(result.slot_rows == 2 && result.migration_rows == 2 &&
            result.selected_load_error.empty(),
        "slot and migration rows drawn");

  check(contains(save63::flush_to_disk(panel),
                 "SaveFileIoRefused") &&
            contains(save63::flush_to_disk(panel),
                     "NOT_VERIFIED"),
        "flushing to disk refused by name");
  check(contains(p85::refuse_load_save_slot(panel, "old_slot"),
                 "SaveLoadExecutionRefused"),
        "loading into the game refused by name");
  check(contains(p85::author_save_slot(nullptr, &panel),
                 "Panels85NullRefused"),
        "null save state refused by name");
}

void test_plugin(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "plugin");
  p85::PluginState state;
  p85::PluginDocument document;
  p85::PluginResult result;
  p85::FrameStats stats = frame([&] {
    result = p85::draw_plugin_manifests(title.c_str(), &state,
                                        &document);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "plugin manifests submits vertices/draw commands");
  check(result.plugin_rows == 0 &&
            result.load_order_rows == 0 &&
            result.load_order_error.empty() &&
            p85::plugin_document_error(document).empty(),
        "empty catalog drawn, load order empty");
  check(!result.loaded && !result.executed,
        "plugin caliber flags false");

  check(p85::author_plugin(&state, &document).empty(),
        "first manifest authored");
  check(p85::author_plugin(&state, &document).empty(),
        "second manifest authored");
  const std::string first_id = document.ids.front();
  const std::string second_id = document.ids.back();
  plugin58::Manifest dependent =
      *document.catalog.find(second_id);
  dependent.dependencies.push_back({first_id, "0.1.0"});
  check(p85::update_plugin_in_document(&document, dependent)
            .empty(),
        "dependency recorded");
  state.selected_plugin = second_id;
  stats = frame([&] {
    result = p85::draw_plugin_manifests(title.c_str(), &state,
                                        &document);
  });
  check(result.plugin_rows == 2 &&
            result.permission_rows == 10 &&
            result.dependency_rows == 1 &&
            result.load_order_rows == 2 &&
            result.load_order_error.empty(),
        "manifest/permission/dependency/order rows drawn");
  const plugin58::LoadOrderResult order =
      document.catalog.resolve_load_order();
  check(order.ok() && order.order.size() == 2 &&
            order.order.front() == first_id &&
            order.order.back() == second_id,
        "dependencies load before dependents");

  const std::size_t revision_before =
      static_cast<std::size_t>(document.catalog.revision());
  plugin58::Manifest denied =
      *document.catalog.find(second_id);
  denied.permissions.push_back(
      plugin58::Permission::ProcessExec);
  check(contains(
            p85::update_plugin_in_document(&document, denied),
            "PluginPermissionDenied") &&
            document.catalog.find(second_id)
                    ->permissions.size() == 1 &&
            static_cast<std::size_t>(
                document.catalog.revision()) ==
                revision_before,
        "denied permission refused, doc untouched");
  plugin58::Manifest bad_version =
      *document.catalog.find(second_id);
  bad_version.version = "not-a-version";
  check(contains(p85::update_plugin_in_document(
                     &document, bad_version),
                 "PluginVersionInvalid") &&
            document.catalog.find(second_id)->version ==
                "0.1.0",
        "bad version refused, doc untouched");
  check(contains(p85::add_plugin_to_document(
                     &document,
                     *document.catalog.find(first_id)),
                 "PluginIdDuplicate") &&
            document.ids.size() == 2,
        "duplicate manifest refused, index untouched");

  plugin58::Manifest cyclic =
      *document.catalog.find(first_id);
  cyclic.dependencies.push_back({second_id, "0.1.0"});
  check(p85::update_plugin_in_document(&document, cyclic)
            .empty(),
        "cyclic dependency recorded as data");
  stats = frame([&] {
    result = p85::draw_plugin_manifests(title.c_str(), &state,
                                        &document);
  });
  check(contains(result.load_order_error,
                 "PluginDependencyCycle") &&
            result.load_order_rows == 0,
        "dependency cycle named in the window");
  check(p85::remove_plugin_from_document(&document, first_id)
            .empty(),
        "manifest removed");
  stats = frame([&] {
    result = p85::draw_plugin_manifests(title.c_str(), &state,
                                        &document);
  });
  check(result.plugin_rows == 1 &&
            contains(result.load_order_error,
                     "PluginDependencyMissing") &&
            p85::plugin_document_error(document).empty(),
        "missing dependency named after removal");
  check(contains(p85::remove_plugin_from_document(
                     &document, first_id),
                 "PluginUnknown"),
        "removing unknown plugin refused by name");
  check(contains(p85::refuse_load_plugin(document, second_id),
                 "PluginLoadExecutionRefused") &&
            contains(p85::refuse_load_plugin(document,
                                             second_id),
                     "NOT_VERIFIED"),
        "loading plugin code refused by name");
  check(contains(p85::author_plugin(nullptr, &document),
                 "Panels85NullRefused"),
        "null plugin state refused by name");
}

void test_all_panels_one_frame(
    const reg::PanelRegistry& registry) {
  p85::CjkFontState cjk_state;
  p85::LocalizationState loc_state;
  l10n62::LocPanel loc_panel;
  (void)p85::author_locale(&loc_panel, "en");
  (void)p85::author_loc_entry(&loc_panel, "en", "menu.start",
                              "Start");
  p85::BuildState build_state;
  build61::BuildPanel build_panel;
  (void)p85::author_build_profile(&build_state, &build_panel);
  (void)p85::author_bake_entry(&build_state, &build_panel);
  (void)build61::set_active_profile(
      &build_panel, build_panel.profiles.front().id);
  p85::NetworkState network_state;
  network63::NetworkPanel network_panel;
  (void)p85::author_replication_entry(&network_state,
                                      &network_panel);
  p85::SceneDocState scene_state;
  scenedoc59::SceneDocument scene_doc;
  (void)p85::set_scene_doc_name(&scene_doc, "Level One");
  (void)p85::author_scene_entity(&scene_state, &scene_doc);
  p85::SaveState save_state;
  std::snprintf(save_state.payload_input,
                sizeof(save_state.payload_input), "hero=1");
  save63::SavePanel save_panel;
  (void)p85::author_save_slot(&save_state, &save_panel);
  p85::PluginState plugin_state;
  p85::PluginDocument plugin_document;
  (void)p85::author_plugin(&plugin_state, &plugin_document);

  p85::CjkFontResult cjk_result;
  p85::LocalizationResult loc_result;
  p85::BuildResult build_result;
  p85::NetworkResult network_result;
  p85::SceneDocResult scene_result;
  p85::SaveResult save_result;
  p85::PluginResult plugin_result;
  const p85::FrameStats stats = frame([&] {
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    cjk_result = p85::draw_cjk_font_gap_plan(
        title_of(registry, "cjk_font").c_str(), &cjk_state);
    ImGui::SetNextWindowPos(ImVec2(490.0f, 10.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    loc_result = p85::draw_localization(
        title_of(registry, "localization").c_str(), &loc_state,
        &loc_panel);
    build_result = p85::draw_build_packaging(
        title_of(registry, "build").c_str(), &build_state,
        &build_panel);
    network_result = p85::draw_network_session(
        title_of(registry, "network").c_str(), &network_state,
        &network_panel);
    ImGui::SetNextWindowPos(ImVec2(10.0f, 410.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    scene_result = p85::draw_scene_document(
        title_of(registry, "scene_doc").c_str(), &scene_state,
        &scene_doc);
    ImGui::SetNextWindowPos(ImVec2(490.0f, 410.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    save_result = p85::draw_save_slots(
        title_of(registry, "save").c_str(), &save_state,
        &save_panel);
    plugin_result = p85::draw_plugin_manifests(
        title_of(registry, "plugin").c_str(), &plugin_state,
        &plugin_document);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0 &&
            stats.draw_lists > 0,
        "all seven panels submit one real frame");
  check(cjk_result.draw.visible && loc_result.draw.visible &&
            build_result.draw.visible &&
            network_result.draw.visible &&
            scene_result.draw.visible &&
            save_result.draw.visible &&
            plugin_result.draw.visible,
        "all seven windows visible in one frame");
  check(cjk_result.range_rows == 8 &&
            loc_result.entry_rows == 1 &&
            build_result.plan_steps == 5 &&
            network_result.entry_rows == 1 &&
            scene_result.entity_rows == 1 &&
            scene_result.roundtrip_ok &&
            save_result.slot_rows == 1 &&
            plugin_result.plugin_rows == 1,
        "all seven panels draw real rows together");
  check(!cjk_result.bundled && !cjk_result.merged &&
            !loc_result.exported && !loc_result.applied &&
            !build_result.built && !build_result.packaged &&
            !network_result.transport_attached &&
            !network_result.socket_opened &&
            !scene_result.written && !scene_result.uploaded &&
            !save_result.written_to_disk &&
            !save_result.loaded && !plugin_result.loaded &&
            !plugin_result.executed,
        "caliber flags stay false after drawing");
}

}  // namespace

int main() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  test_registry_counts();

  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(1280.0f, 800.0f);
  unsigned char* pixels = nullptr;
  int tex_w = 0;
  int tex_h = 0;
  io.Fonts->GetTexDataAsAlpha8(&pixels, &tex_w, &tex_h);
  check(pixels != nullptr && tex_w > 0 && tex_h > 0,
        "headless font atlas built");
  test_cjk_font(registry);
  test_localization(registry);
  test_build(registry);
  test_network(registry);
  test_scene_doc(registry);
  test_save(registry);
  test_plugin(registry);
  test_all_panels_one_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor85 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
