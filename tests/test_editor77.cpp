// Seventy-seventh cut B group: editor step 26 second
// batch of real ImGui panel rendering
// (editor_panels77) -- Blueprint / Material Editor /
// Niagara System / Landscape / Animation Blueprint
// drawn from their data layers (blueprint56,
// material56, particles57, terrain57, anim57) in a
// headless ImGui context: each panel submits real
// vertices/draw commands for real nodes/slots/
// particles/cells/states, edits through the data
// APIs change what is drawn, empty documents draw
// their named empty state, and the stub count drops
// from 55 to 50 (implemented 10 -> 15 of 65). A3
// stays unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor77.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf77/t77editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels77.h"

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
namespace bp56 = wf::editor::blueprint56;
namespace mat56 = wf::editor::material56;
namespace par57 = wf::editor::particles57;
namespace ter57 = wf::editor::terrain57;
namespace anim57 = wf::editor::anim57;

template <typename Draw>
p77::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(640.0f, 520.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p77::collect_frame_stats();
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
  check(!p77::kRealWindowVerified,
        "panels77 caliber flag false");
  check(!p77::kA3OnlineAuthorized && !p77::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p77::kRenderedCount == 5, "five rendered panels");
  check(p76::kImplementedTotal == 10,
        "panels76 implemented total still 10");
  check(p77::kImplementedTotal == 15,
        "implemented total 10+5=15");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p77::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p77::stub_remaining_count(registry) == 50,
        "stub remaining 65-15=50");
  const char* expected_ids[5] = {"node_graph",
                                 "material_graph", "particle",
                                 "terrain_brush",
                                 "anim_blueprint"};
  const char* expected_names[5] = {
      "Blueprint", "Material Editor", "Niagara System",
      "Landscape", "Animation Blueprint"};
  for (int i = 0; i < 5; ++i) {
    check(std::strcmp(p77::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p77::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "UE-style panel name");
    check(p77::is_rendered77(expected_ids[i]),
          "rendered id recognised");
    check(!win::is_implemented(expected_ids[i]) &&
              !p76::is_rendered76(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p77::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  check(!p77::is_rendered77("profiler"),
        "profiler still a stub");
  check(p77::is_rendered_any("outliner_drag") &&
            p77::is_rendered_any("selection_details") &&
            p77::is_rendered_any("node_graph") &&
            !p77::is_rendered_any("profiler"),
        "rendered-any spans all three batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p77::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the five");
  check(p77::stub_panels77(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p77::RenderedPanel& panel :
       p77::kRenderedPanels)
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
  check(win::stub_panels(registry, visibility).size() == 6,
        "window75 stub set still counts six");
  check(p76::stub_panels76(registry, visibility).size() == 6,
        "panels76 stub set counts five plus profiler");
  check(p77::stub_panels77(registry, visibility).size() == 1,
        "panels77 stub set drops to profiler only");
  check(p77::stub_panels77(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p77::rendered_visible(registry, visibility).size() ==
            5,
        "five rendered panels visible");
  const std::string description =
      p77::describe_panels77(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=15") &&
            contains(description, "rendered77=5") &&
            contains(description, "stubs_remaining=50") &&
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

bp56::NodeGraph sample_blueprint() {
  bp56::NodeGraph graph;
  bp56::GraphNode event =
      bp56::make_event_node(1, "Event BeginPlay");
  event.x = 0.0;
  event.y = 0.0;
  check(graph.add_node(event).empty(), "add event node");
  bp56::GraphNode branch = bp56::make_branch_node(2);
  branch.x = 250.0;
  branch.y = 0.0;
  check(graph.add_node(branch).empty(), "add branch node");
  bp56::GraphNode print = bp56::make_function_node(
      3, "Print",
      {{"Amount", bp56::PinDirection::Input,
        bp56::PinType::Float}});
  print.x = 250.0;
  print.y = 150.0;
  check(graph.add_node(print).empty(), "add function node");
  bp56::GraphNode amount;
  amount.id = 4;
  amount.title = "Get Amount";
  amount.kind = bp56::NodeKind::VariableGet;
  amount.pins = {{"Value", bp56::PinDirection::Output,
                  bp56::PinType::Int}};
  amount.x = 0.0;
  amount.y = 150.0;
  check(graph.add_node(amount).empty(), "add variable node");
  bp56::AiclNodeResult script = bp56::make_aicl_script_node(
      5, "scripts/door.aicl", "ASK \"open\"\n");
  check(script.ok() && script.node.script_uses_ai,
        "aicl script node uses AI");
  script.node.x = 470.0;
  script.node.y = 150.0;
  check(graph.add_node(script.node).empty(),
        "add aicl script node");
  check(graph.add_link({1, "Out", 2, "In"}).ok(),
        "link event to branch");
  check(graph.add_link({2, "True", 3, "In"}).ok(),
        "link branch to print");
  const bp56::LinkResult promoted =
      graph.add_link({4, "Value", 3, "Amount"});
  check(promoted.ok() && promoted.promoted,
        "int to float link promoted");
  return graph;
}

void test_blueprint(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "node_graph");
  bp56::NodeGraph graph = sample_blueprint();
  check(graph.validate().empty(), "sample graph validates");
  check(graph.entry_points().size() == 1 &&
            graph.entry_points()[0] == 1,
        "event is the entry point");
  // Layout helpers agree with the pin data.
  const bp56::GraphNode* branch = graph.find_node(2);
  check(branch != nullptr &&
            p77::blueprint_pin_offset(*branch, "True").x ==
                p77::kBlueprintNodeWidth &&
            p77::blueprint_pin_offset(*branch, "Nope").x < 0.0f,
        "pin offsets: output right, missing refused");
  // A3: offline policy denies, widened policy refused.
  const bp56::GraphNode* script = graph.find_node(5);
  check(script != nullptr &&
            contains(bp56::authorize_node_execution(
                         *script, wf::aicl_host::AiPolicy{}),
                     "A3=unauthorized"),
        "offline AiPolicy denies AI node by name");
  wf::aicl_host::AiPolicy widened;
  widened.online_allowed = true;
  check(script != nullptr &&
            contains(bp56::authorize_node_execution(*script,
                                                    widened),
                     "AiPolicyWideningRefused"),
        "widened AiPolicy refused, A3 not granted here");

  p77::BlueprintState state;
  state.selected_node = 2;
  p77::BlueprintResult result;
  frame([&] {
    result = p77::draw_blueprint(title.c_str(), &state,
                                 &graph);
  });
  const p77::FrameStats stats = frame([&] {
    result = p77::draw_blueprint(title.c_str(), &state,
                                 &graph);
  });
  check(result.draw.visible && result.draw.open,
        "blueprint window submitted");
  check(result.draw.rows_shown == 5,
        "blueprint draws all five nodes");
  check(result.links_shown == 3, "blueprint draws 3 links");
  check(result.pins_shown == 13, "blueprint draws 13 pins");
  check(stats.vertices > 500 && stats.draw_commands > 0 &&
            stats.indices > stats.vertices,
        "blueprint submits real geometry");

  // Moving a node through the API changes the canvas
  // the next frame draws; zoom state is honoured.
  check(graph.move_node(2, 270.0, 20.0).empty(),
        "move branch node");
  state.zoom = 0.5f;
  frame([&] {
    result = p77::draw_blueprint(title.c_str(), &state,
                                 &graph);
  });
  check(result.draw.rows_shown == 5 &&
            graph.find_node(2)->x == 270.0,
        "blueprint redraws after move at new zoom");
  // Removing a node removes its links from the canvas.
  const bp56::RemoveResult removed = graph.remove_node(4);
  check(removed.ok() && removed.removed_links == 1,
        "remove variable node drops its link");
  frame([&] {
    result = p77::draw_blueprint(title.c_str(), &state,
                                 &graph);
  });
  check(result.draw.rows_shown == 4 &&
            result.links_shown == 2,
        "blueprint redraws without removed node/link");

  bp56::NodeGraph empty;
  const p77::FrameStats empty_stats = frame([&] {
    result =
        p77::draw_blueprint(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.links_shown == 0 &&
            empty_stats.vertices > 100,
        "empty blueprint draws empty state");
  p77::BlueprintResult null_result =
      p77::draw_blueprint(title.c_str(), nullptr, &graph);
  check(contains(null_result.draw.error, "NullRefused"),
        "blueprint null state refused by name");
}

mat56::MaterialEditorDoc sample_material() {
  mat56::MaterialEditorDoc doc;
  mat56::EditorMatNode colour;
  colour.id = 1;
  colour.kind = mat56::MatNodeKind::Constant;
  colour.params.const_type = mat56::MatType::Vec3;
  colour.params.const_value = {0.8f, 0.2f, 0.1f, 1.0f};
  colour.label = "Base Colour";
  colour.x = 0.0;
  colour.y = 0.0;
  check(doc.add_node(colour).empty(), "add colour constant");
  mat56::EditorMatNode roughness;
  roughness.id = 2;
  roughness.kind = mat56::MatNodeKind::Constant;
  roughness.params.const_type = mat56::MatType::Scalar;
  roughness.params.const_value = {0.35f, 0.0f, 0.0f, 0.0f};
  roughness.label = "Roughness Value";
  roughness.x = 0.0;
  roughness.y = 120.0;
  check(doc.add_node(roughness).empty(),
        "add roughness constant");
  mat56::EditorMatNode output;
  output.id = 3;
  output.kind = mat56::MatNodeKind::PbrOutput;
  output.x = 300.0;
  output.y = 40.0;
  check(doc.add_node(output).empty(), "add pbr output");
  check(doc.connect(1, 3, 0).empty(),
        "connect base colour slot");
  check(doc.connect(2, 3, 1).empty(),
        "connect roughness slot");
  return doc;
}

void test_material(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "material_graph");
  mat56::MaterialEditorDoc doc = sample_material();
  check(doc.validate().empty(), "sample material validates");
  check(doc.output_id() == 3, "output node id");
  const std::vector<mat56::SlotInfo> slots =
      doc.input_slots(3);
  check(slots.size() == 6 && slots[0].name == "BaseColor" &&
            slots[0].connected_from == 1 &&
            slots[1].connected_from == 2 &&
            slots[2].connected_from == 0 &&
            !slots[2].required,
        "slot info: names, connections, required flags");
  const mat56::EditorMatNode* colour = doc.find_node(1);
  check(colour != nullptr &&
            contains(p77::material_param_summary(*colour),
                     "vec3"),
        "param summary names constant type");
  check(colour != nullptr &&
            p77::material_output_offset(*colour).x ==
                p77::kMaterialNodeWidth &&
            p77::material_slot_offset(*colour, 0).x < 0.0f,
        "constant has output pin, no input slots");
  const mat56::MatEvalResult eval =
      doc.evaluate(mat56::MatEvalContext{});
  check(eval.ok() && near(eval.pbr.roughness, 0.35),
        "cpu evaluation roughness from graph");

  p77::MaterialState state;
  state.selected_node = 3;
  p77::MaterialResult result;
  frame([&] {
    result = p77::draw_material_editor(title.c_str(), &state,
                                       &doc);
  });
  const p77::FrameStats stats = frame([&] {
    result = p77::draw_material_editor(title.c_str(), &state,
                                       &doc);
  });
  check(result.draw.visible && result.valid,
        "material window submitted and valid");
  check(result.draw.rows_shown == 3,
        "material draws all three nodes");
  check(result.links_shown == 2, "material draws 2 links");
  check(result.slots_shown == 6,
        "material draws 6 output slots");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "material submits real geometry");

  // Disconnecting a required slot invalidates the doc
  // and the next frame reports it instead of the PBR.
  check(doc.disconnect(3, 1).ok(), "disconnect roughness");
  check(!doc.validate().empty(),
        "missing required slot invalidates");
  frame([&] {
    result = p77::draw_material_editor(title.c_str(), &state,
                                       &doc);
  });
  check(!result.valid && result.links_shown == 1 &&
            result.slots_shown == 6,
        "material redraws invalid state by name");
  check(doc.connect(2, 3, 1).empty(), "reconnect roughness");
  frame([&] {
    result = p77::draw_material_editor(title.c_str(), &state,
                                       &doc);
  });
  check(result.valid && result.links_shown == 2,
        "material valid again after reconnect");

  mat56::MaterialEditorDoc empty;
  const p77::FrameStats empty_stats = frame([&] {
    result = p77::draw_material_editor(title.c_str(), &state,
                                       &empty);
  });
  check(result.draw.rows_shown == 0 && !result.valid &&
            empty_stats.vertices > 100,
        "empty material draws empty state, not valid");
  p77::MaterialResult null_result =
      p77::draw_material_editor(title.c_str(), nullptr, &doc);
  check(contains(null_result.draw.error, "NullRefused"),
        "material null state refused by name");
}

void test_particle(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "particle");
  par57::ParticlePanel panel;
  par57::EmitterParams params = panel.params();
  params.emission_rate = 50.0;
  params.lifetime_s = 2.0;
  params.color_curve = {{0.0, 1.0, 0.2, 0.1, 1.0},
                        {1.0, 1.0, 0.6, 0.1, 0.0}};
  check(panel.set_params(params).empty(), "set emitter params");
  check(panel.estimated_alive() == 100,
        "estimated alive rate*lifetime");
  const par57::PreviewFrame a = panel.preview_frame(0.5, 7);
  const par57::PreviewFrame b = panel.preview_frame(0.5, 7);
  check(a.ok() && a.particle_count == 100 &&
            a.label == "software_preview" && !a.real_gpu &&
            a.particles[0] == b.particles[0],
        "preview deterministic software frame");
  check(contains(panel.claim_real_gpu_preview(),
                 "RealGpuClaimRefused"),
        "gpu preview claim refused by name");
  par57::EmitterParams bad = params;
  bad.emission_rate = -1.0;
  check(contains(panel.set_params(bad), "OutOfRange") &&
            panel.params().emission_rate == 50.0,
        "invalid params refused, panel untouched");

  p77::ParticleState state;
  state.seed = 7;
  state.preview_time_s = 0.5;
  p77::ParticleResult result;
  frame([&] {
    result = p77::draw_particle_panel(title.c_str(), &state,
                                      &panel);
  });
  const p77::FrameStats stats = frame([&] {
    result = p77::draw_particle_panel(title.c_str(), &state,
                                      &panel);
  });
  check(result.draw.visible, "particle window submitted");
  check(result.draw.rows_shown == 100 &&
            result.particle_count == 100 &&
            result.requested_count == 100 &&
            !result.count_clamped && !result.truncated,
        "particle draws every preview particle");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "particle submits real geometry");

  // Playing advances the preview clock by frame delta.
  state.playing = true;
  const double before = state.preview_time_s;
  frame([&] {
    result = p77::draw_particle_panel(title.c_str(), &state,
                                      &panel);
  });
  check(state.preview_time_s > before,
        "playing advances preview time");
  state.playing = false;

  // Zero rate is the honest empty state.
  params.emission_rate = 0.0;
  check(panel.set_params(params).empty(), "zero emission rate");
  const p77::FrameStats empty_stats = frame([&] {
    result = p77::draw_particle_panel(title.c_str(), &state,
                                      &panel);
  });
  check(result.draw.rows_shown == 0 &&
            result.particle_count == 0 &&
            empty_stats.vertices > 100,
        "zero-rate particle draws empty state");

  // Huge rate clamps at the data cap and the draw cap,
  // both disclosed in the result.
  params.emission_rate = par57::kMaxEmissionRate;
  params.lifetime_s = par57::kMaxLifetimeS;
  check(panel.set_params(params).empty(), "max emission rate");
  frame([&] {
    result = p77::draw_particle_panel(title.c_str(), &state,
                                      &panel);
  });
  check(result.count_clamped &&
            result.particle_count ==
                par57::kMaxPreviewParticles &&
            result.requested_count > result.particle_count &&
            result.truncated &&
            result.draw.rows_shown == p77::kMaxDrawnParticles,
        "clamped preview disclosed, draw capped");
  p77::ParticleResult null_result =
      p77::draw_particle_panel(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "particle null state refused by name");
}

void test_terrain(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "terrain_brush");
  ter57::TerrainBrushDoc doc;
  p77::TerrainState state;
  p77::TerrainResult result;
  const p77::FrameStats empty_stats = frame([&] {
    result =
        p77::draw_terrain_brush(title.c_str(), &state, &doc);
  });
  check(result.draw.visible && result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "uninitialized terrain draws empty state");

  check(doc.init(16, 12, 2).empty(), "init terrain grid");
  bool seeded = true;
  for (std::size_t y = 0; y < doc.height(); ++y)
    for (std::size_t x = 0; x < doc.width(); ++x)
      seeded = doc.set_height_at(
                       x, y, static_cast<double>(x) * 0.5 -
                                 static_cast<double>(y) * 0.25)
                       .empty() &&
                   seeded;
  check(seeded, "seed height grid");
  state.centre_x = 8.0;
  state.centre_y = 6.0;
  state.brush.mode = ter57::BrushMode::Raise;
  state.brush.radius_cells = 3.0;
  state.brush.strength = 2.0;
  const double centre_before = doc.height_at(8, 6);
  const ter57::StrokeResult stroke =
      p77::apply_terrain_brush(&state, &doc);
  check(stroke.ok() && stroke.affected_cells > 0 &&
            doc.height_at(8, 6) > centre_before &&
            contains(state.last_stroke, "cells affected"),
        "apply brush raises centre, report recorded");
  check(doc.undo_depth() == 1, "stroke pushed undo entry");
  frame([&] {
    result =
        p77::draw_terrain_brush(title.c_str(), &state, &doc);
  });
  const p77::FrameStats stats = frame([&] {
    result =
        p77::draw_terrain_brush(title.c_str(), &state, &doc);
  });
  check(result.draw.rows_shown == 16 * 12 &&
            result.step == 1 && result.max_height >
                                      result.min_height,
        "terrain preview draws every cell with real range");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "terrain submits real geometry");

  // Undo restores the exact pre-stroke height; redo
  // reapplies it. Weight preview draws the same cells.
  const double centre_after = doc.height_at(8, 6);
  check(p77::undo_terrain_brush(&state, &doc).error.empty() &&
            doc.height_at(8, 6) == centre_before,
        "undo restores exact height");
  check(p77::redo_terrain_brush(&state, &doc).error.empty() &&
            doc.height_at(8, 6) == centre_after,
        "redo reapplies exact height");
  state.show_weight = true;
  frame([&] {
    result =
        p77::draw_terrain_brush(title.c_str(), &state, &doc);
  });
  check(result.draw.rows_shown == 16 * 12,
        "weight preview draws every cell");
  state.show_weight = false;

  // Invalid brush settings are refused by name.
  state.brush.radius_cells = 0.0;
  check(contains(ter57::TerrainBrushDoc::validate_settings(
                     state.brush, doc.layers()),
                 "RadiusInvalid"),
        "zero radius refused by name");
  check(!p77::apply_terrain_brush(&state, &doc).ok(),
        "invalid stroke refused");
  state.brush.radius_cells = 3.0;

  // Large grids downsample with the step disclosed.
  ter57::TerrainBrushDoc big;
  check(big.init(128, 128, 1).empty(), "init large grid");
  frame([&] {
    result =
        p77::draw_terrain_brush(title.c_str(), &state, &big);
  });
  check(result.step == 2 && result.draw.rows_shown == 64 * 64,
        "large grid preview downsamples by step 2");
  p77::TerrainResult null_result =
      p77::draw_terrain_brush(title.c_str(), nullptr, &doc);
  check(contains(null_result.draw.error, "NullRefused"),
        "terrain null state refused by name");
}

anim57::AnimBlueprint sample_anim() {
  anim57::AnimBlueprint blueprint;
  check(blueprint.declare_parameter("speed", 0.0).empty(),
        "declare speed parameter");
  check(blueprint
            .add_state({1, "Idle", {{"idle_clip", 1.0}}})
            .empty(),
        "add idle state");
  check(blueprint
            .add_state({2, "Run", {{"run_clip", 3.0},
                                   {"run_lean", 1.0}}})
            .empty(),
        "add run state");
  check(blueprint
            .add_state({3, "Jump", {{"jump_clip", 1.0}}})
            .empty(),
        "add jump state");
  check(blueprint
            .add_state({4, "Orphan", {{"orphan_clip", 1.0}}})
            .empty(),
        "add orphan state");
  anim57::AnimTransition to_run;
  to_run.id = 1;
  to_run.from = 1;
  to_run.to = 2;
  to_run.condition = {"speed", anim57::CompareOp::Greater,
                      1.0, 1e-6};
  to_run.priority = 0;
  to_run.blend_duration_s = 0.4;
  check(blueprint.add_transition(to_run).empty(),
        "add idle to run transition");
  anim57::AnimTransition to_idle;
  to_idle.id = 2;
  to_idle.from = 2;
  to_idle.to = 1;
  to_idle.condition = {"speed",
                       anim57::CompareOp::LessEqual, 1.0,
                       1e-6};
  to_idle.priority = 0;
  to_idle.blend_duration_s = 0.25;
  check(blueprint.add_transition(to_idle).empty(),
        "add run to idle transition");
  anim57::AnimTransition to_jump;
  to_jump.id = 3;
  to_jump.from = 2;
  to_jump.to = 3;
  to_jump.condition = {"speed", anim57::CompareOp::Greater,
                       5.0, 1e-6};
  to_jump.priority = 1;
  to_jump.blend_duration_s = 0.2;
  check(blueprint.add_transition(to_jump).empty(),
        "add run to jump transition");
  check(blueprint.set_entry_state(1).empty(),
        "set entry state");
  return blueprint;
}

void test_anim(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "anim_blueprint");
  anim57::AnimBlueprint blueprint = sample_anim();
  const anim57::UnreachableReport unreachable =
      blueprint.unreachable_states();
  check(unreachable.ok() &&
            unreachable.state_names.size() == 1 &&
            unreachable.state_names[0] == "Orphan",
        "orphan state unreachable by name");
  const std::map<std::string, double> run_weights =
      blueprint.state_clip_weights(2);
  check(run_weights.size() == 2 &&
            near(run_weights.at("run_clip"), 0.75),
        "clip weights normalised");
  check(p77::anim_state_offset(0).x <
            p77::anim_state_offset(1).x &&
            p77::anim_state_offset(3).y >
                p77::anim_state_offset(0).y,
        "state layout grid deterministic");

  p77::AnimState77 state;
  state.selected_state = 1;
  p77::AnimResult result;
  frame([&] {
    result = p77::draw_anim_blueprint(title.c_str(), &state,
                                      &blueprint);
  });
  const p77::FrameStats stats = frame([&] {
    result = p77::draw_anim_blueprint(title.c_str(), &state,
                                      &blueprint);
  });
  check(result.draw.visible, "anim window submitted");
  check(result.draw.rows_shown == 4,
        "anim draws all four states");
  check(result.transitions_shown == 3,
        "anim draws 3 transition arrows");
  check(result.parameters_shown == 1,
        "anim draws speed parameter");
  check(result.unreachable_shown == 1,
        "anim marks one unreachable state");
  check(stats.vertices > 500 && stats.draw_commands > 0,
        "anim submits real geometry");

  // Parameter change plus advance starts the blend;
  // weights sum to 1 mid-blend and settle in Run.
  check(blueprint.set_parameter("speed", 2.0).empty(),
        "set speed parameter");
  const anim57::AdvanceResult started =
      blueprint.advance(0.1);
  check(started.ok() && started.transitioned &&
            started.blending && blueprint.blending(),
        "advance starts idle to run blend");
  double weight_sum = 0.0;
  for (const auto& [id, w] :
       blueprint.current_state_weights()) {
    (void)id;
    weight_sum += w;
  }
  check(near(weight_sum, 1.0), "blend weights sum to 1");
  frame([&] {
    result = p77::draw_anim_blueprint(title.c_str(), &state,
                                      &blueprint);
  });
  check(result.draw.rows_shown == 4,
        "anim redraws mid-blend");
  const anim57::AdvanceResult settled =
      blueprint.advance(0.31);
  check(settled.ok() && !blueprint.blending() &&
            blueprint.current_state() == 2,
        "blend settles in run state");
  // Illegal forced move refused by name, machine stays.
  const anim57::AdvanceResult illegal =
      blueprint.force_transition(4);
  check(contains(illegal.error, "IllegalTransition") &&
            blueprint.current_state() == 2,
        "illegal transition refused by name");
  // Playing advances by frame delta: speed back to 0
  // starts the run to idle blend.
  check(blueprint.set_parameter("speed", 0.0).empty(),
        "speed back to zero");
  state.playing = true;
  frame([&] {
    result = p77::draw_anim_blueprint(title.c_str(), &state,
                                      &blueprint);
  });
  check(blueprint.blending(),
        "playing advances into run to idle blend");
  state.playing = false;
  check(blueprint.reset().empty() &&
            blueprint.current_state() == 1 &&
            !blueprint.blending(),
        "reset returns to entry state");

  anim57::AnimBlueprint empty;
  const p77::FrameStats empty_stats = frame([&] {
    result = p77::draw_anim_blueprint(title.c_str(), &state,
                                      &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.transitions_shown == 0 &&
            empty_stats.vertices > 100,
        "empty anim blueprint draws empty state");
  p77::AnimResult null_result =
      p77::draw_anim_blueprint(title.c_str(), nullptr,
                               &blueprint);
  check(contains(null_result.draw.error, "NullRefused"),
        "anim null state refused by name");
}

void test_combined_frame(const reg::PanelRegistry& registry) {
  bp56::NodeGraph graph = sample_blueprint();
  mat56::MaterialEditorDoc doc = sample_material();
  par57::ParticlePanel panel;
  ter57::TerrainBrushDoc terrain;
  check(terrain.init(8, 8, 1).empty(), "combined terrain");
  anim57::AnimBlueprint blueprint = sample_anim();
  p77::BlueprintState blueprint_state;
  p77::MaterialState material_state;
  p77::ParticleState particle_state;
  p77::TerrainState terrain_state;
  p77::AnimState77 anim_state;
  const std::string titles[5] = {
      title_of(registry, "node_graph"),
      title_of(registry, "material_graph"),
      title_of(registry, "particle"),
      title_of(registry, "terrain_brush"),
      title_of(registry, "anim_blueprint")};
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
    const p77::BlueprintResult blueprint_result =
        p77::draw_blueprint(titles[0].c_str(),
                            &blueprint_state, &graph);
    visible_panels += blueprint_result.draw.visible ? 1 : 0;
    total_rows += blueprint_result.draw.rows_shown;
    place(430.0f, 0.0f);
    const p77::MaterialResult material_result =
        p77::draw_material_editor(titles[1].c_str(),
                                  &material_state, &doc);
    visible_panels += material_result.draw.visible ? 1 : 0;
    total_rows += material_result.draw.rows_shown;
    place(860.0f, 0.0f);
    const p77::ParticleResult particle_result =
        p77::draw_particle_panel(titles[2].c_str(),
                                 &particle_state, &panel);
    visible_panels += particle_result.draw.visible ? 1 : 0;
    total_rows += particle_result.draw.rows_shown;
    place(0.0f, 350.0f);
    const p77::TerrainResult terrain_result =
        p77::draw_terrain_brush(titles[3].c_str(),
                                &terrain_state, &terrain);
    visible_panels += terrain_result.draw.visible ? 1 : 0;
    total_rows += terrain_result.draw.rows_shown;
    place(430.0f, 350.0f);
    const p77::AnimResult anim_result =
        p77::draw_anim_blueprint(titles[4].c_str(),
                                 &anim_state, &blueprint);
    visible_panels += anim_result.draw.visible ? 1 : 0;
    total_rows += anim_result.draw.rows_shown;
    ImGui::Render();
    return p77::collect_frame_stats();
  };
  draw_all();
  const p77::FrameStats stats = draw_all();
  check(visible_panels == 5, "combined frame shows five");
  check(total_rows >= 5 + 3 + 64 + 4,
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

  test_blueprint(registry);
  test_material(registry);
  test_particle(registry);
  test_terrain(registry);
  test_anim(registry);
  test_combined_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor77 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
