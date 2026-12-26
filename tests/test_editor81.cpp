// Eighty-first cut B group: editor step 30 sixth
// batch of real ImGui panel rendering
// (editor_panels81) -- Script VM / Terrain Erosion /
// Water Bodies / Post Processing / Font Text drawn
// from their data layers (scriptvm67, terrain68,
// water68, postfx68, text69) in a headless ImGui
// context: each panel submits real vertices/draw
// commands for real rows, edits through the data
// APIs change what is drawn, refusals are named and
// leave documents untouched, empty/default documents
// draw their named empty states, and the stub count
// drops from 35 to 31 (implemented 30 -> 34 of 65;
// script_vm already had the window75 AICL window, so
// it is drawn as a section there and not counted
// again). Honest caliber kept: script executed=false
// a3_online_authorized=false, terrain applied=false,
// water simulated=false, postfx applied=false, text
// applied=false with its CJK coverage gap named. A3
// stays unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering and real clicks NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor81.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf81/t81editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels81.h"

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
namespace p81 = wf::editor::panels81;
namespace scr67 = wf::editor::scriptvm67;
namespace ter68 = wf::editor::terrain68;
namespace wat68 = wf::editor::water68;
namespace post68 = wf::editor::postfx68;
namespace txt69 = wf::editor::text69;

template <typename Draw>
p81::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p81::collect_frame_stats();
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
  check(!p81::kRealWindowVerified,
        "panels81 caliber flag false");
  check(!p81::kA3OnlineAuthorized && !p81::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p81::kRenderedCount == 4,
        "four newly rendered stub panels");
  check(p76::kImplementedTotal == 10 &&
            p77::kImplementedTotal == 15 &&
            p78::kImplementedTotal == 20 &&
            p79::kImplementedTotal == 25 &&
            p80::kImplementedTotal == 30,
        "earlier batch totals unchanged");
  check(p81::kImplementedTotal == 34,
        "implemented total 30+4=34 (script_vm already "
        "counted as AICL)");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p81::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision, "
        "script_vm already implemented");
  check(p81::stub_remaining_count(registry) == 31,
        "stub remaining 65-34=31");
  check(p80::stub_remaining_count(registry) == 35,
        "panels80 stub count still 35 on its own caliber");
  const char* expected_ids[4] = {"terrain", "water",
                                 "postfx", "text_font"};
  const char* expected_names[4] = {
      "Terrain Erosion", "Water Bodies", "Post Processing",
      "Font Text"};
  for (int i = 0; i < 4; ++i) {
    check(std::strcmp(p81::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p81::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p81::is_rendered81(expected_ids[i]) &&
              p81::is_drawn81(expected_ids[i]),
          "rendered id recognised");
    check(!p80::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p81::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  // script_vm: already implemented (AICL), drawn by
  // this batch as a section, never a stub, never
  // counted twice.
  check(p80::is_rendered_any("script_vm"),
        "script_vm was already implemented before this "
        "batch");
  check(!p81::is_rendered81("script_vm") &&
            p81::is_drawn81("script_vm") &&
            p81::is_rendered_any("script_vm"),
        "script_vm drawn81 but not newly rendered81");
  check(title_of(registry, "script_vm") == "AICL",
        "script_vm window title stays AICL");
  const reg::PanelEntry* script_entry =
      reg::find_panel(registry, "script_vm");
  check(script_entry != nullptr &&
            script_entry->header_file ==
                p81::kScriptVmPanel.data_header,
        "script_vm data header matches registry entry");
  check(!p81::is_rendered81("profiler") &&
            !p81::is_drawn81("profiler"),
        "profiler still a stub");
  check(p81::is_rendered_any("outliner_drag") &&
            p81::is_rendered_any("selection_details") &&
            p81::is_rendered_any("node_graph") &&
            p81::is_rendered_any("lighting") &&
            p81::is_rendered_any("vehicle") &&
            p81::is_rendered_any("character_skeleton") &&
            p81::is_rendered_any("terrain") &&
            p81::is_rendered_any("text_font") &&
            !p81::is_rendered_any("profiler"),
        "rendered-any spans all batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p81::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the four");
  check(p81::stub_panels81(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p81::RenderedPanel& panel :
       p81::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::set_visible(registry, &visibility, "profiler",
                         true)
            .empty(),
        "open profiler stub");
  check(win::visible_count(visibility) == 10,
        "visible 5+4+1=10");
  check(p80::stub_panels80(registry, visibility).size() == 5,
        "panels80 stub set counts four plus profiler");
  check(p81::stub_panels81(registry, visibility).size() == 1,
        "panels81 stub set drops to profiler only");
  check(p81::stub_panels81(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p81::rendered_visible(registry, visibility).size() ==
            4,
        "four rendered panels visible");
  const std::string description =
      p81::describe_panels81(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=34") &&
            contains(description, "rendered81=4") &&
            contains(description, "script_vm_section=true") &&
            contains(description, "stubs_remaining=31") &&
            contains(description, "stubs_shown=1") &&
            contains(description, "rendered_shown=4") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 10 &&
            shown.shown == 10,
        "shown equals visible");
}

scr67::ScriptVmPanel sample_scriptvm() {
  scr67::ScriptVmPanel panel;
  scr67::ScriptEntry main_script;
  main_script.id = "main";
  main_script.path = "scripts/main.aicl";
  main_script.language = scr67::Language::Aicl;
  main_script.builtins = {"log", "clamp", "input_axis"};
  check(scr67::add_script(&panel, main_script).empty(),
        "add aicl script");
  scr67::ScriptEntry hud;
  hud.id = "hud";
  hud.path = "scripts/hud.aijs";
  hud.language = scr67::Language::Aijs;
  hud.entry_point = "on_hud";
  hud.enabled = false;
  hud.builtins = {"print"};
  check(scr67::add_script(&panel, hud).empty(),
        "add aijs script");
  scr67::ScriptEntry legacy;
  legacy.id = "legacy";
  legacy.path = "scripts/legacy.wfscript";
  legacy.language = scr67::Language::WfScript;
  legacy.builtins = {"log", "random_seeded"};
  check(scr67::add_script(&panel, legacy).empty(),
        "add wfscript script");
  return panel;
}

void test_scriptvm(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "script_vm");
  scr67::ScriptVmPanel panel = sample_scriptvm();
  p81::ScriptVmState state;
  state.selected_script = "main";
  p81::ScriptVmResult result;
  const p81::FrameStats stats = frame([&] {
    result = p81::draw_script_vm(title.c_str(), &state,
                                 &panel);
  });
  check(result.draw.visible && result.draw.open,
        "script vm window visible");
  check(result.scripts_shown == 3 &&
            result.draw.rows_shown == 3,
        "script rows");
  check(result.enabled_shown == 2, "two enabled scripts");
  check(result.builtins_shown == 6, "builtins counted");
  check(result.aicl_format_shown == 2,
        ".aicl/.aijs count as the one AICL format");
  check(!result.executed && !result.a3_online_authorized,
        "executed=false a3_online_authorized=false");
  check(result.validation_error.empty(),
        "script vm validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "script vm submits geometry");
  const scr67::ScriptVmReport report =
      scr67::report_scriptvm(panel);
  check(report.ok() && report.script_count == 3 &&
            report.enabled_count == 2 &&
            report.aicl_format_count == 2 &&
            report.wfscript_format_count == 1 &&
            !report.executed &&
            !report.a3_online_authorized,
        "script vm report from data layer");

  // Transactional edit + named refusals.
  scr67::ScriptEntry edit = *panel.find_script("main");
  edit.timeout_ms = 250;
  check(scr67::update_script(&panel, edit).empty() &&
            panel.find_script("main")->timeout_ms == 250,
        "valid script edit applies");
  scr67::ScriptEntry dangerous = *panel.find_script("main");
  dangerous.builtins.push_back("eval");
  const scr67::ScriptVmPanel before = panel;
  check(contains(scr67::update_script(&panel, dangerous),
                 "ScriptDangerousBuiltin") &&
            panel == before,
        "dangerous builtin refused by name, panel intact");
  scr67::ScriptEntry online = *panel.find_script("hud");
  online.requests_online = true;
  check(contains(scr67::update_script(&panel, online),
                 "ScriptOnlineNotAuthorized") &&
            panel == before,
        "online request refused by name, panel intact");
  check(contains(scr67::add_script(&panel, panel.scripts[0]),
                 "ScriptIdDuplicate"),
        "duplicate script refused by name");
  check(contains(scr67::execute(panel, "main"),
                 "ScriptExecuteRefused") &&
            contains(scr67::execute(panel, "main"),
                     "executed=false") &&
            contains(scr67::execute(panel),
                     "a3_online_authorized=false"),
        "execute refused by name");
  check(contains(scr67::request_online(panel, "main"),
                 "ScriptOnlineRefused") &&
            contains(scr67::request_online(panel, "main"),
                     "a3_online_authorized=false"),
        "request_online refused by name, A3 unauthorized");
  frame([&] {
    result = p81::draw_script_vm(title.c_str(), &state,
                                 &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  scr67::ScriptEntry extra;
  extra.id = "extra";
  extra.path = "scripts/extra.aicl";
  extra.builtins = {"log"};
  check(scr67::add_script(&panel, extra).empty(),
        "add fourth script");
  frame([&] {
    result = p81::draw_script_vm(title.c_str(), &state,
                                 &panel);
  });
  check(result.scripts_shown == 4, "four scripts after add");

  scr67::ScriptVmPanel empty;
  const p81::FrameStats empty_stats = frame([&] {
    result = p81::draw_script_vm(title.c_str(), &state,
                                 &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty script vm draws named empty state with "
        "default settings");
  // Section form (what EditorApp embeds in AICL).
  frame([&] {
    result = p81::draw_script_vm_section(&state, &panel);
  });
  check(result.scripts_shown == 4 && result.draw.visible,
        "script vm section draws inside a host window");
  p81::ScriptVmResult null_result =
      p81::draw_script_vm(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "script vm null state refused by name");
}

ter68::TerrainPanel sample_terrain() {
  ter68::TerrainPanel panel;
  ter68::RiverPath river;
  river.id = "river_main";
  check(ter68::add_river(&panel, river).empty(),
        "add river");
  ter68::RiverPath tributary;
  tributary.id = "river_trib";
  tributary.source_elevation_m = 200.0f;
  tributary.mouth_elevation_m = 50.0f;
  tributary.straight_distance_m = 400.0f;
  tributary.length_m = 500.0f;
  tributary.meander_factor = 1.25f;
  check(ter68::add_river(&panel, tributary).empty(),
        "add tributary");
  ter68::BiomeBand grassland;
  grassland.id = "grassland";
  check(ter68::add_biome(&panel, grassland).empty(),
        "add grassland band");
  ter68::BiomeBand forest;
  forest.id = "forest";
  forest.kind = ter68::BiomeKind::Forest;
  forest.min_elevation_m = 100.0f;
  forest.max_elevation_m = 300.0f;
  check(ter68::add_biome(&panel, forest).empty(),
        "add forest band");
  ter68::BiomeBand snow;
  snow.id = "snow";
  snow.kind = ter68::BiomeKind::Snow;
  snow.min_elevation_m = 300.0f;
  snow.max_elevation_m = 500.0f;
  snow.min_temperature_c = -20.0f;
  snow.max_temperature_c = 0.0f;
  check(ter68::add_biome(&panel, snow).empty(),
        "add snow band");
  return panel;
}

void test_terrain(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "terrain");
  ter68::TerrainPanel panel = sample_terrain();
  p81::TerrainState state;
  state.selected_river = "river_main";
  state.selected_biome = "forest";
  state.classify_elevation_m = 150.0f;
  p81::TerrainResult result;
  const p81::FrameStats stats = frame([&] {
    result = p81::draw_terrain_erosion(title.c_str(), &state,
                                       &panel);
  });
  check(result.draw.visible && result.draw.open,
        "terrain window visible");
  check(result.rivers_shown == 2 && result.biomes_shown == 3 &&
            result.draw.rows_shown == 5,
        "river and biome rows");
  check(result.canvas_bands_shown == 3,
        "elevation canvas bands");
  check(!result.applied, "applied=false caliber");
  check(result.validation_error.empty(),
        "terrain validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "terrain submits geometry");
  const ter68::TerrainReport report =
      ter68::report_terrain(panel);
  check(report.ok() && report.river_count == 2 &&
            report.biome_count == 3 &&
            near(report.total_river_length_m, 1500.0) &&
            near(report.cell_size_m, 1.0) && !report.applied,
        "terrain report from data layer");
  const ter68::BiomeBand* classified =
      ter68::classify_biome(panel, 150.0f);
  check(classified != nullptr &&
            classified->id == "forest",
        "classify preview finds forest band");

  ter68::ErosionSettings erosion = panel.erosion;
  erosion.iterations = 60000;
  check(ter68::set_erosion(&panel, erosion).empty() &&
            panel.erosion.iterations == 60000,
        "valid erosion edit applies");
  const ter68::TerrainPanel before = panel;
  ter68::BiomeBand overlap;
  overlap.id = "overlap";
  overlap.min_elevation_m = 350.0f;
  overlap.max_elevation_m = 450.0f;
  check(contains(ter68::add_biome(&panel, overlap),
                 "TerrainBiomeElevationBandOverlap") &&
            panel == before,
        "overlapping band refused by name, panel intact");
  ter68::RiverPath uphill = *panel.find_river("river_main");
  uphill.mouth_elevation_m = 400.0f;
  check(contains(ter68::update_river(&panel, uphill),
                 "TerrainRiverFlowsUphill") &&
            panel == before,
        "uphill river refused by name, panel intact");
  check(contains(ter68::apply(panel), "TerrainApplyRefused") &&
            contains(ter68::apply(panel), "applied=false"),
        "apply refused by name");
  frame([&] {
    result = p81::draw_terrain_erosion(title.c_str(), &state,
                                       &panel);
  });
  check(result.draw.rows_shown == 5,
        "rows unchanged after refusals");

  ter68::RiverPath extra;
  extra.id = "river_extra";
  extra.source_elevation_m = 100.0f;
  extra.mouth_elevation_m = 0.0f;
  check(ter68::add_river(&panel, extra).empty(),
        "add third river");
  frame([&] {
    result = p81::draw_terrain_erosion(title.c_str(), &state,
                                       &panel);
  });
  check(result.rivers_shown == 3, "three rivers after add");

  ter68::TerrainPanel empty;
  const p81::FrameStats empty_stats = frame([&] {
    result = p81::draw_terrain_erosion(title.c_str(), &state,
                                       &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty terrain draws named empty states with "
        "default settings");
  p81::TerrainResult null_result =
      p81::draw_terrain_erosion(title.c_str(), nullptr,
                                &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "terrain null state refused by name");
}

wat68::WaterPanel sample_water() {
  wat68::WaterPanel panel;
  wat68::WaterBody lake;
  lake.id = "lake";
  check(wat68::add_body(&panel, lake).empty(), "add lake");
  wat68::WaterBody ocean;
  ocean.id = "ocean";
  ocean.kind = wat68::WaterKind::Ocean;
  ocean.surface_height_m = panel.settings.sea_level_m;
  ocean.depth_m = 100.0f;
  ocean.area_m2 = 1000000.0f;
  ocean.absorption_per_m = 0.002f;
  check(wat68::add_body(&panel, ocean).empty(),
        "add ocean");
  wat68::WaterBody river;
  river.id = "river";
  river.kind = wat68::WaterKind::River;
  river.flow_speed_mps = 2.0f;
  river.depth_m = 5.0f;
  check(wat68::add_body(&panel, river).empty(),
        "add river body");
  return panel;
}

void test_water(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "water");
  wat68::WaterPanel panel = sample_water();
  p81::WaterState state;
  state.selected_body = "lake";
  p81::WaterResult result;
  const p81::FrameStats stats = frame([&] {
    result = p81::draw_water_bodies(title.c_str(), &state,
                                    &panel);
  });
  check(result.draw.visible && result.draw.open,
        "water window visible");
  check(result.bodies_shown == 3 &&
            result.draw.rows_shown == 3,
        "water body rows");
  check(result.ocean_shown == 1, "one ocean body");
  check(result.canvas_bodies_shown == 3,
        "side-profile canvas bodies");
  check(!result.simulated, "simulated=false caliber");
  check(result.validation_error.empty(),
        "water validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "water submits geometry");
  const wat68::WaterReport report =
      wat68::report_water(panel);
  check(report.ok() && report.body_count == 3 &&
            report.ocean_count == 1 && !report.simulated,
        "water report from data layer");

  wat68::WaterBody edit = *panel.find_body("lake");
  edit.flow_speed_mps = 0.2f;
  check(wat68::update_body(&panel, edit).empty() &&
            near(panel.find_body("lake")->flow_speed_mps, 0.2),
        "valid body edit applies");
  const wat68::WaterPanel before = panel;
  wat68::WaterBody mismatch = *panel.find_body("lake");
  mismatch.opacity = 0.9f;  // transparency stays 0.6
  check(contains(wat68::update_body(&panel, mismatch),
                 "WaterOpacityTransparencyMismatch") &&
            panel == before,
        "opacity mismatch refused by name, panel intact");
  wat68::WaterSettings settings = panel.settings;
  settings.waves_enabled = false;  // bodies author waves
  check(contains(wat68::set_settings(&panel, settings),
                 "WaterWavesDisabledButAmplitudeSet") &&
            panel == before,
        "waves-off contradiction refused by name");
  check(contains(wat68::simulate(panel),
                 "WaterSimulateRefused") &&
            contains(wat68::simulate(panel),
                     "simulated=false"),
        "simulate refused by name");
  frame([&] {
    result = p81::draw_water_bodies(title.c_str(), &state,
                                    &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  wat68::WaterBody pool;
  pool.id = "pool";
  pool.kind = wat68::WaterKind::Pool;
  pool.flow_speed_mps = 0.0f;
  pool.wave_amplitude_m = 0.02f;
  pool.wave_steepness = wat68::expected_steepness(pool);
  pool.depth_m = 2.0f;
  check(wat68::add_body(&panel, pool).empty(), "add pool");
  frame([&] {
    result = p81::draw_water_bodies(title.c_str(), &state,
                                    &panel);
  });
  check(result.bodies_shown == 4, "four bodies after add");

  wat68::WaterPanel empty;
  const p81::FrameStats empty_stats = frame([&] {
    result = p81::draw_water_bodies(title.c_str(), &state,
                                    &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty water draws named empty state with "
        "default settings");
  p81::WaterResult null_result =
      p81::draw_water_bodies(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "water null state refused by name");
}

post68::PostFxPanel sample_postfx() {
  post68::PostFxPanel panel;
  post68::PostFxPreset day;
  day.id = "day";
  check(post68::add_preset(&panel, day).empty(),
        "add day preset");
  post68::PostFxPreset night;
  night.id = "night";
  night.settings.exposure_ev = -2.0f;
  night.settings.bloom_threshold = 0.5f;
  check(post68::add_preset(&panel, night).empty(),
        "add night preset");
  check(post68::set_active_preset(&panel, "night").empty(),
        "activate night preset");
  return panel;
}

void test_postfx(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "postfx");
  post68::PostFxPanel panel = sample_postfx();
  p81::PostFxState state;
  state.selected_preset = "night";
  p81::PostFxResult result;
  const p81::FrameStats stats = frame([&] {
    result = p81::draw_post_processing(title.c_str(), &state,
                                       &panel);
  });
  check(result.draw.visible && result.draw.open,
        "postfx window visible");
  check(result.presets_shown == 2 &&
            result.draw.rows_shown == 2,
        "preset rows");
  check(result.has_active_preset, "active preset shown");
  check(near(result.exposure_multiplier_shown, 0.25),
        "effective exposure multiplier from active preset");
  check(!result.applied, "applied=false caliber");
  check(result.validation_error.empty(),
        "postfx validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "postfx submits geometry");
  const post68::PostFxReport report =
      post68::report_postfx(panel);
  check(report.ok() && report.preset_count == 2 &&
            report.has_active_preset &&
            report.tonemap_mode == "aces" && !report.applied,
        "postfx report from data layer");

  post68::PostFxSettings settings = panel.settings;
  settings.exposure_ev = 1.0f;
  check(post68::set_settings(&panel, settings).empty() &&
            near(panel.settings.exposure_ev, 1.0),
        "valid settings edit applies");
  const post68::PostFxPanel before = panel;
  post68::PostFxSettings double_gamma = panel.settings;
  double_gamma.gamma = 2.2f;  // ACES includes display xform
  check(contains(post68::set_settings(&panel, double_gamma),
                 "PostFxDoubleGamma") &&
            panel == before,
        "double gamma refused by name, panel intact");
  check(contains(post68::remove_preset(&panel, "night"),
                 "PostFxRemoveActivePreset") &&
            panel == before,
        "removing active preset refused by name");
  check(contains(post68::set_active_preset(&panel, "nope"),
                 "PostFxActivePresetUnknown"),
        "unknown active preset refused by name");
  check(contains(post68::apply(panel), "PostFxApplyRefused") &&
            contains(post68::apply(panel), "applied=false"),
        "apply refused by name");
  frame([&] {
    result = p81::draw_post_processing(title.c_str(), &state,
                                       &panel);
  });
  check(result.draw.rows_shown == 2,
        "rows unchanged after refusals");

  post68::PostFxPreset extra;
  extra.id = "extra";
  extra.settings = panel.settings;
  check(post68::add_preset(&panel, extra).empty(),
        "add third preset");
  frame([&] {
    result = p81::draw_post_processing(title.c_str(), &state,
                                       &panel);
  });
  check(result.presets_shown == 3, "three presets after add");

  post68::PostFxPanel empty;
  const p81::FrameStats empty_stats = frame([&] {
    result = p81::draw_post_processing(title.c_str(), &state,
                                       &empty);
  });
  check(result.draw.rows_shown == 0 &&
            !result.has_active_preset &&
            empty_stats.vertices > 100,
        "empty postfx draws named empty state with "
        "default settings");
  p81::PostFxResult null_result =
      p81::draw_post_processing(title.c_str(), nullptr,
                                &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "postfx null state refused by name");
}

void test_text(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "text_font");
  txt69::TextPanel panel = txt69::default_panel();
  p81::TextState state;
  state.selected_required = "cjk_unified";
  state.selected_coverage = "basic_latin";
  p81::TextResult result;
  const p81::FrameStats stats = frame([&] {
    result = p81::draw_font_text(title.c_str(), &state,
                                 &panel);
  });
  check(result.draw.visible && result.draw.open,
        "font text window visible");
  check(result.required_shown == 2 &&
            result.coverage_shown == 1 &&
            result.draw.rows_shown == 3,
        "required and coverage range rows");
  check(result.gaps_shown == 1 && result.cjk_gap_shown,
        "default CJK coverage gap named, not hidden");
  check(result.coverage_percent_shown > 0.0f &&
            result.coverage_percent_shown < 5.0f,
        "coverage percent reflects the CJK gap");
  check(!result.applied, "applied=false caliber");
  check(result.validation_error.empty(),
        "text validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "font text submits geometry");
  const txt69::TextReport report = txt69::report_text(panel);
  check(report.ok() && report.cjk_gap &&
            report.required_count == 2 &&
            report.coverage_count == 1 && !report.applied,
        "text report from data layer");

  txt69::FontSettings font = panel.font;
  font.size_px = 20.0f;
  font.weight = 700;
  check(txt69::set_font(&panel, font).empty() &&
            near(panel.font.size_px, 20.0) &&
            txt69::is_bold(panel.font),
        "valid font edit applies");
  const txt69::TextPanel before = panel;
  txt69::LayoutSettings layout = panel.layout;
  layout.require_full_coverage = true;  // CJK gap exists
  check(contains(txt69::set_layout(&panel, layout),
                 "TextFullCoverageRequired") &&
            contains(txt69::set_layout(&panel, layout),
                     "TextCjkCoverageGap") &&
            panel == before,
        "full-coverage demand refused by name over CJK "
        "gap, panel intact");
  txt69::FontSettings bad_weight = panel.font;
  bad_weight.weight = 450;  // static font: steps of 100
  check(contains(txt69::set_font(&panel, bad_weight),
                 "TextFontWeightNotStaticStep") &&
            panel == before,
        "non-step weight refused by name");
  check(contains(txt69::render_text(panel, "sample"),
                 "TextRenderRefused") &&
            contains(txt69::render_text(panel, "sample"),
                     "applied=false"),
        "render_text refused by name");
  frame([&] {
    result = p81::draw_font_text(title.c_str(), &state,
                                 &panel);
  });
  check(result.draw.rows_shown == 3 && result.cjk_gap_shown,
        "rows and gap unchanged after refusals");

  // Covering the CJK range closes the gap.
  txt69::GlyphRange cjk_coverage;
  cjk_coverage.id = "cjk_coverage";
  cjk_coverage.first_codepoint = txt69::kCjkFirst;
  cjk_coverage.last_codepoint = txt69::kCjkLast;
  check(txt69::add_coverage_range(&panel, cjk_coverage)
            .empty(),
        "add CJK coverage range");
  frame([&] {
    result = p81::draw_font_text(title.c_str(), &state,
                                 &panel);
  });
  check(result.coverage_shown == 2 && result.gaps_shown == 0 &&
            !result.cjk_gap_shown &&
            near(result.coverage_percent_shown, 100.0),
        "CJK gap closed by authored coverage");

  txt69::TextPanel empty;
  const p81::FrameStats empty_stats = frame([&] {
    result = p81::draw_font_text(title.c_str(), &state,
                                 &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty text panel draws named empty states");
  p81::TextResult null_result =
      p81::draw_font_text(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "text null state refused by name");
}

void test_all_panels_one_frame(
    const reg::PanelRegistry& registry) {
  scr67::ScriptVmPanel script_panel = sample_scriptvm();
  ter68::TerrainPanel terrain_panel = sample_terrain();
  wat68::WaterPanel water_panel = sample_water();
  post68::PostFxPanel postfx_panel = sample_postfx();
  txt69::TextPanel text_panel = txt69::default_panel();
  p81::ScriptVmState script_state;
  p81::TerrainState terrain_state;
  p81::WaterState water_state;
  p81::PostFxState postfx_state;
  p81::TextState text_state;
  std::size_t total_rows = 0;
  const p81::FrameStats stats = frame([&] {
    total_rows +=
        p81::draw_script_vm(
            title_of(registry, "script_vm").c_str(),
            &script_state, &script_panel)
            .draw.rows_shown;
    total_rows +=
        p81::draw_terrain_erosion(
            title_of(registry, "terrain").c_str(),
            &terrain_state, &terrain_panel)
            .draw.rows_shown;
    total_rows +=
        p81::draw_water_bodies(
            title_of(registry, "water").c_str(), &water_state,
            &water_panel)
            .draw.rows_shown;
    total_rows +=
        p81::draw_post_processing(
            title_of(registry, "postfx").c_str(),
            &postfx_state, &postfx_panel)
            .draw.rows_shown;
    total_rows +=
        p81::draw_font_text(
            title_of(registry, "text_font").c_str(),
            &text_state, &text_panel)
            .draw.rows_shown;
  });
  check(total_rows == 3 + 5 + 3 + 2 + 3,
        "all five panels rows in one frame");
  check(stats.vertices > 2000 && stats.draw_commands >= 5,
        "all five panels submit geometry in one frame");
  check(!stats.window_open,
        "headless frame opens no real window");
  check(!script_panel.executed &&
            !script_panel.a3_online_authorized &&
            !terrain_panel.applied && !water_panel.simulated &&
            !postfx_panel.applied && !text_panel.applied,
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
  test_scriptvm(registry);
  test_terrain(registry);
  test_water(registry);
  test_postfx(registry);
  test_text(registry);
  test_all_panels_one_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor81 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
