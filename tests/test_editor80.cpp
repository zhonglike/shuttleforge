// Eightieth cut B group: editor step 29 fifth batch
// of real ImGui panel rendering (editor_panels80) --
// Character Skeleton / Cloth / Rope / Destruction /
// World Streaming / PCG Scatter drawn from their data
// layers (character66, cloth66, destruction66,
// streaming67, pcg67) in a headless ImGui context:
// each panel submits real vertices/draw commands for
// real rows, edits through the data APIs change what
// is drawn, refusals are named and leave documents
// untouched, empty documents draw their named empty
// state, and the stub count drops from 40 to 35
// (implemented 25 -> 30 of 65). Honest caliber kept:
// character posed=false, cloth simulated=false,
// destruction fractured=false, streaming
// streamed=false, pcg generated=false. A3 stays
// unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering and real clicks NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor80.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf80/t80editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels80.h"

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
namespace p80 = wf::editor::panels80;
namespace cha66 = wf::editor::character66;
namespace clo66 = wf::editor::cloth66;
namespace des66 = wf::editor::destruction66;
namespace str67 = wf::editor::streaming67;
namespace pcg67 = wf::editor::pcg67;

template <typename Draw>
p80::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p80::collect_frame_stats();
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
  check(!p80::kRealWindowVerified,
        "panels80 caliber flag false");
  check(!p80::kA3OnlineAuthorized && !p80::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p80::kRenderedCount == 5, "five rendered panels");
  check(p76::kImplementedTotal == 10,
        "panels76 implemented total still 10");
  check(p77::kImplementedTotal == 15,
        "panels77 implemented total still 15");
  check(p78::kImplementedTotal == 20,
        "panels78 implemented total still 20");
  check(p79::kImplementedTotal == 25,
        "panels79 implemented total still 25");
  check(p80::kImplementedTotal == 30,
        "implemented total 25+5=30");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p80::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p80::stub_remaining_count(registry) == 35,
        "stub remaining 65-30=35");
  check(p79::stub_remaining_count(registry) == 40,
        "panels79 stub count still 40 on its own caliber");
  const char* expected_ids[5] = {"character_skeleton",
                                 "cloth", "destruction",
                                 "streaming", "pcg"};
  const char* expected_names[5] = {
      "Character Skeleton", "Cloth / Rope", "Destruction",
      "World Streaming", "PCG Scatter"};
  for (int i = 0; i < 5; ++i) {
    check(std::strcmp(p80::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p80::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p80::is_rendered80(expected_ids[i]),
          "rendered id recognised");
    check(!p79::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p80::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  check(!p80::is_rendered80("profiler"),
        "profiler still a stub");
  check(p80::is_rendered_any("outliner_drag") &&
            p80::is_rendered_any("selection_details") &&
            p80::is_rendered_any("node_graph") &&
            p80::is_rendered_any("lighting") &&
            p80::is_rendered_any("vehicle") &&
            p80::is_rendered_any("character_skeleton") &&
            p80::is_rendered_any("pcg") &&
            !p80::is_rendered_any("profiler"),
        "rendered-any spans all six batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p80::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the five");
  check(p80::stub_panels80(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p80::RenderedPanel& panel :
       p80::kRenderedPanels)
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
  check(p79::stub_panels79(registry, visibility).size() == 6,
        "panels79 stub set counts five plus profiler");
  check(p80::stub_panels80(registry, visibility).size() == 1,
        "panels80 stub set drops to profiler only");
  check(p80::stub_panels80(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p80::rendered_visible(registry, visibility).size() ==
            5,
        "five rendered panels visible");
  const std::string description =
      p80::describe_panels80(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=30") &&
            contains(description, "rendered80=5") &&
            contains(description, "stubs_remaining=35") &&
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

cha66::CharacterPanel sample_character() {
  cha66::CharacterPanel panel;
  cha66::Bone root;
  root.id = "root";
  root.kind = cha66::BoneKind::Root;
  root.length_m = 0.3f;
  root.offset_y_m = 0.0f;
  check(cha66::add_bone(&panel, root).empty(),
        "add root bone");
  cha66::Bone spine;
  spine.id = "spine";
  spine.parent_id = "root";
  spine.kind = cha66::BoneKind::Spine;
  spine.length_m = 0.3f;
  check(cha66::add_bone(&panel, spine).empty(),
        "add spine bone");
  cha66::Bone arm;
  arm.id = "arm_l";
  arm.parent_id = "spine";
  arm.kind = cha66::BoneKind::Limb;
  check(cha66::add_bone(&panel, arm).empty(),
        "add arm bone");
  cha66::Bone hand;
  hand.id = "hand_l";
  hand.parent_id = "arm_l";
  hand.kind = cha66::BoneKind::Limb;
  hand.length_m = 0.25f;
  check(cha66::add_bone(&panel, hand).empty(),
        "add hand bone");
  cha66::Bone finger;
  finger.id = "finger_l";
  finger.parent_id = "hand_l";
  finger.kind = cha66::BoneKind::Finger;
  finger.length_m = 0.08f;
  check(cha66::add_bone(&panel, finger).empty(),
        "add finger bone");
  cha66::SkinVertex vertex;
  vertex.id = "vertex_arm";
  vertex.influences = {{"arm_l", 0.6f}, {"hand_l", 0.4f}};
  check(cha66::add_skin_vertex(&panel, vertex).empty(),
        "add skin vertex");
  cha66::SkinVertex root_vertex;
  root_vertex.id = "vertex_root";
  root_vertex.influences = {{"root", 1.0f}};
  check(cha66::add_skin_vertex(&panel, root_vertex).empty(),
        "add root skin vertex");
  cha66::IkChain chain;
  chain.id = "ik_arm";
  chain.root_bone_id = "spine";
  chain.end_bone_id = "hand_l";
  check(cha66::add_ik_chain(&panel, chain).empty(),
        "add IK chain");
  return panel;
}

void test_character(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "character_skeleton");
  cha66::CharacterPanel panel = sample_character();
  p80::CharacterState state;
  state.selected_bone = "arm_l";
  state.selected_vertex = "vertex_arm";
  state.selected_chain = "ik_arm";
  p80::CharacterResult result;
  const p80::FrameStats stats = frame([&] {
    result = p80::draw_character_skeleton(title.c_str(),
                                          &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "character window visible");
  check(result.bones_shown == 5 &&
            result.skin_vertices_shown == 2 &&
            result.ik_chains_shown == 1 &&
            result.draw.rows_shown == 8,
        "bone, skin vertex and IK rows");
  check(result.influences_shown == 3,
        "skin influences counted");
  check(result.max_depth_shown == 4,
        "hierarchy depth shown");
  check(!result.posed, "posed=false caliber");
  check(result.validation_error.empty(),
        "character validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "character submits geometry");
  const cha66::CharacterReport report =
      cha66::report_character(panel);
  check(report.ok() && report.root_bone_id == "root" &&
            report.max_depth == 4 && report.leaf_count == 1 &&
            report.total_influences == 3 && !report.posed,
        "character report from data layer");

  // Transactional edit + named refusals.
  cha66::Bone edit = *panel.find_bone("arm_l");
  edit.length_m = 0.45f;
  check(cha66::update_bone(&panel, edit).empty() &&
            near(panel.find_bone("arm_l")->length_m, 0.45),
        "valid bone edit applies");
  cha66::Bone finger_edit = *panel.find_bone("finger_l");
  finger_edit.length_m = 0.5f;  // finger cap is 0.2 m
  const std::string refused =
      cha66::update_bone(&panel, finger_edit);
  check(contains(refused, "CharacterBoneLengthOverKindCap") &&
            near(panel.find_bone("finger_l")->length_m, 0.08),
        "over-cap edit refused by name, panel intact");
  check(contains(cha66::remove_bone(&panel, "spine"),
                 "CharacterBoneInUseByChild"),
        "removing parent bone refused by name");
  check(contains(cha66::add_bone(&panel, panel.bones[0]),
                 "CharacterBoneIdDuplicate"),
        "duplicate bone refused by name");
  check(contains(cha66::pose(panel),
                 "CharacterPoseRefused") &&
            contains(cha66::pose(panel), "posed=false"),
        "pose refused by name");
  frame([&] {
    result = p80::draw_character_skeleton(title.c_str(),
                                          &state, &panel);
  });
  check(result.draw.rows_shown == 8,
        "rows unchanged after refusals");

  // State change: a prop bone appears as a sixth row.
  cha66::Bone prop;
  prop.id = "prop_hat";
  prop.parent_id = "spine";
  prop.kind = cha66::BoneKind::Prop;
  prop.length_m = 0.2f;
  check(cha66::add_bone(&panel, prop).empty(),
        "add prop bone");
  frame([&] {
    result = p80::draw_character_skeleton(title.c_str(),
                                          &state, &panel);
  });
  check(result.bones_shown == 6 &&
            result.draw.rows_shown == 9,
        "six bones after add");

  cha66::CharacterPanel empty;
  const p80::FrameStats empty_stats = frame([&] {
    result = p80::draw_character_skeleton(title.c_str(),
                                          &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty character draws named empty state");
  p80::CharacterResult null_result =
      p80::draw_character_skeleton(title.c_str(), nullptr,
                                   &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "character null state refused by name");
}

clo66::ClothPanel sample_cloth() {
  clo66::ClothPanel panel;
  const auto particle = [&](const char* id, float x, float y,
                            bool pinned) {
    clo66::Particle entry;
    entry.id = id;
    entry.x_m = x;
    entry.y_m = y;
    entry.pinned = pinned;
    check(clo66::add_particle(&panel, entry).empty(),
          "add cloth particle");
  };
  particle("p1", 0.0f, 1.0f, true);
  particle("p2", 0.25f, 1.0f, false);
  particle("p3", 0.5f, 1.0f, false);
  particle("p4", 0.25f, 0.75f, false);
  const auto constraint = [&](const char* id, const char* a,
                              const char* b) {
    clo66::Constraint entry;
    entry.id = id;
    entry.a_id = a;
    entry.b_id = b;
    entry.rest_length_m = 0.25f;
    check(clo66::add_constraint(&panel, entry).empty(),
          "add cloth constraint");
  };
  constraint("c1", "p1", "p2");
  constraint("c2", "p2", "p3");
  constraint("c3", "p2", "p4");
  clo66::Anchor anchor;
  anchor.id = "a1";
  anchor.particle_id = "p1";
  anchor.x_m = 0.0f;
  anchor.y_m = 1.0f;
  check(clo66::add_anchor(&panel, anchor).empty(),
        "add cloth anchor");
  return panel;
}

void test_cloth(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "cloth");
  clo66::ClothPanel panel = sample_cloth();
  p80::ClothState state;
  state.selected_particle = "p2";
  state.selected_constraint = "c1";
  state.selected_anchor = "a1";
  p80::ClothResult result;
  const p80::FrameStats stats = frame([&] {
    result = p80::draw_cloth(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "cloth window visible");
  check(result.particles_shown == 4 &&
            result.constraints_shown == 3 &&
            result.anchors_shown == 1 &&
            result.draw.rows_shown == 8,
        "particle, constraint and anchor rows");
  check(result.pinned_shown == 1, "one pinned particle");
  check(!result.simulated, "simulated=false caliber");
  check(result.validation_error.empty(),
        "cloth validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "cloth submits geometry");
  const clo66::ClothReport report =
      clo66::report_cloth(panel);
  check(report.ok() && report.pinned_count == 1 &&
            near(report.total_mass_kg, 0.4) &&
            near(report.total_rest_length_m, 0.75) &&
            !report.simulated,
        "cloth report from data layer");

  // Transactional edit + named refusals.
  clo66::ClothSettings settings = panel.settings;
  settings.gravity_mps2 = -5.0f;
  check(clo66::set_settings(&panel, settings).empty() &&
            near(panel.settings.gravity_mps2, -5.0),
        "valid settings edit applies");
  settings.wind.speed_mps = 0.0f;  // gustiness stays 0.2
  const std::string refused =
      clo66::set_settings(&panel, settings);
  check(contains(refused, "ClothWindGustWithoutSpeed") &&
            near(panel.settings.wind.speed_mps, 3.0),
        "gust without speed refused by name, panel intact");
  check(contains(clo66::remove_particle(&panel, "p2"),
                 "ClothParticleInUseByConstraint"),
        "removing constrained particle refused by name");
  check(contains(clo66::simulate(panel),
                 "ClothSimulateRefused") &&
            contains(clo66::simulate(panel),
                     "simulated=false"),
        "simulate refused by name");
  frame([&] {
    result = p80::draw_cloth(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 8,
        "rows unchanged after refusals");

  clo66::Particle extra;
  extra.id = "p5";
  extra.x_m = 0.75f;
  check(clo66::add_particle(&panel, extra).empty(),
        "add fifth particle");
  frame([&] {
    result = p80::draw_cloth(title.c_str(), &state, &panel);
  });
  check(result.particles_shown == 5,
        "five particles after add");

  clo66::ClothPanel empty;
  const p80::FrameStats empty_stats = frame([&] {
    result = p80::draw_cloth(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty cloth draws named empty state with "
        "default settings");
  p80::ClothResult null_result =
      p80::draw_cloth(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "cloth null state refused by name");
}

des66::DestructionPanel sample_destruction() {
  des66::DestructionPanel panel;
  des66::Fragment crate;
  crate.id = "crate";
  crate.material = des66::Material::Wood;
  crate.volume_m3 = 0.1f;
  crate.mass_kg = 60.0f;  // 600 kg/m3, wood band
  check(des66::add_fragment(&panel, crate).empty(),
        "add crate fragment");
  des66::Fragment lid;
  lid.id = "lid";
  lid.parent_id = "crate";
  lid.material = des66::Material::Wood;
  lid.volume_m3 = 0.05f;
  lid.mass_kg = 30.0f;
  check(des66::add_fragment(&panel, lid).empty(),
        "add lid fragment");
  des66::Fragment barrel;
  barrel.id = "barrel";
  barrel.material = des66::Material::Stone;
  barrel.volume_m3 = 0.2f;
  barrel.mass_kg = 500.0f;  // 2500 kg/m3, stone band
  check(des66::add_fragment(&panel, barrel).empty(),
        "add barrel fragment");
  des66::Fragment pane;
  pane.id = "pane";
  pane.material = des66::Material::Glass;
  pane.volume_m3 = 0.02f;
  pane.mass_kg = 50.0f;  // 2500 kg/m3, glass band
  check(des66::add_fragment(&panel, pane).empty(),
        "add pane fragment");
  des66::Connection conn1;
  conn1.id = "conn_crate_barrel";
  conn1.a_id = "crate";
  conn1.b_id = "barrel";
  conn1.strength_n = 800.0f;
  conn1.break_impulse_ns = 400.0f;
  check(des66::add_connection(&panel, conn1).empty(),
        "add crate-barrel connection");
  des66::Connection conn2;
  conn2.id = "conn_barrel_pane";
  conn2.a_id = "barrel";
  conn2.b_id = "pane";
  conn2.strength_n = 300.0f;
  conn2.break_impulse_ns = 200.0f;
  check(des66::add_connection(&panel, conn2).empty(),
        "add barrel-pane connection");
  des66::Trigger trigger;
  trigger.id = "trigger_barrel";
  trigger.fragment_id = "barrel";
  trigger.threshold_impulse_ns = 150.0f;  // under weakest 200
  trigger.damage_multiplier = 1.5f;
  check(des66::add_trigger(&panel, trigger).empty(),
        "add barrel trigger");
  return panel;
}

void test_destruction(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "destruction");
  des66::DestructionPanel panel = sample_destruction();
  p80::DestructionState state;
  state.selected_fragment = "crate";
  state.selected_connection = "conn_barrel_pane";
  state.selected_trigger = "trigger_barrel";
  p80::DestructionResult result;
  const p80::FrameStats stats = frame([&] {
    result =
        p80::draw_destruction(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "destruction window visible");
  check(result.fragments_shown == 4 &&
            result.connections_shown == 2 &&
            result.triggers_shown == 1 &&
            result.draw.rows_shown == 7,
        "fragment, connection and trigger rows");
  check(result.roots_shown == 3, "three root fragments");
  check(result.weakest_connection_id == "conn_barrel_pane" &&
            near(result.weakest_strength_n, 300.0),
        "weakest connection shown");
  check(!result.fractured, "fractured=false caliber");
  check(result.validation_error.empty(),
        "destruction validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "destruction submits geometry");
  const des66::DestructionReport report =
      des66::report_destruction(panel);
  check(report.ok() && report.root_count == 3 &&
            report.max_depth == 1 &&
            near(report.total_mass_kg, 640.0) &&
            !report.fractured,
        "destruction report from data layer");
  check(des66::validate_fragment(p80::default_fragment(
            "probe", des66::Material::Metal))
            .empty(),
        "default fragment validates in its band");

  // Transactional edit + named refusals.
  des66::Fragment edit = *panel.find_fragment("crate");
  edit.mass_kg = 70.0f;  // 700 kg/m3, still wood band
  check(des66::update_fragment(&panel, edit).empty() &&
            near(panel.find_fragment("crate")->mass_kg, 70.0),
        "valid fragment edit applies");
  edit.mass_kg = 200.0f;  // 2000 kg/m3, outside wood band
  const std::string refused =
      des66::update_fragment(&panel, edit);
  check(contains(refused,
                 "DestructionDensityOutsideMaterialBand") &&
            near(panel.find_fragment("crate")->mass_kg, 70.0),
        "density edit refused by name, panel intact");
  check(contains(des66::remove_fragment(&panel, "crate"),
                 "DestructionFragmentInUseByChild"),
        "removing parent fragment refused by name");
  des66::DestructionSettings settings = panel.settings;
  settings.max_debris_count = 2;  // four fragments authored
  check(contains(des66::set_settings(&panel, settings),
                 "DestructionDebrisOverCap") &&
            panel.settings.max_debris_count == 256,
        "debris cap under fragments refused by name");
  check(contains(des66::fracture(panel),
                 "DestructionFractureRefused") &&
            contains(des66::fracture(panel),
                     "fractured=false"),
        "fracture refused by name");
  frame([&] {
    result =
        p80::draw_destruction(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 7,
        "rows unchanged after refusals");

  des66::DestructionPanel empty;
  const p80::FrameStats empty_stats = frame([&] {
    result =
        p80::draw_destruction(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty destruction draws named empty state with "
        "default settings");
  p80::DestructionResult null_result =
      p80::draw_destruction(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "destruction null state refused by name");
}

str67::StreamingPanel sample_streaming() {
  str67::StreamingPanel panel;
  const auto chunk = [&](const char* id, int grid_x,
                         int grid_z, str67::ChunkKind kind,
                         std::uint64_t mib, bool pinned) {
    str67::Chunk entry;
    entry.id = id;
    entry.grid_x = grid_x;
    entry.grid_z = grid_z;
    entry.kind = kind;
    entry.memory_bytes = mib * 1048576ull;
    entry.pinned = pinned;
    check(str67::add_chunk(&panel, entry).empty(),
          "add streaming chunk");
  };
  chunk("chunk_home", 0, 0, str67::ChunkKind::Terrain, 4,
        true);
  chunk("chunk_east", 1, 0, str67::ChunkKind::City, 8,
        false);
  chunk("chunk_north", 0, 1, str67::ChunkKind::Vegetation,
        2, false);
  chunk("chunk_far", 10, 10, str67::ChunkKind::Interior, 16,
        false);
  const auto hlod = [&](const char* id, int level, float min_d,
                        float max_d, float detail, int merge) {
    str67::HlodLevel entry;
    entry.id = id;
    entry.level = level;
    entry.min_distance_m = min_d;
    entry.max_distance_m = max_d;
    entry.detail_ratio = detail;
    entry.merge_group_chunks = merge;
    check(str67::add_hlod_level(&panel, entry).empty(),
          "add HLOD level");
  };
  hlod("hlod0", 0, 0.0f, 256.0f, 1.0f, 1);
  hlod("hlod1", 1, 256.0f, 512.0f, 0.5f, 4);
  hlod("hlod2", 2, 512.0f, 1024.0f, 0.25f, 16);
  return panel;
}

void test_streaming(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "streaming");
  str67::StreamingPanel panel = sample_streaming();
  p80::StreamingState state;
  state.selected_chunk = "chunk_east";
  state.selected_hlod = "hlod1";
  p80::StreamingResult result;
  const p80::FrameStats stats = frame([&] {
    result =
        p80::draw_streaming(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "streaming window visible");
  check(result.chunks_shown == 4 &&
            result.hlod_levels_shown == 3 &&
            result.draw.rows_shown == 7,
        "chunk and HLOD rows");
  check(result.pinned_shown == 1, "one pinned chunk");
  check(result.estimate_ok &&
            result.resident_estimate_chunks == 3 &&
            result.resident_estimate_bytes ==
                14ull * 1048576ull,
        "resident estimate from viewer at origin");
  check(!result.streamed, "streamed=false caliber");
  check(result.validation_error.empty(),
        "streaming validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "streaming submits geometry");
  const str67::StreamingReport report =
      str67::report_streaming(panel);
  check(report.ok() && report.pinned_count == 1 &&
            near(report.load_radius_m, 512.0) &&
            near(report.unload_radius_m, 576.0) &&
            !report.streamed,
        "streaming report from data layer");
  const str67::HlodLevel* classified =
      str67::classify_hlod(panel, 300.0f);
  check(classified != nullptr && classified->id == "hlod1",
        "HLOD classification lookup");

  // Transactional edit + named refusals.
  str67::Chunk edit = *panel.find_chunk("chunk_east");
  edit.priority = 90;
  check(str67::update_chunk(&panel, edit).empty() &&
            panel.find_chunk("chunk_east")->priority == 90,
        "valid chunk edit applies");
  edit.grid_x = 0;
  edit.grid_z = 0;  // chunk_home's cell
  const std::string refused =
      str67::update_chunk(&panel, edit);
  check(contains(refused, "StreamingChunkCellDuplicate") &&
            panel.find_chunk("chunk_east")->grid_x == 1,
        "duplicate cell refused by name, panel intact");
  check(contains(str67::remove_hlod_level(&panel, "hlod0"),
                 "StreamingHlodRemoveLeavesGap"),
        "removing base HLOD refused by name");
  // Over-budget estimate is named, never truncated.
  str67::StreamingSettings tight = panel.settings;
  tight.max_resident_chunks = 2;
  check(str67::set_settings(&panel, tight).empty(),
        "tight resident budget settings apply");
  const str67::ResidentEstimate over =
      str67::estimate_resident(panel, 0.0f, 0.0f);
  check(contains(over.error,
                 "StreamingResidentOverChunkBudget") &&
            over.resident_chunks == 3 && !over.streamed,
        "over-budget estimate refused by name in full");
  frame([&] {
    result =
        p80::draw_streaming(title.c_str(), &state, &panel);
  });
  check(!result.estimate_ok &&
            result.resident_estimate_chunks == 3,
        "drawn estimate shows over-budget refusal");
  tight.max_resident_chunks = 128;
  check(str67::set_settings(&panel, tight).empty(),
        "resident budget restored");
  check(contains(str67::stream(panel),
                 "StreamingStreamRefused") &&
            contains(str67::stream(panel), "streamed=false"),
        "stream refused by name");
  frame([&] {
    result =
        p80::draw_streaming(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 7 && result.estimate_ok,
        "rows unchanged after refusals");

  str67::StreamingPanel empty;
  const p80::FrameStats empty_stats = frame([&] {
    result =
        p80::draw_streaming(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.resident_estimate_chunks == 0 &&
            empty_stats.vertices > 100,
        "empty streaming draws named empty state with "
        "default settings");
  p80::StreamingResult null_result =
      p80::draw_streaming(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "streaming null state refused by name");
}

pcg67::PcgPanel sample_pcg() {
  pcg67::PcgPanel panel;
  pcg67::Rule trees;
  trees.id = "rule_trees";
  trees.asset_id = "tree";
  trees.kind = pcg67::RuleKind::Scatter;
  trees.density_per_m2 = 0.01f;  // 100 candidates on 100x100
  trees.min_spacing_m = 2.0f;
  check(pcg67::add_rule(&panel, trees).empty(),
        "add scatter rule");
  pcg67::Rule rocks;
  rocks.id = "rule_rocks";
  rocks.asset_id = "rock";
  rocks.kind = pcg67::RuleKind::Cluster;
  rocks.density_per_m2 = 0.002f;  // 20 candidates
  rocks.min_spacing_m = 5.0f;
  check(pcg67::add_rule(&panel, rocks).empty(),
        "add cluster rule");
  pcg67::ExclusionZone circle;
  circle.id = "zone_pond";
  circle.radius_m = 10.0f;
  check(pcg67::add_exclusion_zone(&panel, circle).empty(),
        "add circle exclusion zone");
  pcg67::ExclusionZone box;
  box.id = "zone_camp";
  box.shape = pcg67::ZoneShape::Box;
  box.center_x_m = 20.0f;
  box.center_z_m = -20.0f;
  box.radius_m = 0.0f;
  box.half_width_m = 5.0f;
  box.half_depth_m = 5.0f;
  check(pcg67::add_exclusion_zone(&panel, box).empty(),
        "add box exclusion zone");
  return panel;
}

void test_pcg(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "pcg");
  pcg67::PcgPanel panel = sample_pcg();
  p80::PcgState state;
  state.selected_rule = "rule_trees";
  state.selected_zone = "zone_pond";
  p80::PcgResult result;
  const p80::FrameStats stats = frame([&] {
    result = p80::draw_pcg(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "pcg window visible");
  check(result.rules_shown == 2 && result.zones_shown == 2 &&
            result.draw.rows_shown == 4,
        "rule and exclusion zone rows");
  const pcg67::PreviewResult preview =
      pcg67::preview_scatter(panel);
  check(preview.ok() && preview.total_candidates == 120 &&
            !preview.generated,
        "preview candidates from data layer");
  check(result.preview_ok &&
            result.preview_candidates == 120 &&
            result.preview_instances ==
                preview.total_instances,
        "drawn preview matches data-layer preview");
  bool preview_accounted = preview.rules.size() == 2;
  for (const pcg67::RulePreview& rule_preview :
       preview.rules)
    preview_accounted =
        preview_accounted &&
        rule_preview.accepted + rule_preview.excluded +
                rule_preview.spacing_rejected ==
            rule_preview.candidates;
  check(preview_accounted,
        "preview accepted+excluded+rejected = candidates");
  check(pcg67::preview_scatter(panel).total_instances ==
            preview.total_instances,
        "preview deterministic");
  check(!result.generated, "generated=false caliber");
  check(result.validation_error.empty(),
        "pcg validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "pcg submits geometry");

  // Transactional edit + named refusals.
  pcg67::Rule edit = *panel.find_rule("rule_trees");
  edit.density_per_m2 = 0.02f;  // 200 candidates
  check(pcg67::update_rule(&panel, edit).empty(),
        "valid rule edit applies");
  frame([&] {
    result = p80::draw_pcg(title.c_str(), &state, &panel);
  });
  check(result.preview_candidates == 220,
        "preview follows edited density");
  edit.density_per_m2 = 0.5f;  // packable at 2 m is 0.25
  const std::string refused = pcg67::update_rule(&panel, edit);
  check(contains(refused,
                 "PcgDensityExceedsSpacingCapacity") &&
            near(panel.find_rule("rule_trees")->density_per_m2,
                 0.02),
        "unpackable density refused by name, panel intact");
  pcg67::Rule duplicate = *panel.find_rule("rule_trees");
  duplicate.id = "rule_trees_again";
  check(contains(pcg67::add_rule(&panel, duplicate),
                 "PcgRuleDuplicateAssetKind"),
        "duplicate asset+kind refused by name");
  check(contains(pcg67::generate(panel),
                 "PcgGenerateRefused") &&
            contains(pcg67::generate(panel),
                     "generated=false"),
        "generate refused by name");
  frame([&] {
    result = p80::draw_pcg(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 4,
        "rows unchanged after refusals");

  pcg67::PcgPanel empty;
  const p80::FrameStats empty_stats = frame([&] {
    result = p80::draw_pcg(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.preview_candidates == 0 &&
            result.preview_instances == 0 &&
            empty_stats.vertices > 100,
        "empty pcg draws named empty state with default "
        "settings");
  p80::PcgResult null_result =
      p80::draw_pcg(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "pcg null state refused by name");
}

void test_combined_frame(const reg::PanelRegistry& registry) {
  cha66::CharacterPanel character = sample_character();
  clo66::ClothPanel cloth = sample_cloth();
  des66::DestructionPanel destruction = sample_destruction();
  str67::StreamingPanel streaming = sample_streaming();
  pcg67::PcgPanel pcg = sample_pcg();
  p80::CharacterState character_state;
  character_state.selected_bone = "arm_l";
  p80::ClothState cloth_state;
  cloth_state.selected_particle = "p2";
  p80::DestructionState destruction_state;
  destruction_state.selected_fragment = "crate";
  p80::StreamingState streaming_state;
  streaming_state.selected_chunk = "chunk_east";
  p80::PcgState pcg_state;
  pcg_state.selected_rule = "rule_trees";
  const std::string titles[5] = {
      title_of(registry, "character_skeleton"),
      title_of(registry, "cloth"),
      title_of(registry, "destruction"),
      title_of(registry, "streaming"),
      title_of(registry, "pcg")};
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
    const p80::CharacterResult character_result =
        p80::draw_character_skeleton(titles[0].c_str(),
                                     &character_state,
                                     &character);
    visible_panels += character_result.draw.visible ? 1 : 0;
    total_rows += character_result.draw.rows_shown;
    place(430.0f, 0.0f);
    const p80::ClothResult cloth_result = p80::draw_cloth(
        titles[1].c_str(), &cloth_state, &cloth);
    visible_panels += cloth_result.draw.visible ? 1 : 0;
    total_rows += cloth_result.draw.rows_shown;
    place(860.0f, 0.0f);
    const p80::DestructionResult destruction_result =
        p80::draw_destruction(titles[2].c_str(),
                              &destruction_state, &destruction);
    visible_panels += destruction_result.draw.visible ? 1 : 0;
    total_rows += destruction_result.draw.rows_shown;
    place(0.0f, 350.0f);
    const p80::StreamingResult streaming_result =
        p80::draw_streaming(titles[3].c_str(),
                            &streaming_state, &streaming);
    visible_panels += streaming_result.draw.visible ? 1 : 0;
    total_rows += streaming_result.draw.rows_shown;
    place(430.0f, 350.0f);
    const p80::PcgResult pcg_result =
        p80::draw_pcg(titles[4].c_str(), &pcg_state, &pcg);
    visible_panels += pcg_result.draw.visible ? 1 : 0;
    total_rows += pcg_result.draw.rows_shown;
    ImGui::Render();
    return p80::collect_frame_stats();
  };
  draw_all();
  const p80::FrameStats stats = draw_all();
  check(visible_panels == 5, "combined frame shows five");
  check(total_rows == 8 + 8 + 7 + 7 + 4,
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

  test_character(registry);
  test_cloth(registry);
  test_destruction(registry);
  test_streaming(registry);
  test_pcg(registry);
  test_combined_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor80 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
