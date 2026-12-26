// Eighty-third cut B group: editor step 32 eighth
// batch of real ImGui panel rendering
// (editor_panels83) -- Hot Update Packages, Mod
// Manifests, ADNL Character, Character Assets (VRM),
// Behaviour Tree and UI Editor drawn from their data
// layers (hotreload71, mod71, adnl72, character72,
// behaviortree72, ui62) in a headless ImGui context:
// each panel submits real vertices/draw commands for
// real rows, edits through the data APIs change what
// is drawn, refusals are named and leave documents
// untouched, empty/draft documents draw their named
// empty states, and the stub count drops from 25 to
// 19 (implemented 40 -> 46 of 65; none of the six was
// already implemented, checked against every earlier
// batch; registry id behaviour_tree keeps the British
// spelling). Honest caliber kept: hot update
// applied=false, mod loaded=false, ADNL
// connected=false checkpoint_public=false
// memory_public=false personalized_training=false
// with provenance never relabelled, character
// imported=false files_public=false with the public
// location field always refused and a private
// likeness never public, behaviour tree
// executed=false, UI editor applied=false. A3 stays
// unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering and real clicks NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor83.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf83/t83editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels83.h"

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
bool near(double a, double b) {
  return std::fabs(a - b) < 1e-4;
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
namespace hot71 = wf::editor::hotreload71;
namespace mod71 = wf::editor::mod71;
namespace adnl72 = wf::editor::adnl72;
namespace char72 = wf::editor::character72;
namespace bt72 = wf::editor::behaviortree72;
namespace ui62 = wf::editor::ui62;

template <typename Draw>
p83::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p83::collect_frame_stats();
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
  check(!p83::kRealWindowVerified,
        "panels83 caliber flag false");
  check(!p83::kA3OnlineAuthorized && !p83::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p83::kRenderedCount == 6,
        "six newly rendered stub panels");
  check(p76::kImplementedTotal == 10 &&
            p77::kImplementedTotal == 15 &&
            p78::kImplementedTotal == 20 &&
            p79::kImplementedTotal == 25 &&
            p80::kImplementedTotal == 30 &&
            p81::kImplementedTotal == 34 &&
            p82::kImplementedTotal == 40,
        "earlier batch totals unchanged");
  check(p83::kImplementedTotal == 46,
        "implemented total 40+6=46");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p83::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p83::stub_remaining_count(registry) == 19,
        "stub remaining 65-46=19");
  check(p82::stub_remaining_count(registry) == 25,
        "panels82 stub count still 25 on its own caliber");
  const char* expected_ids[6] = {"hot_reload", "mod",
                                 "adnl", "character_asset",
                                 "behaviour_tree",
                                 "ui_editor"};
  const char* expected_names[6] = {
      "Hot Update Packages", "Mod Manifests",
      "ADNL Character", "Character Assets (VRM)",
      "Behaviour Tree", "UI Editor"};
  for (int i = 0; i < 6; ++i) {
    check(std::strcmp(p83::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p83::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p83::is_rendered83(expected_ids[i]),
          "rendered id recognised");
    check(!p82::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p83::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  check(reg::find_panel(registry, "behavior_tree") ==
            nullptr,
        "registry id is behaviour_tree, not behavior_tree");
  check(!p83::is_rendered83("profiler") &&
            !p83::is_rendered_any("profiler"),
        "profiler still a stub");
  check(p83::is_rendered_any("outliner_drag") &&
            p83::is_rendered_any("script_vm") &&
            p83::is_rendered_any("telemetry") &&
            p83::is_rendered_any("hot_reload") &&
            p83::is_rendered_any("ui_editor"),
        "rendered-any spans all batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p83::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the six");
  check(p83::stub_panels83(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p83::RenderedPanel& panel :
       p83::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::set_visible(registry, &visibility, "profiler",
                         true)
            .empty(),
        "open profiler stub");
  check(win::visible_count(visibility) == 12,
        "visible 5+6+1=12");
  check(p82::stub_panels82(registry, visibility).size() == 7,
        "panels82 stub set counts six plus profiler");
  check(p83::stub_panels83(registry, visibility).size() == 1,
        "panels83 stub set drops to profiler only");
  check(p83::stub_panels83(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p83::rendered_visible(registry, visibility).size() ==
            6,
        "six rendered panels visible");
  const std::string description =
      p83::describe_panels83(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=46") &&
            contains(description, "rendered83=6") &&
            contains(description, "stubs_remaining=19") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "rendered_shown=6") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 12 &&
            shown.shown == 12,
        "shown equals visible");
}

hot71::HotReloadPanel sample_hot() {
  hot71::HotReloadPanel panel =
      p83::empty_hot_reload_document();
  int next_id = 1;
  check(p83::author_hot_reload_scaffold(&panel, &next_id)
            .empty(),
        "author hot update scaffold");
  hot71::DeltaEntry added;
  added.path = "content/levels/authored_level.bin";
  added.action = hot71::DeltaAction::Add;
  added.size_bytes = 2048;
  added.checksum = 0x123456789abcdef0ull;
  check(hot71::add_delta(&panel, added).empty(),
        "add add-delta");
  hot71::DeltaEntry stale;
  stale.path = "content/levels/stale_level.bin";
  stale.action = hot71::DeltaAction::Delete;
  check(hot71::add_delta(&panel, stale).empty(),
        "add delete-delta");
  return panel;
}

void test_hot_reload(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "hot_reload");
  hot71::HotReloadPanel panel = sample_hot();
  p83::HotReloadState state;
  state.selected_delta = panel.deltas.front().path;
  p83::HotReloadResult result;
  const p83::FrameStats stats = frame([&] {
    result =
        p83::draw_hot_update(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "hot update window visible");
  check(result.deltas_shown == 3 && result.adds_shown == 1 &&
            result.modifies_shown == 1 &&
            result.deletes_shown == 1 &&
            result.bars_shown == 3 &&
            result.draw.rows_shown == 3,
        "delta rows by action with bars");
  check(result.signature_present_shown && !result.applied,
        "signature reference present, applied=false");
  check(result.validation_error.empty(),
        "hot update validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "hot update submits geometry");
  const hot71::HotReloadReport report =
      hot71::report_hotreload(panel);
  check(report.ok() && report.add_count == 1 &&
            report.modify_count == 1 &&
            report.delete_count == 1 &&
            report.total_bytes == 3072 &&
            report.signature_present && !report.applied,
        "hot update report from data layer");

  check(hot71::set_versions(&panel, panel.current_version,
                            hot71::SemVer{1, 6, 0, ""},
                            hot71::Channel::Stable)
            .empty() &&
            hot71::semver_text(panel.target_version) == "1.6.0",
        "valid version edit applies");
  const hot71::HotReloadPanel before = panel;
  check(contains(hot71::set_versions(
                     &panel, panel.current_version,
                     panel.current_version,
                     hot71::Channel::Stable),
                 "HotReloadTargetNotAhead") &&
            panel == before,
        "target not ahead refused by name, intact");
  check(contains(hot71::set_versions(
                     &panel, panel.current_version,
                     hot71::SemVer{1, 7, 0, "beta.1"},
                     hot71::Channel::Stable),
                 "HotReloadPrereleaseOnStableChannel") &&
            panel == before,
        "prerelease on stable refused by name, intact");
  check(contains(hot71::set_apply_policy(
                     &panel, hot71::PackageKind::Code,
                     hot71::ApplyWindow::OnEditorIdle, false),
                 "HotReloadCodePackageWithoutRestart") &&
            panel == before,
        "code package without restart refused by name");
  check(contains(hot71::add_delta(&panel, panel.deltas[0]),
                 "HotReloadDeltaPathDuplicate") &&
            panel == before,
        "duplicate delta refused by name, intact");
  hot71::SignatureSpec unsigned_spec;
  check(contains(hot71::set_signature(&panel, unsigned_spec),
                 "HotReloadSignatureMissing") &&
            panel == before,
        "missing signature refused by name, intact");
  int scaffold_next = 9;
  check(contains(p83::author_hot_reload_scaffold(
                     &panel, &scaffold_next),
                 "HotReloadScaffoldRefused") &&
            panel == before,
        "scaffold over a manifest refused by name");
  check(contains(hot71::apply_update(panel),
                 "HotReloadApplyRefused") &&
            contains(hot71::apply_update(panel),
                     "applied=false"),
        "apply_update refused by name");
  check(contains(hot71::rollback_now(panel),
                 "HotReloadRollbackRefused") &&
            contains(hot71::rollback_now(panel),
                     "applied=false"),
        "rollback_now refused by name");
  frame([&] {
    result =
        p83::draw_hot_update(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  hot71::HotReloadPanel empty =
      p83::empty_hot_reload_document();
  check(contains(hot71::validate_panel(empty),
                 "HotReloadEmptyManifest"),
        "empty hot update named empty state");
  check(empty.deltas.empty() &&
            empty.signature.algorithm.empty() && !empty.applied,
        "empty document invents no manifest or signature");
  const p83::FrameStats empty_stats = frame([&] {
    result =
        p83::draw_hot_update(title.c_str(), &state, &empty);
  });
  check(result.deltas_shown == 0 &&
            !result.signature_present_shown &&
            contains(result.validation_error,
                     "HotReloadEmptyManifest") &&
            empty_stats.vertices > 100,
        "empty hot update draws named empty state");
  p83::HotReloadResult null_result =
      p83::draw_hot_update(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "hot update null state refused by name");
}

void test_mod(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "mod");
  mod71::ModPanel panel = mod71::default_panel();
  p83::ModState state;
  state.selected_mod = "weather_pack";
  p83::ModResult result;
  const p83::FrameStats stats = frame([&] {
    result = p83::draw_mod_manifests(title.c_str(), &state,
                                     &panel);
  });
  check(result.draw.visible && result.draw.open,
        "mod window visible");
  check(result.mods_shown == 2 && result.enabled_shown == 2 &&
            result.dependencies_shown == 1 &&
            result.grants_shown == 1 &&
            result.draw.rows_shown == 4,
        "mod, dependency and grant rows");
  check(result.load_order_shown == 2 &&
            result.allowed_shown == 1 &&
            result.denied_shown == 2 && !result.loaded,
        "load order, deny-by-default counts, loaded=false");
  check(result.validation_error.empty(),
        "mod validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "mod submits geometry");
  const mod71::ModReport report = mod71::report_mods(panel);
  check(report.ok() && report.mod_count == 2 &&
            report.enabled_count == 2 &&
            report.load_order.size() == 2 &&
            report.load_order[0] == "core_lib" &&
            report.load_order[1] == "weather_pack" &&
            report.allowed_permission_count == 1 &&
            report.denied_permission_count == 2 &&
            !report.loaded,
        "mod report and deterministic load order");

  check(mod71::set_mod_enabled(&panel, "weather_pack", false)
                .empty() &&
            mod71::load_order(panel).size() == 1,
        "valid disable edit applies");
  check(mod71::set_mod_enabled(&panel, "weather_pack", true)
            .empty(),
        "re-enable applies");
  const mod71::ModPanel before = panel;
  check(contains(mod71::set_mod_enabled(&panel, "core_lib",
                                        false),
                 "ModDependencyDisabled") &&
            panel == before,
        "disabling a required dependency refused by name");
  check(contains(mod71::add_mod(&panel, panel.mods[0]),
                 "ModIdDuplicate") &&
            panel == before,
        "duplicate mod refused by name, intact");
  mod71::PermissionGrant unrequested;
  unrequested.mod_id = "core_lib";
  unrequested.permission = mod71::Permission::Network;
  unrequested.decision = mod71::PermissionDecision::Allow;
  unrequested.justification = "authored justification";
  check(contains(mod71::set_permission_grant(&panel,
                                             unrequested),
                 "ModPermissionGrantNotRequested") &&
            panel == before,
        "grant not requested refused by name, intact");
  check(contains(mod71::set_engine_version(
                     &panel, mod71::SemVer{3, 0, 0, ""}),
                 "ModEngineVersionIncompatible") &&
            panel == before,
        "incompatible engine version refused by name");
  check(contains(mod71::load_mods(panel), "ModLoadRefused") &&
            contains(mod71::load_mods(panel), "loaded=false"),
        "load_mods refused by name");

  mod71::ModManifest network_mod;
  network_mod.mod_id = "network_mod";
  network_mod.display_name = "network_mod";
  network_mod.version = mod71::SemVer{0, 1, 0, ""};
  network_mod.engine_min = mod71::SemVer{1, 0, 0, ""};
  network_mod.requested_permissions = {
      mod71::Permission::Network};
  network_mod.entry_point = "scripts/network_mod.aicl";
  check(mod71::add_mod(&panel, network_mod).empty(),
        "add network-requesting mod");
  const mod71::ModPanel with_network = panel;
  mod71::PermissionGrant high_risk;
  high_risk.mod_id = "network_mod";
  high_risk.permission = mod71::Permission::Network;
  high_risk.decision = mod71::PermissionDecision::Allow;
  check(contains(mod71::set_permission_grant(&panel, high_risk),
                 "ModHighRiskGrantWithoutJustification") &&
            panel == with_network,
        "high-risk grant without justification refused");
  high_risk.justification = "authored justification";
  check(mod71::set_permission_grant(&panel, high_risk)
                .empty() &&
            mod71::effective_permission(
                panel, "network_mod",
                mod71::Permission::Network) ==
                mod71::PermissionDecision::Allow,
        "high-risk grant with justification applies");
  frame([&] {
    result = p83::draw_mod_manifests(title.c_str(), &state,
                                     &panel);
  });
  check(result.mods_shown == 3 && result.grants_shown == 2,
        "rows grow after valid edits");

  mod71::ModPanel empty;
  check(mod71::validate_panel(empty).empty() && !empty.loaded,
        "empty mod panel validates, loaded=false");
  const p83::FrameStats empty_stats = frame([&] {
    result = p83::draw_mod_manifests(title.c_str(), &state,
                                     &empty);
  });
  check(result.mods_shown == 0 &&
            result.load_order_shown == 0 &&
            empty_stats.vertices > 100,
        "empty mod draws named empty state");
  p83::ModResult null_result =
      p83::draw_mod_manifests(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "mod null state refused by name");
}

adnl72::AdnlPanel sample_adnl() {
  adnl72::AdnlPanel panel;
  const auto add = [&](const char* id,
                       adnl72::EntryCategory category,
                       std::int64_t at, const char* label) {
    adnl72::PanelEntry entry;
    entry.entry_id = id;
    entry.category = category;
    entry.timestamp_ms = at;
    entry.label = label;
    entry.confidence = 0.75f;
    entry.payload_bytes = 128;
    check(adnl72::add_entry(&panel, entry).empty(),
          "add adnl entry");
  };
  add("entry_1", adnl72::EntryCategory::Perception, 1000,
      "authored_perception");
  add("entry_2", adnl72::EntryCategory::Action, 2000,
      "authored_action");
  add("entry_3", adnl72::EntryCategory::Memory, 3000,
      "authored_memory");
  return panel;
}

void test_adnl(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "adnl");
  adnl72::AdnlPanel panel = sample_adnl();
  p83::AdnlState state;
  state.selected_entry = "entry_1";
  p83::AdnlResult result;
  const p83::FrameStats stats = frame([&] {
    result =
        p83::draw_adnl_character(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "adnl window visible");
  check(result.entries_shown == 3 &&
            result.perception_shown == 1 &&
            result.action_shown == 1 &&
            result.memory_shown == 1 &&
            result.bars_shown == 3 &&
            result.draw.rows_shown == 3,
        "entry rows by category with confidence bars");
  check(!result.connected && !result.checkpoint_public &&
            !result.memory_public &&
            !result.personalized_training,
        "adnl red-line caliber flags false");
  check(result.validation_error.empty() &&
            result.query_error.empty(),
        "adnl validation and private query clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "adnl submits geometry");
  const adnl72::AdnlReport report = adnl72::report_panel(panel);
  check(report.ok() && report.entry_count == 3 &&
            report.memory_count == 1 && !report.connected &&
            report.provenance == adnl72::Provenance::Mock,
        "adnl report keeps mock provenance");

  state.viewer_index = 1;  // local_operator
  frame([&] {
    result =
        p83::draw_adnl_character(title.c_str(), &state, &panel);
  });
  check(result.entries_shown == 2 && result.memory_shown == 0 &&
            result.memory_redacted_shown == 1,
        "local operator sees memory redacted, counted only");
  state.viewer_index = 3;  // public
  frame([&] {
    result =
        p83::draw_adnl_character(title.c_str(), &state, &panel);
  });
  check(result.entries_shown == 0 &&
            contains(result.query_error,
                     "AdnlMemoryQueryRefused"),
        "public memory query refused by name");
  state.viewer_index = 0;

  const adnl72::AdnlPanel before = panel;
  adnl72::PanelEntry public_memory;
  public_memory.entry_id = "entry_4";
  public_memory.category = adnl72::EntryCategory::Memory;
  public_memory.timestamp_ms = 4000;
  public_memory.label = "authored_memory";
  public_memory.visibility = adnl72::ViewerScope::Public;
  check(contains(adnl72::add_entry(&panel, public_memory),
                 "AdnlMemoryVisibilityRefused") &&
            panel == before,
        "public memory entry refused by name, intact");
  adnl72::PanelEntry relabelled;
  relabelled.entry_id = "entry_5";
  relabelled.timestamp_ms = 4000;
  relabelled.label = "authored_perception";
  relabelled.provenance = adnl72::Provenance::RealBrain;
  check(contains(adnl72::add_entry(&panel, relabelled),
                 "AdnlEntryProvenanceMismatch") &&
            panel == before,
        "mock panel cannot carry real_brain entry");
  adnl72::PanelEntry with_content = relabelled;
  with_content.provenance = adnl72::Provenance::Mock;
  with_content.content_included = true;
  check(contains(adnl72::add_entry(&panel, with_content),
                 "AdnlEntryContentRefused") &&
            panel == before,
        "entry content refused by name, intact");
  check(contains(adnl72::set_provenance(
                     &panel, adnl72::Provenance::RealBrain),
                 "AdnlProvenanceRelabelRefused") &&
            panel == before,
        "provenance relabel refused by name, intact");
  adnl72::EntryFilter nothing;
  nothing.show_perception = false;
  nothing.show_action = false;
  nothing.show_memory = false;
  check(contains(adnl72::set_filter(&panel, nothing),
                 "AdnlFilterShowsNothing") &&
            panel == before,
        "filter showing nothing refused by name");
  check(contains(adnl72::connect_to_brain(panel),
                 "AdnlConnectRefused") &&
            contains(adnl72::connect_to_brain(panel),
                     "connected=false"),
        "connect refused by name");
  check(contains(adnl72::export_data(
                     panel, adnl72::ExportPayload::Checkpoint,
                     adnl72::ViewerScope::Public),
                 "AdnlCheckpointMemoryNeverPublic"),
        "checkpoint public export red-line refusal");
  check(contains(adnl72::export_data(
                     panel, adnl72::ExportPayload::Memory,
                     adnl72::ViewerScope::Research),
                 "AdnlCheckpointMemoryNeverPublic"),
        "memory research export red-line refusal");
  check(contains(adnl72::export_data(
                     panel,
                     adnl72::ExportPayload::PerceptionSummary,
                     adnl72::ViewerScope::LocalOperator),
                 "AdnlExportRefused") &&
            contains(adnl72::export_data(
                         panel,
                         adnl72::ExportPayload::
                             PerceptionSummary,
                         adnl72::ViewerScope::LocalOperator),
                     "exported=false"),
        "summary export refused by name, exported=false");
  check(contains(adnl72::request_personalized_training(panel),
                 "AdnlPersonalizedTrainingRefused") &&
            contains(adnl72::request_personalized_training(panel),
                     "trained=false"),
        "personalized training always refused by name");
  frame([&] {
    result =
        p83::draw_adnl_character(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  adnl72::AdnlPanel empty;
  check(adnl72::validate_panel(empty).empty() &&
            !empty.connected && empty.entries.empty(),
        "empty adnl validates, connected=false");
  const p83::FrameStats empty_stats = frame([&] {
    result =
        p83::draw_adnl_character(title.c_str(), &state, &empty);
  });
  check(result.entries_shown == 0 &&
            empty_stats.vertices > 100,
        "empty adnl draws named empty state");
  p83::AdnlResult null_result =
      p83::draw_adnl_character(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "adnl null state refused by name");
}

char72::CharacterPanel sample_character() {
  char72::CharacterPanel panel;
  char72::CharacterAsset lead;
  lead.asset_id = "character_lead";
  lead.profile.display_name_id = "lead_character";
  lead.profile.role_id = "protagonist";
  lead.terms.license = char72::AssetLicense::PrivateOnly;
  lead.terms.author_id = "local_author";
  lead.private_likeness = true;
  check(char72::add_asset(&panel, lead).empty(),
        "add private likeness asset");
  char72::CharacterAsset extra;
  extra.asset_id = "character_extra";
  extra.profile.display_name_id = "background_character";
  extra.profile.role_id = "background";
  extra.terms.license = char72::AssetLicense::CcBy;
  extra.terms.author_id = "asset_author";
  extra.terms.commercial_use = true;
  extra.terms.redistribution = true;
  extra.terms.modification = true;
  extra.terms.attribution_required = true;
  extra.terms.public_distribution = true;
  check(char72::add_asset(&panel, extra).empty(),
        "add cc_by asset");
  return panel;
}

void test_character_asset(
    const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "character_asset");
  char72::CharacterPanel panel = sample_character();
  p83::CharacterAssetState state;
  state.selected_asset = "character_lead";
  p83::CharacterAssetResult result;
  const p83::FrameStats stats = frame([&] {
    result = p83::draw_character_assets(title.c_str(), &state,
                                        &panel);
  });
  check(result.draw.visible && result.draw.open,
        "character asset window visible");
  check(result.assets_shown == 2 &&
            result.private_likeness_shown == 1 &&
            result.public_distribution_shown == 1 &&
            result.bars_shown == 4 &&
            result.draw.rows_shown == 2,
        "asset rows with polygon/bone bars");
  check(!result.imported && !result.files_public,
        "imported=false files_public=false caliber");
  check(result.validation_error.empty(),
        "character validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "character asset submits geometry");
  const char72::CharacterReport report =
      char72::report_panel(panel);
  check(report.ok() && report.asset_count == 2 &&
            report.private_likeness_count == 1 &&
            report.public_distribution_count == 1 &&
            !report.imported && !report.files_public,
        "character report from data layer");
  for (const char72::CharacterAsset& asset : panel.assets)
    check(asset.profile.location_id.empty() &&
              !asset.imported && !asset.file_public,
          "no location, not imported, file not public");

  char72::PublicProfile renamed =
      panel.find_asset("character_lead")->profile;
  renamed.role_id = "authored_role";
  check(char72::set_profile(&panel, "character_lead", renamed)
            .empty(),
        "valid profile edit applies");
  const char72::CharacterPanel before = panel;
  char72::PublicProfile located = renamed;
  located.location_id = "submitted_location_value";
  const std::string location_error = char72::set_profile(
      &panel, "character_lead", located);
  check(contains(location_error,
                 "CharacterPublicLocationRefused") &&
            !contains(location_error,
                      "submitted_location_value") &&
            panel == before,
        "public location refused, never echoed or stored");
  char72::LicenseTerms public_terms =
      panel.find_asset("character_lead")->terms;
  public_terms.license = char72::AssetLicense::CcBy;
  public_terms.attribution_required = true;
  public_terms.redistribution = true;
  public_terms.public_distribution = true;
  check(contains(char72::set_terms(&panel, "character_lead",
                                   public_terms),
                 "CharacterPrivateLikenessPublicRefused") &&
            panel == before,
        "private likeness public terms refused by name");
  char72::LicenseTerms unknown_terms =
      panel.find_asset("character_extra")->terms;
  unknown_terms.license = char72::AssetLicense::Unknown;
  check(contains(char72::set_terms(&panel, "character_extra",
                                   unknown_terms),
                 "CharacterLicenseUnknownRefused") &&
            panel == before,
        "unknown licence refused by name, intact");
  check(contains(char72::add_asset(&panel, panel.assets[0]),
                 "CharacterAssetIdDuplicate") &&
            panel == before,
        "duplicate asset refused by name, intact");
  check(contains(char72::import_vrm(
                     panel, *panel.find_asset("character_lead")),
                 "CharacterImportRefused") &&
            contains(char72::import_vrm(
                         panel,
                         *panel.find_asset("character_lead")),
                     "imported=false"),
        "import_vrm refused by name");
  check(contains(char72::export_public_file(panel,
                                            "character_lead"),
                 "CharacterPrivateLikenessFileNeverPublic"),
        "private likeness file never public");
  check(contains(char72::export_public_file(panel,
                                            "character_extra"),
                 "CharacterExportRefused") &&
            contains(char72::export_public_file(
                         panel, "character_extra"),
                     "exported=false"),
        "public export refused by name, exported=false");
  frame([&] {
    result = p83::draw_character_assets(title.c_str(), &state,
                                        &panel);
  });
  check(result.draw.rows_shown == 2,
        "rows unchanged after refusals");

  char72::CharacterPanel empty;
  check(char72::validate_panel(empty).empty() &&
            !empty.imported && !empty.files_public,
        "empty character panel validates");
  const p83::FrameStats empty_stats = frame([&] {
    result = p83::draw_character_assets(title.c_str(), &state,
                                        &empty);
  });
  check(result.assets_shown == 0 &&
            empty_stats.vertices > 100,
        "empty character draws named empty state");
  p83::CharacterAssetResult null_result =
      p83::draw_character_assets(title.c_str(), nullptr,
                                 &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "character null state refused by name");
}

void test_behaviour_tree(
    const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "behaviour_tree");
  bt72::BehaviorTreePanel panel = bt72::default_panel();
  p83::BehaviourTreeState state;
  state.selected_node = "root_sel";
  p83::BehaviourTreeResult result;
  const p83::FrameStats stats = frame([&] {
    result = p83::draw_behaviour_tree(title.c_str(), &state,
                                      &panel);
  });
  check(result.draw.visible && result.draw.open,
        "behaviour tree window visible");
  check(result.nodes_shown == 8 &&
            result.selectors_shown == 1 &&
            result.sequences_shown == 2 &&
            result.decorators_shown == 1 &&
            result.leaves_shown == 4 &&
            result.blackboard_shown == 6 &&
            result.draw.rows_shown == 14,
        "node and blackboard rows by type");
  check(result.strict_valid_shown &&
            result.preorder_shown == 8 &&
            result.max_depth_shown == 4 && !result.executed,
        "strict preorder, depth, executed=false");
  check(result.validation_error.empty() &&
            result.shape_error.empty(),
        "behaviour tree validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "behaviour tree submits geometry");
  const bt72::BehaviorTreeReport report =
      bt72::report_panel(panel);
  check(report.ok() && report.node_count == 8 &&
            report.blackboard_key_count == 6 &&
            report.max_depth == 4 && !report.executed &&
            report.preorder.size() == 8 &&
            report.preorder[0] == "root_sel",
        "behaviour tree report from data layer");

  bt72::TreeNode draft_leaf;
  draft_leaf.node_id = "act_draft";
  draft_leaf.type = bt72::NodeType::Leaf;
  draft_leaf.leaf_kind = bt72::LeafKind::Action;
  draft_leaf.leaf_ref = "authored_act_draft";
  check(bt72::add_node(&panel, draft_leaf).empty() &&
            bt72::validate_graph_shape(panel).empty() &&
            contains(bt72::validate_panel(panel),
                     "BehaviorTreeNodeUnreachable"),
        "draft leaf allowed, strict unreachable named");
  check(bt72::remove_node(&panel, "act_draft").empty() &&
            bt72::validate_panel(panel).empty(),
        "draft leaf removal restores strict validity");
  const bt72::BehaviorTreePanel before = panel;
  check(contains(bt72::remove_node(&panel, "root_sel"),
                 "BehaviorTreeRemoveRootRefused") &&
            panel == before,
        "remove root refused by name, intact");
  check(contains(bt72::remove_node(&panel, "act_attack"),
                 "BehaviorTreeRemoveReferencedRefused") &&
            panel == before,
        "remove referenced node refused by name");
  check(contains(bt72::add_node(&panel, panel.nodes[0]),
                 "BehaviorTreeNodeIdDuplicate") &&
            panel == before,
        "duplicate node refused by name, intact");
  check(contains(bt72::set_node_children(
                     &panel, "seq_fallback",
                     {"root_sel", "act_patrol"}),
                 "BehaviorTreeCycleRefused") &&
            panel == before,
        "cycle refused by name at edit time, intact");
  check(contains(bt72::execute_tree(panel),
                 "BehaviorTreeExecuteRefused") &&
            contains(bt72::execute_tree(panel),
                     "executed=false"),
        "execute_tree refused by name");
  check(contains(bt72::tick_node(panel, "root_sel"),
                 "BehaviorTreeTickRefused") &&
            contains(bt72::tick_node(panel, "root_sel"),
                     "executed=false"),
        "tick_node refused by name");
  frame([&] {
    result = p83::draw_behaviour_tree(title.c_str(), &state,
                                      &panel);
  });
  check(result.draw.rows_shown == 14,
        "rows unchanged after refusals");

  bt72::BehaviorTreePanel empty;
  check(bt72::validate_graph_shape(empty).empty() &&
            contains(bt72::validate_panel(empty),
                     "BehaviorTreeEmpty") &&
            !empty.executed,
        "empty behaviour tree is a named draft state");
  const p83::FrameStats empty_stats = frame([&] {
    result = p83::draw_behaviour_tree(title.c_str(), &state,
                                      &empty);
  });
  check(result.nodes_shown == 0 &&
            result.blackboard_shown == 0 &&
            !result.strict_valid_shown &&
            contains(result.validation_error,
                     "BehaviorTreeEmpty") &&
            empty_stats.vertices > 100,
        "empty behaviour tree draws named empty state");
  p83::BehaviourTreeResult null_result =
      p83::draw_behaviour_tree(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "behaviour tree null state refused by name");
}

ui62::UiPanel sample_ui() {
  ui62::UiPanel panel;
  ui62::Widget box;
  box.id = "root_box";
  box.kind = ui62::WidgetKind::Box;
  box.offset_max_x = 400.0f;
  box.offset_max_y = 200.0f;
  check(ui62::add_widget(&panel, box).empty(), "add ui box");
  ui62::Widget text;
  text.id = "title_text";
  text.parent_id = "root_box";
  text.kind = ui62::WidgetKind::Text;
  text.text = "authored_title";
  text.offset_max_x = 200.0f;
  text.offset_max_y = 40.0f;
  check(ui62::add_widget(&panel, text).empty(), "add ui text");
  ui62::Widget button;
  button.id = "confirm_button";
  button.parent_id = "root_box";
  button.kind = ui62::WidgetKind::Button;
  button.text = "authored_confirm";
  button.offset_min_y = 60.0f;
  button.offset_max_x = 160.0f;
  button.offset_max_y = 110.0f;
  check(ui62::add_widget(&panel, button).empty(),
        "add ui button");
  return panel;
}

void test_ui_editor(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "ui_editor");
  ui62::UiPanel panel = sample_ui();
  p83::UiEditorState state;
  state.selected_widget = "title_text";
  p83::UiEditorResult result;
  const p83::FrameStats stats = frame([&] {
    result =
        p83::draw_ui_editor(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "ui editor window visible");
  check(result.widgets_shown == 3 && result.roots_shown == 1 &&
            result.containers_shown == 1 &&
            result.canvas_widgets_shown == 3 &&
            result.max_depth_shown == 2 &&
            result.draw.rows_shown == 3,
        "widget rows, roots, containers, canvas rects");
  check(!result.applied && near(result.ui_scale_shown, 1.0),
        "applied=false, design-size ui_scale 1");
  check(result.validation_error.empty() &&
            result.resolve_error.empty(),
        "ui validation and resolve clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "ui editor submits geometry");
  const ui62::ResolveAllResult resolved = ui62::resolve_all(
      panel, panel.canvas.design_w, panel.canvas.design_h);
  check(resolved.ok() && resolved.rects.size() == 3 &&
            resolved.find("root_box") != nullptr &&
            near(resolved.find("root_box")->w, 400.0) &&
            near(resolved.find("confirm_button")->y, 60.0),
        "resolved rects from data layer");
  const ui62::NodeExportResult exported =
      ui62::export_node_tree(panel, panel.canvas.design_w,
                             panel.canvas.design_h);
  check(exported.ok() && exported.root.children.size() == 1 &&
            exported.root.children[0].children.size() == 2,
        "export node tree preview shape");

  ui62::Widget renamed = *panel.find_widget("title_text");
  renamed.text = "authored_renamed";
  check(ui62::update_widget(&panel, renamed).empty() &&
            panel.find_widget("title_text")->text ==
                "authored_renamed",
        "valid widget text edit applies");
  const ui62::UiPanel before = panel;
  check(contains(ui62::add_widget(&panel, panel.widgets[0]),
                 "UiWidgetIdDuplicate") &&
            panel == before,
        "duplicate widget refused by name, intact");
  ui62::Widget under_leaf;
  under_leaf.id = "orphan_text";
  under_leaf.parent_id = "title_text";
  under_leaf.kind = ui62::WidgetKind::Text;
  under_leaf.text = "authored_orphan";
  check(contains(ui62::add_widget(&panel, under_leaf),
                 "UiWidgetParentNotContainer") &&
            panel == before,
        "child under leaf refused by name, intact");
  check(contains(ui62::remove_widget(&panel, "root_box"),
                 "UiWidgetHasChildren") &&
            panel == before,
        "remove widget with children refused by name");
  check(contains(ui62::move_widget(&panel, "root_box",
                                   "root_box", 0),
                 "UiWidgetMoveCycle") &&
            panel == before,
        "move cycle refused by name, intact");
  ui62::Canvas bad_canvas = panel.canvas;
  bad_canvas.match = 2.0f;
  check(contains(ui62::set_canvas(&panel, bad_canvas),
                 "UiCanvasMatchOutOfRange") &&
            panel == before,
        "canvas match out of range refused by name");
  check(contains(p83::refuse_apply_ui_editor(panel),
                 "UiEditorApplyRefused") &&
            contains(p83::refuse_apply_ui_editor(panel),
                     "applied=false"),
        "apply to runtime refused by name");
  frame([&] {
    result =
        p83::draw_ui_editor(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  ui62::UiPanel empty;
  check(ui62::validate_panel(empty).empty() &&
            empty.widgets.empty(),
        "empty ui panel validates");
  const p83::FrameStats empty_stats = frame([&] {
    result =
        p83::draw_ui_editor(title.c_str(), &state, &empty);
  });
  check(result.widgets_shown == 0 &&
            result.canvas_widgets_shown == 0 &&
            empty_stats.vertices > 100,
        "empty ui editor draws named empty state");
  p83::UiEditorResult null_result =
      p83::draw_ui_editor(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ui editor null state refused by name");
}

void test_all_panels_one_frame(
    const reg::PanelRegistry& registry) {
  hot71::HotReloadPanel hot_panel = sample_hot();
  mod71::ModPanel mod_panel = mod71::default_panel();
  adnl72::AdnlPanel adnl_panel = sample_adnl();
  char72::CharacterPanel character_panel =
      sample_character();
  bt72::BehaviorTreePanel tree_panel = bt72::default_panel();
  ui62::UiPanel ui_panel = sample_ui();
  p83::HotReloadState hot_state;
  p83::ModState mod_state;
  p83::AdnlState adnl_state;
  p83::CharacterAssetState character_state;
  p83::BehaviourTreeState tree_state;
  p83::UiEditorState ui_state;
  std::size_t total_rows = 0;
  const p83::FrameStats stats = frame([&] {
    total_rows +=
        p83::draw_hot_update(
            title_of(registry, "hot_reload").c_str(),
            &hot_state, &hot_panel)
            .draw.rows_shown;
    total_rows +=
        p83::draw_mod_manifests(
            title_of(registry, "mod").c_str(), &mod_state,
            &mod_panel)
            .draw.rows_shown;
    total_rows +=
        p83::draw_adnl_character(
            title_of(registry, "adnl").c_str(), &adnl_state,
            &adnl_panel)
            .draw.rows_shown;
    total_rows +=
        p83::draw_character_assets(
            title_of(registry, "character_asset").c_str(),
            &character_state, &character_panel)
            .draw.rows_shown;
    total_rows +=
        p83::draw_behaviour_tree(
            title_of(registry, "behaviour_tree").c_str(),
            &tree_state, &tree_panel)
            .draw.rows_shown;
    total_rows +=
        p83::draw_ui_editor(
            title_of(registry, "ui_editor").c_str(), &ui_state,
            &ui_panel)
            .draw.rows_shown;
  });
  check(total_rows == 3 + 4 + 3 + 2 + 14 + 3,
        "all six panels rows in one frame");
  check(stats.vertices > 2000 && stats.draw_commands >= 6,
        "all six panels submit geometry in one frame");
  check(!stats.window_open,
        "headless frame opens no real window");
  check(!hot_panel.applied && !mod_panel.loaded &&
            !adnl_panel.connected &&
            !adnl_panel.checkpoint_public &&
            !adnl_panel.memory_public &&
            !adnl_panel.personalized_training &&
            !character_panel.imported &&
            !character_panel.files_public &&
            !tree_panel.executed,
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
  test_hot_reload(registry);
  test_mod(registry);
  test_adnl(registry);
  test_character_asset(registry);
  test_behaviour_tree(registry);
  test_ui_editor(registry);
  test_all_panels_one_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor83 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
