// Eighty-fourth cut B group: editor step 33 ninth
// batch of real ImGui panel rendering
// (editor_panels84) -- AI Assistant, Navmesh Bake,
// Prefab, Editor Shell Layout, Panel Data Adapters,
// Layout Persistence and Menu Toolbar Actions (the
// first seven remaining stubs in registry sorted
// order) drawn from their data layers (ai62,
// navmesh63, prefab59, shell, editor_panels_data,
// layout53, actions54) in a headless ImGui context:
// each panel submits real vertices/draw commands for
// real rows, edits through the data APIs change what
// is drawn, refusals are named and leave documents
// untouched, empty documents draw their named empty
// states, and the stub count drops from 19 to 12
// (implemented 46 -> 53 of 65; none of the seven was
// already implemented, checked against every earlier
// batch). Honest caliber kept: AI executed=false
// a3_online_authorized=false, navmesh
// registered=false baked=false, prefab
// instantiated=false, shell applied=false, adapters
// executed=false, layout written=false loaded=false,
// actions executed=false. A3 stays unauthorized and
// no AiPolicy is widened. Shown-vs-visible assertion
// via window75. Own main, single TU. The VM has no
// DISPLAY: real-window GUI rendering and real clicks
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor84.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf84/t84editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels84.h"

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
namespace ai62 = wf::editor::ai62;
namespace nav63 = wf::editor::navmesh63;
namespace prefab59 = wf::editor::prefab59;
namespace shell = wf::editor::shell;
namespace panels = wf::editor::panels;
namespace layout53 = wf::editor::layout53;
namespace actions54 = wf::editor::actions54;

template <typename Draw>
p84::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p84::collect_frame_stats();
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
  check(!p84::kRealWindowVerified,
        "panels84 caliber flag false");
  check(!p84::kA3OnlineAuthorized && !p84::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p84::kRenderedCount == 7,
        "seven newly rendered stub panels");
  check(p76::kImplementedTotal == 10 &&
            p77::kImplementedTotal == 15 &&
            p78::kImplementedTotal == 20 &&
            p79::kImplementedTotal == 25 &&
            p80::kImplementedTotal == 30 &&
            p81::kImplementedTotal == 34 &&
            p82::kImplementedTotal == 40 &&
            p83::kImplementedTotal == 46,
        "earlier batch totals unchanged");
  check(p84::kImplementedTotal == 53,
        "implemented total 46+7=53");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p84::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p84::stub_remaining_count(registry) == 12,
        "stub remaining 65-53=12");
  check(p83::stub_remaining_count(registry) == 19,
        "panels83 stub count still 19 on its own caliber");
  const char* expected_ids[7] = {
      "ai_assist", "navmesh", "prefab", "shell",
      "panels_data", "layout_persist", "actions"};
  const char* expected_names[7] = {
      "AI Assistant", "Navmesh Bake", "Prefab",
      "Editor Shell Layout", "Panel Data Adapters",
      "Layout Persistence", "Menu Toolbar Actions"};
  for (int i = 0; i < 7; ++i) {
    check(std::strcmp(p84::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p84::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p84::is_rendered84(expected_ids[i]),
          "rendered id recognised");
    check(!p83::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p84::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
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
  const std::vector<reg::PanelEntry> stubs83 =
      p83::stub_panels83(registry, all_visible);
  check(stubs83.size() == 19, "19 stubs before this batch");
  for (int i = 0; i < 7; ++i)
    check(stubs83[static_cast<std::size_t>(i)].panel_id ==
              expected_ids[i],
          "batch is first seven stubs in sorted order");
  check(p84::stub_panels84(registry, all_visible).size() ==
            12,
        "12 stubs remain with everything visible");
  check(!p84::is_rendered84("profiler") &&
            !p84::is_rendered_any("profiler"),
        "profiler still a stub");
  check(p84::is_rendered_any("outliner_drag") &&
            p84::is_rendered_any("script_vm") &&
            p84::is_rendered_any("hot_reload") &&
            p84::is_rendered_any("ai_assist") &&
            p84::is_rendered_any("actions"),
        "rendered-any spans all batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p84::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the seven");
  check(p84::stub_panels84(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p84::RenderedPanel& panel :
       p84::kRenderedPanels)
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
  check(p83::stub_panels83(registry, visibility).size() == 8,
        "panels83 stub set counts seven plus profiler");
  check(p84::stub_panels84(registry, visibility).size() == 1,
        "panels84 stub set drops to profiler only");
  check(p84::stub_panels84(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p84::rendered_visible(registry, visibility).size() ==
            7,
        "seven rendered panels visible");
  const std::string description =
      p84::describe_panels84(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=53") &&
            contains(description, "rendered84=7") &&
            contains(description, "stubs_remaining=12") &&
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

std::vector<ai62::SceneObjectRef> sample_catalog() {
  return {{"obj-1", "Crate", "cube"},
          {"obj-2", "Main Light", "light"},
          {"obj-3", "Oak", "tree"}};
}

void test_ai_assist(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "ai_assist");
  const std::vector<ai62::SceneObjectRef> catalog =
      sample_catalog();
  p84::AiAssistState state;
  p84::AiAssistResult result;
  // Empty state: catalog rows only, no plan yet.
  p84::FrameStats stats = frame([&] {
    result = p84::draw_ai_assistant(title.c_str(), &state,
                                    catalog);
  });
  check(result.draw.visible && result.draw.open,
        "ai assistant window visible");
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "ai assistant submits vertices/commands");
  check(result.catalog_rows == 3 &&
            result.intents_shown == 0 &&
            result.steps_shown == 0 &&
            !result.needs_clarification && !result.executed &&
            !result.a3_online_authorized,
        "empty plan state with catalog rows");
  // Parse a real two-clause request offline.
  check(p84::parse_ai_assist_input(
            &state, catalog,
            "create a light at (1, 2, 3)")
            .empty(),
        "parse english create");
  check(state.plan.ok() && state.plan.intents.size() == 1 &&
            state.plan.intents[0].object_type == "light" &&
            state.plan.intents[0].has_position,
        "create light intent with position");
  stats = frame([&] {
    result = p84::draw_ai_assistant(title.c_str(), &state,
                                    catalog);
  });
  check(result.intents_shown == 1 &&
            result.steps_shown == 1 &&
            result.draw.rows_shown == 4 && !result.executed,
        "plan step row drawn, executed=false");
  check(stats.vertices > 0, "ai plan frame vertices");
  // Confirmation is data only.
  check(p84::confirm_ai_assist_plan(&state).empty() &&
            state.confirmed && !state.plan.executed,
        "confirmation recorded, not executed");
  stats = frame([&] {
    result = p84::draw_ai_assistant(title.c_str(), &state,
                                    catalog);
  });
  check(result.confirmed_shown && !result.executed,
        "confirmed shown, executed still false");
  // Execute and online refuse by name, plan intact.
  const ai62::IntentPlan before = state.plan;
  check(contains(ai62::execute_plan(state.plan),
                 "AiAssistExecutionRefused"),
        "execute refused by name");
  check(contains(ai62::request_online_assist(),
                 "AiOnlineDenied") &&
            contains(ai62::request_online_assist(),
                     "a3_online_authorized=false"),
        "online refused by name");
  check(state.plan.intents == before.intents &&
            state.confirmed,
        "refusals leave plan intact");
  // Clarification: unknown verb, no partial plan.
  check(p84::parse_ai_assist_input(&state, catalog,
                                   "the weather is nice")
            .empty(),
        "clarification is not a hard error");
  check(state.plan.needs_clarification &&
            state.plan.intents.empty() && !state.confirmed,
        "clarification holds plan, confirmation reset");
  stats = frame([&] {
    result = p84::draw_ai_assistant(title.c_str(), &state,
                                    catalog);
  });
  check(result.needs_clarification &&
            result.intents_shown == 0 && stats.vertices > 0,
        "clarification state drawn");
  check(contains(p84::confirm_ai_assist_plan(&state),
                 "AiAssistPlanNeedsClarification"),
        "confirming unclear plan refused by name");
  // Online request in text refuses by name.
  check(contains(p84::parse_ai_assist_input(
                     &state, catalog,
                     "search online for a tree"),
                 "AiOnlineDenied"),
        "online text refused by name");
  stats = frame([&] {
    result = p84::draw_ai_assistant(title.c_str(), &state,
                                    catalog);
  });
  check(contains(result.plan_error, "AiOnlineDenied") &&
            !result.a3_online_authorized && !result.executed,
        "online refusal drawn, A3 still false");
  // Empty catalog draws its named empty state.
  p84::AiAssistState empty_state;
  stats = frame([&] {
    result = p84::draw_ai_assistant(title.c_str(),
                                    &empty_state, {});
  });
  check(result.catalog_rows == 0 && stats.vertices > 0,
        "empty catalog state drawn");
  check(contains(p84::confirm_ai_assist_plan(&empty_state),
                 "AiAssistPlanEmpty"),
        "confirm with no plan refused by name");
}

void test_navmesh(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "navmesh");
  nav63::NavmeshPanel panel;
  p84::NavmeshState state;
  p84::NavmeshResult result;
  // Empty document: default params, no areas/links,
  // bake plan refuses by name.
  p84::FrameStats stats = frame([&] {
    result =
        p84::draw_navmesh_bake(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && stats.vertices > 0 &&
            stats.draw_commands > 0,
        "navmesh window submits vertices/commands");
  check(result.areas_shown == 0 && result.links_shown == 0 &&
            contains(result.plan_error, "NavBakeNoAreas") &&
            !result.registered && !result.baked,
        "empty navmesh named plan refusal");
  check(contains(p84::author_navmesh_link(
                     &panel, &state.next_id),
                 "NavLinkNoAreas"),
        "link with no areas refused by name");
  // Author two areas and a link between them.
  std::string area_a;
  std::string area_b;
  check(p84::author_navmesh_area(&panel, &state.next_id,
                                 &area_a)
            .empty(),
        "author area a");
  check(p84::author_navmesh_area(&panel, &state.next_id,
                                 &area_b)
            .empty(),
        "author area b");
  std::string link_id;
  check(p84::author_navmesh_link(&panel, &state.next_id,
                                 &link_id)
            .empty(),
        "author link");
  state.selected_area = area_a;
  state.selected_link = link_id;
  stats = frame([&] {
    result =
        p84::draw_navmesh_bake(title.c_str(), &state, &panel);
  });
  check(result.areas_shown == 2 && result.links_shown == 1 &&
            result.bars_shown == 2 &&
            result.walkable_areas == 2 &&
            result.estimated_voxels > 0 &&
            result.plan_error.empty() && !result.baked,
        "area/link rows with bake estimate");
  check(stats.vertices > 0, "navmesh populated vertices");
  // Removing an area a link uses refuses, intact.
  const nav63::NavmeshPanel before = panel;
  check(contains(nav63::remove_area(&panel, area_a),
                 "NavAreaInUseByLink"),
        "remove in-use area refused by name");
  check(panel == before, "refused removal leaves panel intact");
  // Params edit through the data API changes the plan.
  nav63::BakeParams edit = panel.params;
  edit.cell_size = 0.6f;
  check(nav63::set_params(&panel, edit).empty(),
        "set cell size");
  const nav63::BakePlan plan = nav63::make_bake_plan(panel);
  check(plan.ok() && !plan.registered && !plan.baked &&
            plan.link_count == 1 &&
            plan.bidirectional_links == 1,
        "bake plan readiness only");
  stats = frame([&] {
    result =
        p84::draw_navmesh_bake(title.c_str(), &state, &panel);
  });
  check(result.estimated_voxels == plan.estimated_voxels &&
            result.estimated_voxels > 0,
        "drawn estimate follows params edit");
  // Illegal params refuse by name, intact.
  nav63::BakeParams bad = panel.params;
  bad.cell_size = 0.0f;
  check(!nav63::set_params(&panel, bad).empty() &&
            panel.params.cell_size == 0.6f,
        "illegal cell size refused, params intact");
  // Cost/flags edit; disabling walkable empties plan.
  nav63::Area area_edit = *panel.find_area(area_a);
  area_edit.cost = 2.5f;
  check(nav63::update_area(&panel, area_edit).empty(),
        "update area cost");
  stats = frame([&] {
    result =
        p84::draw_navmesh_bake(title.c_str(), &state, &panel);
  });
  check(result.areas_shown == 2 && result.bars_shown == 2,
        "cost bars redrawn after edit");
  // Execute bake refuses by name.
  check(contains(nav63::execute_bake(plan),
                 "NavBakeExecutionRefused") &&
            contains(nav63::execute_bake(plan), "baked=false"),
        "execute bake refused by name");
  // Remove link then area succeeds.
  check(nav63::remove_link(&panel, link_id).empty() &&
            nav63::remove_area(&panel, area_a).empty() &&
            panel.areas.size() == 1 && panel.links.empty(),
        "remove link then area");
  stats = frame([&] {
    result =
        p84::draw_navmesh_bake(title.c_str(), &state, &panel);
  });
  check(result.areas_shown == 1 && result.links_shown == 0,
        "rows follow removals");
}

void test_prefab(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "prefab");
  p84::PrefabDocument document;
  p84::PrefabState state;
  p84::PrefabResult result;
  p84::FrameStats stats = frame([&] {
    result = p84::draw_prefab(title.c_str(), &state,
                              &document);
  });
  check(result.draw.visible && stats.vertices > 0 &&
            stats.draw_commands > 0,
        "prefab window submits vertices/commands");
  check(result.prefabs_shown == 0 &&
            result.instances_shown == 0 &&
            result.validation_error.empty() &&
            !result.instantiated,
        "empty prefab document named state");
  check(contains(p84::author_prefab_instance(
                     &document, &state.next_id, ""),
                 "PrefabInstanceNoPrefab"),
        "instance with no prefab refused by name");
  // Author two prefabs; the second nests the first.
  std::string first;
  std::string second;
  check(p84::author_prefab(&document, &state.next_id, &first)
            .empty(),
        "author first prefab");
  check(p84::author_prefab(&document, &state.next_id,
                           &second)
            .empty(),
        "author nesting prefab");
  check(document.library.size() == 2 &&
            document.ids.size() == 2 &&
            p84::prefab_document_error(document).empty(),
        "library and authored index agree");
  const prefab59::ExpandResult expanded =
      document.library.expand(second);
  check(expanded.ok() && expanded.nodes.size() == 3,
        "nested expansion inlines tree");
  state.selected_prefab = second;
  stats = frame([&] {
    result = p84::draw_prefab(title.c_str(), &state,
                              &document);
  });
  check(result.prefabs_shown == 2 &&
            result.nodes_shown == 2 &&
            result.expanded_shown == 3 && !result.instantiated,
        "prefab/node/expanded rows drawn");
  check(stats.vertices > 0, "prefab populated vertices");
  // Removing the nested-in-use prefab refuses, intact.
  check(contains(
            p84::remove_prefab_from_document(&document, first),
            "PrefabInUse"),
        "remove nested-in-use prefab refused by name");
  check(document.library.size() == 2 &&
            document.ids.size() == 2,
        "refused removal leaves document intact");
  // Duplicate registration refuses by name.
  prefab59::PrefabDef dup;
  dup.id = first;
  prefab59::PrefabNode root;
  root.name = "root";
  dup.nodes = {root};
  check(contains(p84::add_prefab_to_document(&document, dup),
                 "PrefabIdDuplicate"),
        "duplicate prefab id refused by name");
  // Instance + override + revert.
  std::string instance_id;
  check(p84::author_prefab_instance(&document,
                                    &state.next_id, second,
                                    &instance_id)
            .empty(),
        "author instance");
  state.selected_instance = instance_id;
  check(p84::override_first_number(&document, instance_id)
            .empty(),
        "override first number property");
  check(document.instances.size() == 1 &&
            document.instances[0].override_count() == 1,
        "one override recorded");
  stats = frame([&] {
    result = p84::draw_prefab(title.c_str(), &state,
                              &document);
  });
  check(result.instances_shown == 1 &&
            result.overrides_shown == 1 &&
            !result.instantiated,
        "instance/override rows drawn");
  const prefab59::ExpandResult resolved =
      document.library.resolve(document.instances[0]);
  check(resolved.ok() &&
            resolved.find("root") != nullptr &&
            resolved.find("root")
                    ->properties.at("scale")
                    .number == 2.0,
        "override resolves over base value");
  check(document.library.revert_all(
            &document.instances[0]) == 1 &&
            document.instances[0].override_count() == 0,
        "revert all overrides");
  // Instantiate refuses by name, document intact.
  check(contains(
            p84::refuse_instantiate_prefab(document, second),
            "PrefabInstantiateRefused") &&
            contains(
                p84::refuse_instantiate_prefab(document,
                                               second),
                "instantiated=false"),
        "instantiate refused by name");
  check(!document.instantiated &&
            document.library.size() == 2,
        "instantiate refusal leaves document intact");
  // Remove outer then inner succeeds.
  check(p84::remove_prefab_from_document(&document, second)
            .empty() &&
            p84::remove_prefab_from_document(&document, first)
                .empty() &&
            document.library.size() == 0 &&
            document.ids.empty(),
        "remove outer then inner prefab");
  stats = frame([&] {
    result = p84::draw_prefab(title.c_str(), &state,
                              &document);
  });
  check(result.prefabs_shown == 0 && stats.vertices > 0,
        "prefab back to empty state");
}

void test_shell(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "shell");
  shell::DockLayout layout =
      shell::shuttleforge_current_layout();
  p84::ShellState state;
  p84::ShellResult result;
  p84::FrameStats stats = frame([&] {
    result =
        p84::draw_shell_layout(title.c_str(), &state, &layout);
  });
  check(result.draw.visible && stats.vertices > 0 &&
            stats.draw_commands > 0,
        "shell window submits vertices/commands");
  check(result.panels_shown == 11 &&
            result.visible_shown == 7 &&
            result.rects_shown == 7 &&
            result.bars_shown == 7 &&
            result.solver_errors == 0 && !result.applied,
        "current layout rows/rects/preview drawn");
  // Zone move through the helper changes the solver.
  check(p84::move_shell_panel(&layout,
                              shell::PanelId::Outliner,
                              shell::DockZone::Right)
            .empty(),
        "move outliner right");
  stats = frame([&] {
    result =
        p84::draw_shell_layout(title.c_str(), &state, &layout);
  });
  check(result.panels_shown == 11 &&
            result.solver_errors == 0,
        "layout redrawn after zone move");
  // MenuBar/StatusBar zones are fixed, named refusal.
  check(contains(p84::move_shell_panel(
                     &layout, shell::PanelId::MenuBar,
                     shell::DockZone::Floating),
                 "ShellPanelZoneFixed"),
        "menu bar zone move refused by name");
  check(layout.find(shell::PanelId::MenuBar)->zone ==
            shell::DockZone::Top,
        "fixed zone refusal leaves layout intact");
  // Params edit + invalid params refusal.
  shell::LayoutParams edit = layout.params;
  edit.left_ratio = 0.3f;
  check(p84::set_shell_params(&layout, edit).empty() &&
            layout.params.left_ratio == 0.3f,
        "set layout params");
  shell::LayoutParams bad = layout.params;
  bad.right_ratio = 1.5f;
  check(contains(p84::set_shell_params(&layout, bad),
                 "ShellLayoutParamInvalid") &&
            layout.params.right_ratio != 1.5f,
        "invalid ratio refused, params intact");
  // Visibility toggle changes rect count.
  check(layout.set_visible(shell::PanelId::Toolbar, true),
        "show toolbar");
  stats = frame([&] {
    result =
        p84::draw_shell_layout(title.c_str(), &state, &layout);
  });
  check(result.visible_shown == 8 &&
            result.rects_shown == 8,
        "toolbar rect appears when visible");
  // Too-small preview names solver errors.
  state.preview_width = 320.0f;
  state.preview_height = 240.0f;
  stats = frame([&] {
    result =
        p84::draw_shell_layout(title.c_str(), &state, &layout);
  });
  check(result.solver_errors > 0 && stats.vertices > 0,
        "small preview solver errors named");
  state.preview_width = 1280.0f;
  state.preview_height = 800.0f;
  // Serialize round-trip through the data layer.
  const std::string text = shell::serialize_layout(layout);
  std::string error;
  const std::optional<shell::DockLayout> parsed =
      shell::deserialize_layout(text, &error);
  check(parsed.has_value() && parsed->panels.size() == 11,
        "layout text round-trip");
  // Apply refuses by name, layout intact.
  const shell::DockLayout before = layout;
  check(contains(p84::refuse_apply_shell_layout(layout),
                 "ShellLayoutApplyRefused") &&
            contains(p84::refuse_apply_shell_layout(layout),
                     "applied=false"),
        "apply layout refused by name");
  check(layout.panels.size() == before.panels.size() &&
            layout.params.left_ratio ==
                before.params.left_ratio,
        "apply refusal leaves layout intact");
  // UE default layout solves with its own rect set.
  layout = shell::ue_default_layout();
  stats = frame([&] {
    result =
        p84::draw_shell_layout(title.c_str(), &state, &layout);
  });
  check(result.panels_shown == 11 &&
            result.visible_shown == 8 &&
            result.rects_shown == 8 && !result.applied,
        "ue default layout drawn");
}

p84::PanelsDataInput sample_panels_data() {
  p84::PanelsDataInput input;
  input.outliner_nodes = {
      {1, 0, "Crate", "StaticMesh", false, false},
      {2, 1, "Crate Lid", "StaticMesh", false, true},
      {3, 0, "Main Light", "Light", true, false}};
  input.content_entries = {
      {"meshes/crate.gltf", shell::AssetKind2::Mesh, 2048,
       true},
      {"scripts/door.aicl", shell::AssetKind2::Script, 512,
       true},
      {"textures/wall.png", shell::AssetKind2::Texture,
       4096, false}};
  input.aicl_console_attached = true;
  panels::AiclPanelRow row;
  row.name = "door";
  row.script_path = "scripts/door.aicl";
  row.status = shell::AiclScriptStatus::Loaded;
  row.version = 3;
  row.outcome = "loaded";
  row.healthy = true;
  input.aicl_rows = {row};
  return input;
}

void test_panels_data(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "panels_data");
  p84::PanelsDataState state;
  p84::PanelsDataResult result;
  // Empty adapter input: named empty states only.
  const p84::PanelsDataInput empty;
  p84::FrameStats stats = frame([&] {
    result =
        p84::draw_panels_data(title.c_str(), &state, empty);
  });
  check(result.draw.visible && stats.vertices > 0 &&
            stats.draw_commands > 0,
        "panels data window submits vertices/commands");
  check(result.outliner_rows == 0 &&
            result.content_rows == 0 &&
            result.aicl_rows == 0 && !result.executed &&
            !result.a3_online_authorized,
        "empty adapter input named states");
  // Populated adapter outputs.
  const p84::PanelsDataInput input = sample_panels_data();
  stats = frame([&] {
    result =
        p84::draw_panels_data(title.c_str(), &state, input);
  });
  check(result.outliner_rows == 3 &&
            result.content_rows == 3 &&
            result.content_folders == 4 &&
            result.aicl_rows == 1 && result.bars_shown == 3 &&
            result.draw.rows_shown == 7,
        "adapter rows/folders/bars drawn");
  check(stats.vertices > 0, "panels data populated vertices");
  // Filters change what is drawn.
  std::snprintf(state.outliner_filter,
                sizeof(state.outliner_filter), "lid");
  std::snprintf(state.content_search,
                sizeof(state.content_search), "crate");
  stats = frame([&] {
    result =
        p84::draw_panels_data(title.c_str(), &state, input);
  });
  check(result.outliner_rows == 2 &&
            result.content_rows == 1,
        "filters keep matches plus ancestors");
  state.outliner_filter[0] = '\0';
  state.content_search[0] = '\0';
  // Real adapter functions behind the rows.
  const wf::ecs::Entity entity{3, 2};
  check(panels::decode_entity(
            panels::encode_entity(entity)) == entity,
        "entity encode/decode round-trip");
  wf::editor::AssetFileInfo scan;
  scan.relative_path = "scripts/door.aicl";
  scan.kind = wf::editor::AssetKind::Other;
  scan.size_bytes = 512;
  scan.registered = true;
  const std::vector<shell::ContentEntry> from_scan =
      panels::content_from_scan({scan});
  check(from_scan.size() == 1 &&
            from_scan[0].kind == shell::AssetKind2::Script,
        "scan adapter classifies aicl script");
  wf::aicl_host::AiclConsoleRow console_row;
  console_row.name = "door";
  console_row.script_path = "scripts/door.aicl";
  console_row.has_active = true;
  console_row.version = 3;
  const std::vector<panels::AiclPanelRow> rows =
      panels::aicl_rows_from_console({console_row});
  check(rows.size() == 1 &&
            rows[0].status == shell::AiclScriptStatus::Loaded,
        "console adapter row status");
  // Execute/online refuse by name.
  check(contains(p84::refuse_execute_adapter_script(
                     "scripts/door.aicl"),
                 "PanelsDataExecuteRefused") &&
            contains(p84::refuse_execute_adapter_script(
                         "scripts/door.aicl"),
                     "executed=false"),
        "adapter execute refused by name");
  check(shell::AiclPanelModel{}.authorize_online() ==
            "AiOnlineDenied",
        "adapter online authorization denied");
}

void test_layout_persist(
    const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "layout_persist");
  p84::LayoutPersistDocument document;
  p84::LayoutPersistState state;
  p84::LayoutPersistResult result;
  p84::FrameStats stats = frame([&] {
    result = p84::draw_layout_persistence(
        title.c_str(), &state, &document);
  });
  check(result.draw.visible && stats.vertices > 0 &&
            stats.draw_commands > 0,
        "layout persist window submits vertices/commands");
  check(result.enabled_shown && result.panels_shown == 11 &&
            result.ini_lines_shown > 11 &&
            result.roundtrip_ok && !result.written &&
            !result.loaded &&
            result.validation_error.empty(),
        "default config ini preview round-trips");
  check(document.config.filename ==
            layout53::kLayoutIniDefaultFilename,
        "default ini filename is data-layer default");
  // Bad filenames refuse by name and are never stored.
  check(contains(p84::set_layout_persist_filename(
                     &document, "../evil.ini"),
                 "LayoutIniFilenameNotPlain"),
        "path escape filename refused by name");
  check(contains(p84::set_layout_persist_filename(
                     &document, "layout.txt"),
                 "LayoutIniFilenameNotIni"),
        "non-ini filename refused by name");
  check(document.config.filename ==
            layout53::kLayoutIniDefaultFilename,
        "refused filenames leave config intact");
  check(p84::set_layout_persist_filename(
            &document, "custom_layout.ini")
            .empty() &&
            document.config.filename == "custom_layout.ini",
        "valid filename stored");
  // Disable policy: ini filename for ImGui is empty.
  check(p84::set_layout_persist_enabled(&document, false)
            .empty(),
        "disable persistence policy");
  std::string error;
  const std::optional<std::string> ini_name =
      layout53::ini_filename_for_imgui(document.config,
                                       &error);
  check(error.empty() && ini_name.has_value() &&
            ini_name->empty(),
        "disabled policy yields empty ini filename");
  stats = frame([&] {
    result = p84::draw_layout_persistence(
        title.c_str(), &state, &document);
  });
  check(!result.enabled_shown && result.roundtrip_ok &&
            !result.written,
        "disabled state drawn, still not written");
  check(p84::set_layout_persist_enabled(&document, true)
            .empty(),
        "re-enable persistence policy");
  // Strict parse refuses corrupt text by name.
  std::string parse_error;
  check(!layout53::parse_layout_ini("not an ini",
                                    &parse_error)
             .has_value() &&
            !parse_error.empty(),
        "corrupt ini parse refused by name");
  // Write/load refuse by name, document intact.
  check(contains(p84::refuse_write_layout_ini(document),
                 "LayoutIniWriteRefused") &&
            contains(p84::refuse_write_layout_ini(document),
                     "written=false"),
        "write ini refused by name");
  check(contains(p84::refuse_load_layout_ini(document),
                 "LayoutIniLoadRefused") &&
            contains(p84::refuse_load_layout_ini(document),
                     "loaded=false"),
        "load ini refused by name");
  check(!document.written && !document.loaded &&
            document.config.filename == "custom_layout.ini",
        "io refusals leave document intact");
  stats = frame([&] {
    result = p84::draw_layout_persistence(
        title.c_str(), &state, &document);
  });
  check(result.ini_lines_shown > 11 && stats.vertices > 0,
        "ini preview redrawn");
}

void test_actions(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "actions");
  actions54::ActionRegistry action_registry;
  p84::ActionsState state;
  p84::ActionsResult result;
  actions54::ActionContext context;
  context.play = shell::PlayMode::Edit;
  context.has_document = true;
  context.has_selection = true;
  context.selection_locked = false;
  context.document_dirty = true;
  p84::FrameStats stats = frame([&] {
    result = p84::draw_menu_toolbar_actions(
        title.c_str(), &state, &action_registry, context);
  });
  check(result.draw.visible && stats.vertices > 0 &&
            stats.draw_commands > 0,
        "actions window submits vertices/commands");
  check(result.actions_shown == 0 && !result.executed,
        "empty action registry named state");
  // Builtins register only on explicit action, unbound.
  check(actions54::register_builtin_actions(action_registry)
            .empty(),
        "register builtin actions");
  check(action_registry.size() == 9 &&
            action_registry.toolbar_actions().size() == 6,
        "nine builtins, six toolbar");
  stats = frame([&] {
    result = p84::draw_menu_toolbar_actions(
        title.c_str(), &state, &action_registry, context);
  });
  check(result.actions_shown == 9 &&
            result.toolbar_shown == 6 &&
            result.enabled_shown == 7 &&
            result.bound_shown == 0 && !result.executed,
        "builtin rows with context enablement");
  check(stats.vertices > 0, "actions populated vertices");
  // Execute refuses by name: unbound, disabled, unknown.
  check(contains(action_registry.execute("play", context),
                 "ActionUnbound"),
        "execute unbound refused by name");
  check(contains(action_registry.execute("pause", context),
                 "ActionDisabled"),
        "execute disabled refused by name");
  check(contains(action_registry.execute("nope", context),
                 "ActionUnknown"),
        "execute unknown refused by name");
  check(contains(
            action_registry.execute_shortcut("Ctrl+S",
                                             context),
            "ActionUnbound"),
        "shortcut execute unbound refused by name");
  const actions54::ActionDesc* save =
      action_registry.find_by_shortcut("Ctrl+S");
  check(save != nullptr && save->id == "save_scene",
        "shortcut resolves to save scene");
  // Duplicate registration refuses, registry intact.
  check(contains(
            actions54::register_builtin_actions(
                action_registry),
            "ActionDuplicateId") &&
            action_registry.size() == 9,
        "duplicate builtin registration refused");
  // Authored action joins unbound and enabled.
  std::string authored;
  check(p84::author_action(&action_registry,
                           &state.next_id, &authored)
            .empty(),
        "author action");
  state.selected_action = authored;
  stats = frame([&] {
    result = p84::draw_menu_toolbar_actions(
        title.c_str(), &state, &action_registry, context);
  });
  check(result.actions_shown == 10 &&
            result.enabled_shown == 8 &&
            result.bound_shown == 0,
        "authored action row drawn enabled unbound");
  check(contains(
            p84::refuse_bind_action(action_registry, authored),
            "ActionBindRefused"),
        "bind refused by name");
  check(contains(
            p84::refuse_bind_action(action_registry, "nope"),
            "ActionUnknown"),
        "bind unknown refused by name");
  // Playing context flips enablement.
  context.play = shell::PlayMode::PlayInEditor;
  stats = frame([&] {
    result = p84::draw_menu_toolbar_actions(
        title.c_str(), &state, &action_registry, context);
  });
  check(action_registry.is_enabled("pause", context) &&
            action_registry.is_enabled("stop", context) &&
            !action_registry.is_enabled("play", context) &&
            !action_registry.is_enabled("save_layout",
                                        context),
        "playing context enablement flips");
  check(result.actions_shown == 10 && !result.executed,
        "playing frame drawn, executed=false");
}

void test_all_panels_one_frame(
    const reg::PanelRegistry& registry) {
  p84::AiAssistState ai_state;
  const std::vector<ai62::SceneObjectRef> catalog =
      sample_catalog();
  (void)p84::parse_ai_assist_input(
      &ai_state, catalog, "create a light at (1, 2, 3)");
  nav63::NavmeshPanel nav_panel;
  p84::NavmeshState nav_state;
  (void)p84::author_navmesh_area(&nav_panel,
                                 &nav_state.next_id);
  (void)p84::author_navmesh_link(&nav_panel,
                                 &nav_state.next_id);
  p84::PrefabDocument prefab_document;
  p84::PrefabState prefab_state;
  std::string prefab_id;
  (void)p84::author_prefab(&prefab_document,
                           &prefab_state.next_id, &prefab_id);
  prefab_state.selected_prefab = prefab_id;
  shell::DockLayout layout =
      shell::shuttleforge_current_layout();
  p84::ShellState shell_state;
  const p84::PanelsDataInput input = sample_panels_data();
  p84::PanelsDataState data_state;
  p84::LayoutPersistDocument layout_document;
  p84::LayoutPersistState layout_state;
  actions54::ActionRegistry action_registry;
  (void)actions54::register_builtin_actions(action_registry);
  p84::ActionsState actions_state;
  actions54::ActionContext context;
  context.has_document = true;

  p84::AiAssistResult ai_result;
  p84::NavmeshResult nav_result;
  p84::PrefabResult prefab_result;
  p84::ShellResult shell_result;
  p84::PanelsDataResult data_result;
  p84::LayoutPersistResult layout_result;
  p84::ActionsResult actions_result;
  const p84::FrameStats stats = frame([&] {
    ai_result = p84::draw_ai_assistant(
        title_of(registry, "ai_assist").c_str(), &ai_state,
        catalog);
    ImGui::SetNextWindowPos(ImVec2(790.0f, 10.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    nav_result = p84::draw_navmesh_bake(
        title_of(registry, "navmesh").c_str(), &nav_state,
        &nav_panel);
    ImGui::SetNextWindowPos(ImVec2(10.0f, 410.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    prefab_result = p84::draw_prefab(
        title_of(registry, "prefab").c_str(), &prefab_state,
        &prefab_document);
    ImGui::SetNextWindowPos(ImVec2(490.0f, 410.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(460.0f, 380.0f),
                             ImGuiCond_Always);
    shell_result = p84::draw_shell_layout(
        title_of(registry, "shell").c_str(), &shell_state,
        &layout);
    data_result = p84::draw_panels_data(
        title_of(registry, "panels_data").c_str(),
        &data_state, input);
    layout_result = p84::draw_layout_persistence(
        title_of(registry, "layout_persist").c_str(),
        &layout_state, &layout_document);
    actions_result = p84::draw_menu_toolbar_actions(
        title_of(registry, "actions").c_str(),
        &actions_state, &action_registry, context);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0 &&
            stats.draw_lists > 0,
        "all seven panels submit one real frame");
  check(ai_result.draw.visible && nav_result.draw.visible &&
            prefab_result.draw.visible &&
            shell_result.draw.visible &&
            data_result.draw.visible &&
            layout_result.draw.visible &&
            actions_result.draw.visible,
        "all seven windows visible in one frame");
  check(ai_result.intents_shown == 1 &&
            nav_result.areas_shown == 1 &&
            prefab_result.prefabs_shown == 1 &&
            shell_result.panels_shown == 11 &&
            data_result.content_rows == 3 &&
            layout_result.roundtrip_ok &&
            actions_result.actions_shown == 9,
        "all seven panels draw real rows together");
  check(!ai_result.executed &&
            !ai_result.a3_online_authorized &&
            !nav_result.registered && !nav_result.baked &&
            !prefab_result.instantiated &&
            !shell_result.applied && !data_result.executed &&
            !layout_result.written && !layout_result.loaded &&
            !actions_result.executed,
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
  test_ai_assist(registry);
  test_navmesh(registry);
  test_prefab(registry);
  test_shell(registry);
  test_panels_data(registry);
  test_layout_persist(registry);
  test_actions(registry);
  test_all_panels_one_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor84 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
