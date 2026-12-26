// Seventy-ninth cut B group: editor step 28 fourth
// batch of real ImGui panel rendering
// (editor_panels79) -- Vehicle / Quest / Dialogue /
// Ecology / Foliage / Building / Replay / Photo Mode
// drawn from their data layers (vehicle64, quest64,
// ecology65, building65, replay65) in a headless
// ImGui context: each panel submits real vertices/
// draw commands for real rows, edits through the
// data APIs change what is drawn, refusals are named
// and leave documents untouched, empty documents
// draw their named empty state, and the stub count
// drops from 45 to 40 (implemented 20 -> 25 of 65).
// Honest caliber kept: vehicle simulated=false,
// quest executed=false, ecology applied_to_scene=
// false, building built=false, replay executed=false
// captured=false. A3 stays unauthorized and no
// AiPolicy is widened. Shown-vs-visible assertion
// via window75. Own main, single TU. The VM has no
// DISPLAY: real-window GUI rendering and real clicks
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor79.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf79/t79editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels79.h"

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
  return std::fabs(a - b) < 1e-6;
}

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace p76 = wf::editor::panels76;
namespace p77 = wf::editor::panels77;
namespace p78 = wf::editor::panels78;
namespace p79 = wf::editor::panels79;
namespace veh64 = wf::editor::vehicle64;
namespace que64 = wf::editor::quest64;
namespace eco65 = wf::editor::ecology65;
namespace bui65 = wf::editor::building65;
namespace rep65 = wf::editor::replay65;

template <typename Draw>
p79::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p79::collect_frame_stats();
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
  check(!p79::kRealWindowVerified,
        "panels79 caliber flag false");
  check(!p79::kA3OnlineAuthorized && !p79::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p79::kRenderedCount == 5, "five rendered panels");
  check(p76::kImplementedTotal == 10,
        "panels76 implemented total still 10");
  check(p77::kImplementedTotal == 15,
        "panels77 implemented total still 15");
  check(p78::kImplementedTotal == 20,
        "panels78 implemented total still 20");
  check(p79::kImplementedTotal == 25,
        "implemented total 20+5=25");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p79::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p79::stub_remaining_count(registry) == 40,
        "stub remaining 65-25=40");
  check(p78::stub_remaining_count(registry) == 45,
        "panels78 stub count still 45 on its own caliber");
  const char* expected_ids[5] = {"vehicle", "quest",
                                 "ecology", "building",
                                 "replay"};
  const char* expected_names[5] = {
      "Vehicle", "Quest / Dialogue", "Ecology / Foliage",
      "Building", "Replay / Photo Mode"};
  for (int i = 0; i < 5; ++i) {
    check(std::strcmp(p79::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p79::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p79::is_rendered79(expected_ids[i]),
          "rendered id recognised");
    check(!p78::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p79::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  check(!p79::is_rendered79("profiler"),
        "profiler still a stub");
  check(p79::is_rendered_any("outliner_drag") &&
            p79::is_rendered_any("selection_details") &&
            p79::is_rendered_any("node_graph") &&
            p79::is_rendered_any("lighting") &&
            p79::is_rendered_any("vehicle") &&
            !p79::is_rendered_any("profiler"),
        "rendered-any spans all five batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p79::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the five");
  check(p79::stub_panels79(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p79::RenderedPanel& panel :
       p79::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::set_visible(registry, &visibility, "profiler",
                         true)
            .empty(),
        "open profiler stub");
  check(win::visible_count(visibility) == 11,
        "visible 5+5+1=11");
  check(p78::stub_panels78(registry, visibility).size() == 6,
        "panels78 stub set counts five plus profiler");
  check(p79::stub_panels79(registry, visibility).size() == 1,
        "panels79 stub set drops to profiler only");
  check(p79::stub_panels79(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p79::rendered_visible(registry, visibility).size() ==
            5,
        "five rendered panels visible");
  const std::string description =
      p79::describe_panels79(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=25") &&
            contains(description, "rendered79=5") &&
            contains(description, "stubs_remaining=40") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "rendered_shown=5") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 11 &&
            shown.shown == 11,
        "shown equals visible");
}

veh64::VehiclePanel sample_vehicle() {
  veh64::VehiclePanel panel;
  check(veh64::add_vehicle(
            &panel, p79::default_vehicle(
                        "car", veh64::VehicleType::Wheeled))
            .empty(),
        "add wheeled car");
  check(veh64::add_vehicle(
            &panel, p79::default_vehicle(
                        "tank", veh64::VehicleType::Tracked))
            .empty(),
        "add tracked tank");
  veh64::Vehicle racer = p79::default_vehicle(
      "racer", veh64::VehicleType::Wheeled);
  racer.mass_kg = 800.0f;
  racer.engine_power_kw = 500.0f;  // 625 kW/t: warning
  check(veh64::add_vehicle(&panel, racer).empty(),
        "add ratio-warning racer");
  return panel;
}

void test_vehicle(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "vehicle");
  veh64::VehiclePanel panel = sample_vehicle();
  p79::VehicleState state;
  state.selected_id = "car";
  p79::VehicleResult result;
  const p79::FrameStats stats = frame([&] {
    result = p79::draw_vehicle(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "vehicle window visible");
  check(result.draw.rows_shown == 3, "three vehicle rows");
  check(result.wheels_shown == 8,
        "authored wheel positions counted");
  check(result.ratio_warnings_shown == 1,
        "one power-to-mass warning shown");
  check(!result.simulated, "simulated=false caliber");
  check(result.validation_error.empty(),
        "vehicle validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "vehicle submits geometry");
  const veh64::VehicleReport report =
      veh64::report_vehicle(panel.vehicles[0]);
  check(report.ok() && near(report.fuel_fraction, 0.5) &&
            !report.simulated,
        "car report from data layer");

  // Transactional edit + named refusals.
  veh64::Vehicle edit = panel.vehicles[0];
  edit.mass_kg = 1500.0f;
  check(veh64::update_vehicle(&panel, edit).empty() &&
            near(panel.vehicles[0].mass_kg, 1500.0),
        "valid vehicle edit applies");
  edit.mass_kg = 0.0f;
  const std::string refused =
      veh64::update_vehicle(&panel, edit);
  check(contains(refused, "VehicleFieldOutOfRange") &&
            near(panel.vehicles[0].mass_kg, 1500.0),
        "invalid edit refused by name, panel intact");
  check(contains(veh64::add_vehicle(&panel, panel.vehicles[0]),
                 "VehicleIdDuplicate"),
        "duplicate vehicle refused by name");
  check(contains(veh64::simulate(panel),
                 "VehicleSimulationRefused") &&
            contains(veh64::simulate(panel),
                     "simulated=false"),
        "simulate refused by name");
  frame([&] {
    result = p79::draw_vehicle(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  // State change: a boat appears as a fourth row.
  check(veh64::add_vehicle(
            &panel, p79::default_vehicle(
                        "boat", veh64::VehicleType::Boat))
            .empty(),
        "add boat");
  frame([&] {
    result = p79::draw_vehicle(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 4, "four rows after add");

  veh64::VehiclePanel empty;
  const p79::FrameStats empty_stats = frame([&] {
    result = p79::draw_vehicle(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty vehicle draws named empty state");
  p79::VehicleResult null_result =
      p79::draw_vehicle(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "vehicle null state refused by name");
}

que64::QuestPanel sample_quest() {
  que64::QuestPanel panel;
  que64::Quest intro;
  intro.id = "intro";
  intro.title = "Arrival";
  que64::Objective reach;
  reach.id = "reach_gate";
  reach.type = que64::ObjectiveType::Reach;
  reach.target_id = "gate";
  intro.objectives.push_back(reach);
  check(que64::add_quest(&panel, intro).empty(),
        "add intro quest");
  que64::Quest main_quest;
  main_quest.id = "main";
  main_quest.title = "Gather herbs";
  que64::Objective collect;
  collect.id = "collect_herbs";
  collect.type = que64::ObjectiveType::Collect;
  collect.target_id = "herb";
  collect.required_count = 5;
  main_quest.objectives.push_back(collect);
  main_quest.prerequisite_quest_ids.push_back("intro");
  que64::Reward reward;
  reward.kind = que64::RewardKind::Xp;
  reward.amount = 250;
  main_quest.rewards.push_back(reward);
  check(que64::add_quest(&panel, main_quest).empty(),
        "add main quest");
  que64::DialogueTree tree;
  tree.id = "elder";
  tree.quest_id = "main";
  tree.start_node_id = "start";
  que64::DialogueNode start;
  start.id = "start";
  start.speaker = "Elder";
  start.text = "Bring me herbs.";
  que64::DialogueChoice accept;
  accept.id = "accept";
  accept.text = "I will.";
  accept.next_node_id = "end";
  start.choices.push_back(accept);
  que64::DialogueNode end;
  end.id = "end";
  end.speaker = "Elder";
  end.text = "Thank you.";
  end.is_terminal = true;
  que64::DialogueNode orphan;
  orphan.id = "orphan";
  orphan.speaker = "Elder";
  orphan.text = "Unreachable line.";
  orphan.is_terminal = true;
  tree.nodes = {start, end, orphan};
  check(que64::add_dialogue(&panel, tree).empty(),
        "add elder dialogue");
  return panel;
}

void test_quest(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "quest");
  que64::QuestPanel panel = sample_quest();
  p79::QuestState state;
  state.selected_quest = "main";
  state.selected_dialogue = "elder";
  p79::QuestResult result;
  const p79::FrameStats stats = frame([&] {
    result = p79::draw_quest(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "quest window visible");
  check(result.quests_shown == 2 &&
            result.dialogues_shown == 1 &&
            result.draw.rows_shown == 3,
        "quest and dialogue rows");
  check(result.objectives_shown == 2 &&
            result.rewards_shown == 1,
        "objective and reward rows");
  check(result.nodes_shown == 3 && result.choices_shown == 1,
        "node and choice rows");
  check(result.unreachable_shown == 1,
        "unreachable node reported");
  check(!result.executed, "executed=false caliber");
  check(result.validation_error.empty(),
        "quest validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "quest submits geometry");
  const que64::DialogueReport report =
      que64::report_dialogue(panel, "elder");
  check(report.ok() && report.reachable_nodes == 2 &&
            report.terminal_nodes == 2 && !report.executed,
        "dialogue report from data layer");

  // Transactional edit + named refusals.
  que64::Quest edit = panel.quests[1];
  edit.objectives[0].required_count = 8;
  check(que64::update_quest(&panel, edit).empty() &&
            panel.quests[1].objectives[0].required_count == 8,
        "valid quest edit applies");
  edit.objectives[0].required_count = 0;
  const std::string refused = que64::update_quest(&panel, edit);
  check(contains(refused, "QuestObjectiveCountInvalid") &&
            panel.quests[1].objectives[0].required_count == 8,
        "invalid edit refused by name, panel intact");
  check(contains(que64::remove_quest(&panel, "intro"),
                 "QuestInUseAsPrerequisite"),
        "removing prerequisite refused by name");
  check(contains(que64::execute(panel),
                 "QuestExecutionRefused") &&
            contains(que64::execute(panel), "executed=false"),
        "execute refused by name");
  frame([&] {
    result = p79::draw_quest(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  que64::QuestPanel empty;
  const p79::FrameStats empty_stats = frame([&] {
    result = p79::draw_quest(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.nodes_shown == 0 &&
            empty_stats.vertices > 100,
        "empty quest draws named empty state");
  p79::QuestResult null_result =
      p79::draw_quest(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest null state refused by name");
}

eco65::EcologyPanel sample_ecology() {
  eco65::EcologyPanel panel;
  eco65::Species pine;
  pine.id = "pine";
  check(eco65::add_species(&panel, pine).empty(),
        "add pine species");
  eco65::Species fern;
  fern.id = "fern";
  fern.kind = eco65::SpeciesKind::Shrub;
  fern.density_per_hectare = 900.0f;
  fern.min_spacing_m = 2.0f;
  fern.mature_height_m = 2.0f;
  fern.growth_rate_m_per_year = 0.5f;
  fern.lifespan_years = 20.0f;
  fern.foliage = eco65::Foliage::Evergreen;
  fern.season = eco65::Season::AllYear;
  check(eco65::add_species(&panel, fern).empty(),
        "add fern species");
  eco65::DistributionZone zone;
  zone.id = "north_slope";
  zone.species_id = "pine";
  zone.season = eco65::Season::Summer;
  check(eco65::add_zone(&panel, zone).empty(),
        "add pine zone");
  return panel;
}

void test_ecology(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "ecology");
  eco65::EcologyPanel panel = sample_ecology();
  p79::EcologyState state;
  state.selected_species = "pine";
  state.selected_zone = "north_slope";
  p79::EcologyResult result;
  const p79::FrameStats stats = frame([&] {
    result = p79::draw_ecology(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "ecology window visible");
  check(result.species_shown == 2 && result.zones_shown == 1 &&
            result.draw.rows_shown == 3,
        "species and zone rows");
  check(result.preview_instances == 400,
        "scatter preview count from data layer");
  check(!result.applied_to_scene,
        "applied_to_scene=false caliber");
  check(result.validation_error.empty(),
        "ecology validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "ecology submits geometry");
  const eco65::ScatterPreview preview =
      eco65::preview_scatter(panel, "north_slope", 1);
  check(preview.ok() && preview.instance_count == 400 &&
            !preview.applied_to_scene,
        "scatter preview report caliber");
  check(eco65::preview_scatter(panel, "north_slope", 1)
                .position_checksum ==
            preview.position_checksum,
        "scatter preview deterministic");

  // Transactional edit + named refusals.
  eco65::Species edit = panel.species[0];
  edit.density_per_hectare = 500.0f;
  check(eco65::update_species(&panel, edit).empty(),
        "valid species edit applies");
  frame([&] {
    result = p79::draw_ecology(title.c_str(), &state, &panel);
  });
  check(result.preview_instances == 500,
        "preview follows edited density");
  edit.density_per_hectare = 100000.0f;
  const std::string refused =
      eco65::update_species(&panel, edit);
  check(contains(refused, "EcologyDensityOverSpacingCap") &&
            near(panel.species[0].density_per_hectare, 500.0),
        "invalid edit refused by name, panel intact");
  check(contains(eco65::remove_species(&panel, "pine"),
                 "EcologySpeciesInUseByZone"),
        "removing zoned species refused by name");
  check(contains(eco65::apply_to_scene(panel),
                 "EcologyApplyToSceneRefused") &&
            contains(eco65::apply_to_scene(panel),
                     "applied_to_scene=false"),
        "apply to scene refused by name");

  eco65::EcologyPanel empty;
  const p79::FrameStats empty_stats = frame([&] {
    result = p79::draw_ecology(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.preview_instances == 0 &&
            empty_stats.vertices > 100,
        "empty ecology draws named empty state");
  p79::EcologyResult null_result =
      p79::draw_ecology(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology null state refused by name");
}

bui65::BuildingPanel sample_building() {
  bui65::BuildingPanel panel;
  bui65::Component foundation;
  foundation.id = "foundation";
  foundation.kind = bui65::ComponentKind::Foundation;
  foundation.material = bui65::Material::Stone;
  foundation.size_x = 4;
  foundation.size_y = 1;
  foundation.size_z = 4;
  check(bui65::add_component(&panel, foundation).empty(),
        "add foundation");
  bui65::Component wall;
  wall.id = "wall_north";
  wall.kind = bui65::ComponentKind::Wall;
  wall.material = bui65::Material::Wood;
  wall.cell_y = 1;
  wall.size_x = 4;
  wall.size_y = 3;
  wall.size_z = 1;
  wall.support_id = "foundation";
  check(bui65::add_component(&panel, wall).empty(),
        "add north wall");
  bui65::Component roof;
  roof.id = "roof";
  roof.kind = bui65::ComponentKind::Roof;
  roof.material = bui65::Material::Thatch;
  roof.cell_y = 4;
  roof.size_x = 4;
  roof.size_y = 1;
  roof.size_z = 1;
  roof.support_id = "wall_north";
  check(bui65::add_component(&panel, roof).empty(),
        "add roof");
  return panel;
}

void test_building(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "building");
  bui65::BuildingPanel panel = sample_building();
  p79::BuildingState state;
  state.selected_id = "wall_north";
  p79::BuildingResult result;
  const p79::FrameStats stats = frame([&] {
    result =
        p79::draw_building(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "building window visible");
  check(result.components_shown == 3 &&
            result.draw.rows_shown == 3,
        "component rows");
  check(result.foundations_shown == 1, "one foundation shown");
  check(result.bill_entries_shown == 3,
        "material bill entries shown");
  check(!result.built, "built=false caliber");
  check(result.validation_error.empty(),
        "building validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "building submits geometry");
  const bui65::BuildingReport report =
      bui65::report_building(panel);
  check(report.ok() && report.foundation_count == 1 &&
            report.max_top_cell == 5 && !report.built,
        "building report from data layer");

  // Transactional edit + named refusals.
  check(bui65::set_snap_grid(&panel, 0.5f).empty() &&
            near(panel.snap_grid_m, 0.5),
        "snap grid edit applies");
  const std::string refused = bui65::set_snap_grid(&panel, 0.0f);
  check(contains(refused, "BuildingSnapGridOutOfRange") &&
            near(panel.snap_grid_m, 0.5),
        "invalid snap grid refused by name, panel intact");
  check(!bui65::remove_component(&panel, "foundation").empty() &&
            panel.components.size() == 3,
        "removing supporting foundation refused");
  bui65::Component overlap = panel.components[1];
  overlap.id = "wall_overlap";
  check(contains(bui65::add_component(&panel, overlap),
                 "BuildingComponentOverlap"),
        "overlapping component refused by name");
  check(contains(bui65::build(panel), "BuildingBuildRefused") &&
            contains(bui65::build(panel), "built=false"),
        "build refused by name");
  frame([&] {
    result =
        p79::draw_building(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  bui65::BuildingPanel empty;
  const p79::FrameStats empty_stats = frame([&] {
    result =
        p79::draw_building(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.bill_entries_shown == 0 &&
            empty_stats.vertices > 100,
        "empty building draws named empty state");
  p79::BuildingResult null_result =
      p79::draw_building(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "building null state refused by name");
}

rep65::ReplayPanel sample_replay() {
  rep65::ReplayPanel panel;
  rep65::Bookmark start;
  start.id = "start";
  start.time_seconds = 10.0;
  start.label = "Opening";
  check(rep65::add_bookmark(&panel, start).empty(),
        "add start bookmark");
  rep65::Bookmark climax;
  climax.id = "climax";
  climax.time_seconds = 60.0;
  climax.label = "Climax";
  check(rep65::add_bookmark(&panel, climax).empty(),
        "add climax bookmark");
  return panel;
}

void test_replay(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "replay");
  rep65::ReplayPanel panel = sample_replay();
  p79::ReplayState state;
  state.selected_bookmark = "climax";
  state.preview_time = 30.0f;
  p79::ReplayResult result;
  const p79::FrameStats stats = frame([&] {
    result = p79::draw_replay(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "replay window visible");
  check(result.bookmarks_shown == 2 &&
            result.draw.rows_shown == 2,
        "bookmark rows");
  check(result.preview_frame == 1800,
        "preview frame from data layer");
  check(!result.executed && !result.captured,
        "executed=false captured=false caliber");
  check(result.draft_valid, "photo draft starts valid");
  check(result.validation_error.empty(),
        "replay validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "replay submits geometry");
  const rep65::TimelinePreview preview =
      rep65::preview_at(panel, 30.0);
  check(preview.ok() && preview.total_frames == 7200 &&
            preview.nearest_bookmark_id == "start" &&
            !preview.executed && !preview.captured,
        "timeline preview from data layer");

  // Photo draft: scene-light change alone is refused
  // (EV band moves), panel untouched, draft kept; a
  // shutter fix then commits the whole draft.
  state.draft = panel.photo;
  state.draft_initialized = true;
  state.draft.scene_light = rep65::SceneLight::Night;
  state.draft_dirty = true;
  const std::string refused =
      p79::apply_photo_draft(&state, &panel);
  check(contains(refused, "PhotoExposureLightMismatch") &&
            panel.photo.scene_light ==
                rep65::SceneLight::Daylight &&
            state.draft_dirty,
        "invalid draft refused by name, panel intact");
  check(state.last_error == refused,
        "refusal kept for display");
  frame([&] {
    result = p79::draw_replay(title.c_str(), &state, &panel);
  });
  check(!result.draft_valid,
        "dirty draft drawn as not yet valid");
  state.draft.shutter_seconds = 1.0;
  check(p79::apply_photo_draft(&state, &panel).empty() &&
            panel.photo.scene_light ==
                rep65::SceneLight::Night &&
            !state.draft_dirty,
        "fixed draft commits through set_photo");

  // Named refusals for play/capture and duplicate
  // bookmark times.
  check(contains(rep65::play(panel), "ReplayPlayRefused") &&
            contains(rep65::play(panel), "executed=false"),
        "play refused by name");
  check(contains(rep65::capture(panel),
                 "PhotoCaptureRefused") &&
            contains(rep65::capture(panel), "captured=false"),
        "capture refused by name");
  rep65::Bookmark duplicate;
  duplicate.id = "duplicate";
  duplicate.time_seconds = 10.0;
  duplicate.label = "Duplicate";
  check(contains(rep65::add_bookmark(&panel, duplicate),
                 "ReplayBookmarkTimeDuplicate") &&
            panel.bookmarks.size() == 2,
        "duplicate bookmark time refused by name");

  // Empty bookmarks: settings are data-layer defaults,
  // disclosed, and still drawn.
  rep65::ReplayPanel empty;
  p79::ReplayState empty_state;
  const p79::FrameStats empty_stats = frame([&] {
    result =
        p79::draw_replay(title.c_str(), &empty_state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.bookmarks_shown == 0 &&
            empty_stats.vertices > 100,
        "empty replay draws defaults, no bookmarks invented");
  p79::ReplayResult null_result =
      p79::draw_replay(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "replay null state refused by name");
}

void test_combined_frame(const reg::PanelRegistry& registry) {
  veh64::VehiclePanel vehicle = sample_vehicle();
  que64::QuestPanel quest = sample_quest();
  eco65::EcologyPanel ecology = sample_ecology();
  bui65::BuildingPanel building = sample_building();
  rep65::ReplayPanel replay = sample_replay();
  p79::VehicleState vehicle_state;
  vehicle_state.selected_id = "car";
  p79::QuestState quest_state;
  quest_state.selected_quest = "main";
  quest_state.selected_dialogue = "elder";
  p79::EcologyState ecology_state;
  ecology_state.selected_species = "pine";
  ecology_state.selected_zone = "north_slope";
  p79::BuildingState building_state;
  building_state.selected_id = "wall_north";
  p79::ReplayState replay_state;
  replay_state.preview_time = 30.0f;
  const std::string titles[5] = {
      title_of(registry, "vehicle"), title_of(registry, "quest"),
      title_of(registry, "ecology"),
      title_of(registry, "building"),
      title_of(registry, "replay")};
  int visible_panels = 0;
  std::size_t total_rows = 0;
  const auto draw_all = [&] {
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    const auto place = [](float x, float y) {
      ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
      ImGui::SetNextWindowSize(ImVec2(420.0f, 340.0f),
                               ImGuiCond_Always);
    };
    visible_panels = 0;
    total_rows = 0;
    place(0.0f, 0.0f);
    const p79::VehicleResult vehicle_result =
        p79::draw_vehicle(titles[0].c_str(), &vehicle_state,
                          &vehicle);
    visible_panels += vehicle_result.draw.visible ? 1 : 0;
    total_rows += vehicle_result.draw.rows_shown;
    place(430.0f, 0.0f);
    const p79::QuestResult quest_result = p79::draw_quest(
        titles[1].c_str(), &quest_state, &quest);
    visible_panels += quest_result.draw.visible ? 1 : 0;
    total_rows += quest_result.draw.rows_shown;
    place(860.0f, 0.0f);
    const p79::EcologyResult ecology_result =
        p79::draw_ecology(titles[2].c_str(), &ecology_state,
                          &ecology);
    visible_panels += ecology_result.draw.visible ? 1 : 0;
    total_rows += ecology_result.draw.rows_shown;
    place(0.0f, 350.0f);
    const p79::BuildingResult building_result =
        p79::draw_building(titles[3].c_str(), &building_state,
                           &building);
    visible_panels += building_result.draw.visible ? 1 : 0;
    total_rows += building_result.draw.rows_shown;
    place(430.0f, 350.0f);
    const p79::ReplayResult replay_result = p79::draw_replay(
        titles[4].c_str(), &replay_state, &replay);
    visible_panels += replay_result.draw.visible ? 1 : 0;
    total_rows += replay_result.draw.rows_shown;
    ImGui::Render();
    return p79::collect_frame_stats();
  };
  draw_all();
  const p79::FrameStats stats = draw_all();
  check(visible_panels == 5, "combined frame shows five");
  check(total_rows == 3 + 3 + 3 + 3 + 2,
        "combined frame draws rows from every panel");
  check(stats.draw_lists >= 5 && stats.vertices > 2000 &&
            stats.draw_commands >= 5,
        "combined frame submits five windows of geometry");
  check(!stats.window_open,
        "headless frame opens no real window");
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

  test_vehicle(registry);
  test_quest(registry);
  test_ecology(registry);
  test_building(registry);
  test_replay(registry);
  test_combined_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor79 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
