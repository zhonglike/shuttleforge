// Seventy-eighth cut B group: editor step 27 third
// batch of real ImGui panel rendering
// (editor_panels78) -- Lighting / Physics / Audio /
// Input Mapping / Weather drawn from their data
// layers (lighting59, physics60, audio60, input60,
// weather64) in a headless ImGui context: each panel
// submits real vertices/draw commands for real rows,
// edits through the data APIs change what is drawn,
// refusals are named and leave documents untouched,
// empty documents draw their named empty state, and
// the stub count drops from 50 to 45 (implemented
// 15 -> 20 of 65). Honest caliber kept: physics
// simulated=false, weather applied_to_scene=false,
// audio/input devices NOT_VERIFIED. A3 stays
// unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering and real clicks NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor78.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf78/t78editor
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels78.h"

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
namespace lit59 = wf::editor::lighting59;
namespace phy60 = wf::editor::physics60;
namespace aud60 = wf::editor::audio60;
namespace inp60 = wf::editor::input60;
namespace wea64 = wf::editor::weather64;

template <typename Draw>
p78::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p78::collect_frame_stats();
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
  check(!p78::kRealWindowVerified,
        "panels78 caliber flag false");
  check(!p78::kA3OnlineAuthorized && !p78::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p78::kRenderedCount == 5, "five rendered panels");
  check(p76::kImplementedTotal == 10,
        "panels76 implemented total still 10");
  check(p77::kImplementedTotal == 15,
        "panels77 implemented total still 15");
  check(p78::kImplementedTotal == 20,
        "implemented total 15+5=20");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p78::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p78::stub_remaining_count(registry) == 45,
        "stub remaining 65-20=45");
  check(p77::stub_remaining_count(registry) == 50,
        "panels77 stub count still 50 on its own caliber");
  const char* expected_ids[5] = {"lighting", "physics",
                                 "audio", "input", "weather"};
  const char* expected_names[5] = {
      "Lighting", "Physics", "Audio", "Input Mapping",
      "Weather"};
  for (int i = 0; i < 5; ++i) {
    check(std::strcmp(p78::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p78::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p78::is_rendered78(expected_ids[i]),
          "rendered id recognised");
    check(!p77::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p78::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  check(!p78::is_rendered78("profiler"),
        "profiler still a stub");
  check(p78::is_rendered_any("outliner_drag") &&
            p78::is_rendered_any("selection_details") &&
            p78::is_rendered_any("node_graph") &&
            p78::is_rendered_any("lighting") &&
            !p78::is_rendered_any("profiler"),
        "rendered-any spans all four batches");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p78::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the five");
  check(p78::stub_panels78(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p78::RenderedPanel& panel :
       p78::kRenderedPanels)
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
  check(p77::stub_panels77(registry, visibility).size() == 6,
        "panels77 stub set counts five plus profiler");
  check(p78::stub_panels78(registry, visibility).size() == 1,
        "panels78 stub set drops to profiler only");
  check(p78::stub_panels78(registry, visibility)[0]
                .panel_id == "profiler",
        "remaining shown stub is profiler");
  check(p78::rendered_visible(registry, visibility).size() ==
            5,
        "five rendered panels visible");
  const std::string description =
      p78::describe_panels78(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=20") &&
            contains(description, "rendered78=5") &&
            contains(description, "stubs_remaining=45") &&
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

lit59::LightingPanel sample_lighting() {
  lit59::LightingPanel panel;
  lit59::Light sun;
  sun.id = "sun";
  sun.kind = lit59::LightKind::Directional;
  sun.intensity = 3.0;
  sun.cast_shadow = true;
  sun.direction[0] = 0.5;
  sun.direction[1] = -1.0;
  sun.direction[2] = 0.25;
  panel.lights.push_back(sun);
  lit59::Light lamp;
  lamp.id = "lamp";
  lamp.kind = lit59::LightKind::Point;
  lamp.intensity = 40.0;
  lamp.range = 12.0;
  lamp.position[1] = 2.5;
  panel.lights.push_back(lamp);
  lit59::Light spot;
  spot.id = "spot";
  spot.kind = lit59::LightKind::Spot;
  spot.intensity = 80.0;
  spot.range = 20.0;
  spot.inner_cone_deg = 15.0;
  spot.outer_cone_deg = 30.0;
  panel.lights.push_back(spot);
  check(lit59::validate_panel(panel).empty(),
        "sample lighting validates");
  return panel;
}

void test_lighting(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "lighting");
  lit59::LightingPanel panel = sample_lighting();
  p78::LightingState state;
  state.selected_id = "spot";
  p78::LightingResult result;
  const p78::FrameStats stats = frame([&] {
    result = p78::draw_lighting(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "lighting window visible");
  check(result.draw.rows_shown == 3, "three light rows");
  check(result.casters_shown == 1, "one shadow caster shown");
  check(result.cascade_splits_shown == 4,
        "four cascade splits drawn");
  check(result.validation_error.empty(),
        "lighting validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "lighting submits geometry");
  check(near(lit59::spot_penumbra_fraction(panel.lights[2]),
             0.5),
        "spot penumbra from data layer");
  const lit59::CascadeSplits splits =
      lit59::compute_cascade_splits(panel.shadow, 0.1, 200.0);
  check(splits.ok() && splits.splits.size() == 4 &&
            near(splits.splits.back(), 200.0),
        "cascade splits end at far");

  // Candidate edit: valid applies, invalid refused by
  // name and the document is untouched.
  lit59::LightingPanel candidate = panel;
  candidate.exposure = 2.0;
  check(p78::apply_lighting_candidate(&state, &panel,
                                      candidate)
            .empty() &&
            near(panel.exposure, 2.0),
        "valid lighting candidate applies");
  candidate = panel;
  candidate.lights[0].intensity = -1.0;
  const std::string refused =
      p78::apply_lighting_candidate(&state, &panel, candidate);
  check(contains(refused, "LightingIntensityOutOfRange") &&
            near(panel.lights[0].intensity, 3.0),
        "invalid candidate refused by name, panel intact");
  check(state.last_error == refused,
        "refusal kept for display");
  frame([&] {
    result = p78::draw_lighting(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusal");

  // State change through the document: a fourth light
  // appears as a fourth row.
  lit59::Light extra;
  extra.id = "fill";
  extra.kind = lit59::LightKind::Point;
  candidate = panel;
  candidate.lights.push_back(extra);
  check(p78::apply_lighting_candidate(&state, &panel,
                                      candidate)
            .empty(),
        "add fill light via candidate");
  frame([&] {
    result = p78::draw_lighting(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 4, "four rows after add");

  lit59::LightingPanel empty;
  const p78::FrameStats empty_stats = frame([&] {
    result = p78::draw_lighting(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.casters_shown == 0 &&
            empty_stats.vertices > 100,
        "empty lighting draws empty state, shadow defaults");
  check(result.cascade_splits_shown == 4,
        "cascade preview still drawn for empty panel");
  p78::LightingResult null_result =
      p78::draw_lighting(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "lighting null state refused by name");
}

phy60::PhysicsPanel sample_physics() {
  phy60::PhysicsPanel panel;
  phy60::Collider crate;
  crate.id = "crate";
  crate.kind = phy60::ColliderKind::Box;
  check(phy60::add_collider(&panel, crate).empty(),
        "add crate collider");
  phy60::Collider ball;
  ball.id = "ball";
  ball.kind = phy60::ColliderKind::Sphere;
  ball.radius = 0.25;
  ball.is_trigger = true;
  ball.layer = 2;
  check(phy60::add_collider(&panel, ball).empty(),
        "add ball collider");
  phy60::RigidBody body;
  body.id = "crate_body";
  body.collider_id = "crate";
  body.mass = 12.0;
  body.constraint_mask = phy60::kConstraintFreezeRotX |
                         phy60::kConstraintFreezeRotZ;
  check(phy60::add_body(&panel, body).empty(),
        "add crate body");
  return panel;
}

void test_physics(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "physics");
  phy60::PhysicsPanel panel = sample_physics();
  p78::PhysicsState state;
  state.selected_collider = "crate";
  state.selected_body = "crate_body";
  p78::PhysicsResult result;
  const p78::FrameStats stats = frame([&] {
    result = p78::draw_physics(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "physics window visible");
  check(result.colliders_shown == 2 &&
            result.bodies_shown == 1 &&
            result.draw.rows_shown == 3,
        "collider and body rows");
  check(result.triggers_shown == 1, "one trigger shown");
  check(!result.simulated, "simulated=false caliber");
  check(result.validation_error.empty(),
        "physics validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "physics submits geometry");
  check(near(phy60::collider_volume(panel.colliders[0]), 1.0),
        "unit box volume from data layer");
  check(phy60::frozen_axis_count(panel.bodies[0]) == 2,
        "frozen axes counted");

  // Transactional edit + named refusal.
  phy60::Collider edit = panel.colliders[0];
  edit.restitution = 0.5;
  check(phy60::update_collider(&panel, edit).empty() &&
            near(panel.colliders[0].restitution, 0.5),
        "collider update applies");
  edit.restitution = 2.0;
  const std::string refused =
      phy60::update_collider(&panel, edit);
  check(contains(refused, "PhysicsRestitutionOutOfRange") &&
            near(panel.colliders[0].restitution, 0.5),
        "restitution refusal named, document intact");
  check(contains(phy60::remove_collider(&panel, "crate"),
                 "PhysicsColliderInUse"),
        "removing driven collider refused by name");
  frame([&] {
    result = p78::draw_physics(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 3,
        "rows unchanged after refusals");

  // Removing the body then the collider shrinks rows.
  check(phy60::remove_body(&panel, "crate_body").empty(),
        "remove body");
  check(phy60::remove_collider(&panel, "crate").empty(),
        "remove collider after body");
  frame([&] {
    result = p78::draw_physics(title.c_str(), &state, &panel);
  });
  check(result.colliders_shown == 1 &&
            result.bodies_shown == 0,
        "rows shrink after removes");

  phy60::PhysicsPanel empty;
  const p78::FrameStats empty_stats = frame([&] {
    result = p78::draw_physics(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty physics draws empty states");
  p78::PhysicsResult null_result =
      p78::draw_physics(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "physics null state refused by name");
}

aud60::AudioPanel sample_audio() {
  aud60::AudioPanel panel;
  aud60::MixerBus master;
  master.id = "master";
  check(aud60::add_bus(&panel, master).empty(),
        "add master bus");
  aud60::MixerBus music;
  music.id = "music";
  music.parent_id = "master";
  music.volume_db = -6.0;
  aud60::EffectSlot reverb;
  reverb.kind = aud60::EffectKind::Reverb;
  reverb.wet_mix = 0.3;
  music.effects.push_back(reverb);
  check(aud60::add_bus(&panel, music).empty(),
        "add music bus");
  aud60::MixerBus sfx;
  sfx.id = "sfx";
  sfx.parent_id = "master";
  sfx.muted = true;
  check(aud60::add_bus(&panel, sfx).empty(), "add sfx bus");
  aud60::SpatialSource rain;
  rain.id = "rain";
  rain.bus_id = "music";
  rain.priority = 200;
  check(aud60::add_source(&panel, rain).empty(),
        "add rain source");
  aud60::SpatialSource steps;
  steps.id = "steps";
  steps.bus_id = "sfx";
  steps.priority = 50;
  steps.attenuation = aud60::AttenuationModel::Linear;
  check(aud60::add_source(&panel, steps).empty(),
        "add steps source");
  panel.max_voices = 1;
  check(aud60::validate_panel(panel).empty(),
        "sample audio validates");
  return panel;
}

void test_audio(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "audio");
  aud60::AudioPanel panel = sample_audio();
  p78::AudioState state;
  state.selected_bus = "music";
  state.selected_source = "rain";
  p78::AudioResult result;
  const p78::FrameStats stats = frame([&] {
    result = p78::draw_audio(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "audio window visible");
  check(result.buses_shown == 3 && result.sources_shown == 2 &&
            result.draw.rows_shown == 5,
        "bus and source rows");
  check(result.effects_shown == 1, "one effect slot shown");
  check(result.kept_voices == 1 && result.culled_voices == 1,
        "voice cap preview keeps highest priority");
  check(result.validation_error.empty(),
        "audio validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "audio submits geometry");
  const aud60::EffectiveGain gain =
      aud60::effective_gain(panel, "music");
  check(gain.ok() && gain.audible && near(gain.gain_db, -6.0),
        "effective gain sums to master");
  check(!aud60::bus_audible(panel, "sfx"),
        "muted bus inaudible");
  check(near(aud60::attenuation_gain(panel.sources[0], 1.0),
             1.0),
        "attenuation full inside min distance");

  // Transactional edit + named refusals.
  aud60::MixerBus edit = *panel.find_bus("music");
  edit.volume_db = -3.0;
  check(aud60::update_bus(&panel, edit).empty() &&
            near(panel.find_bus("music")->volume_db, -3.0),
        "bus volume update applies");
  edit.volume_db = 99.0;
  const std::string refused = aud60::update_bus(&panel, edit);
  check(contains(refused, "AudioVolumeOutOfRange") &&
            near(panel.find_bus("music")->volume_db, -3.0),
        "volume refusal named, document intact");
  {
    aud60::AudioPanel cyclic = panel;
    aud60::MixerBus sub;
    sub.id = "sub";
    sub.parent_id = "music";
    check(aud60::add_bus(&cyclic, sub).empty(),
          "add sub bus for cycle probe");
    check(contains(aud60::set_bus_parent(&cyclic, "music",
                                         "sub"),
                   "AudioBusParentCycle"),
          "reparent cycle refused by name");
  }
  check(contains(aud60::remove_bus(&panel, "music"),
                 "AudioBusInUse"),
        "removing routed bus refused by name");
  frame([&] {
    result = p78::draw_audio(title.c_str(), &state, &panel);
  });
  check(result.draw.rows_shown == 5,
        "rows unchanged after refusals");

  aud60::AudioPanel empty;
  const p78::FrameStats empty_stats = frame([&] {
    result = p78::draw_audio(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.kept_voices == 0 &&
            empty_stats.vertices > 100,
        "empty audio draws empty states");
  p78::AudioResult null_result =
      p78::draw_audio(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "audio null state refused by name");
}

inp60::InputMap sample_input() {
  inp60::InputMap map;
  inp60::InputAction jump;
  jump.id = "jump";
  jump.kind = inp60::ActionKind::Button;
  check(inp60::add_action(&map, jump).empty(),
        "add jump action");
  inp60::InputAction move;
  move.id = "move_x";
  move.kind = inp60::ActionKind::Axis;
  move.deadzone = 0.2;
  move.sensitivity = 1.5;
  check(inp60::add_action(&map, move).empty(),
        "add move action");
  check(inp60::add_binding(&map, {"jump", "Space", 1.0, false})
            .empty(),
        "bind jump to Space");
  check(inp60::add_binding(
            &map, {"move_x", "LeftStickX", 1.0, false})
            .empty(),
        "bind move to stick");
  check(inp60::add_binding(&map, {"move_x", "KeyA", -1.0, false})
            .empty(),
        "bind move to KeyA scaled");
  return map;
}

void test_input(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "input");
  inp60::InputMap map = sample_input();
  p78::InputState state;
  state.selected_action = "move_x";
  p78::InputResult result;
  const p78::FrameStats stats = frame([&] {
    result =
        p78::draw_input_mapping(title.c_str(), &state, &map);
  });
  check(result.draw.visible && result.draw.open,
        "input window visible");
  check(result.actions_shown == 2 &&
            result.bindings_shown == 3 &&
            result.draw.rows_shown == 5,
        "action and binding rows");
  check(result.conflicts_shown == 0, "no conflicts shown");
  check(result.validation_error.empty(),
        "input validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "input submits geometry");
  const inp60::InputAction* move = map.find_action("move_x");
  check(move != nullptr &&
            near(inp60::apply_axis(*move, 0.1), 0.0) &&
            near(inp60::apply_axis(*move, 1.0), 1.0),
        "axis shaping deadzone and clamp");
  const inp60::SaveResult saved = inp60::save_to_text(map);
  check(saved.ok() &&
            inp60::load_from_text(saved.text).map == map,
        "save form round-trips");

  // Conflict refusal by name, document intact.
  const std::string refused = inp60::add_binding(
      &map, {"move_x", "Space", 1.0, false});
  check(contains(refused, "InputKeyConflict") &&
            map.bindings.size() == 3,
        "key conflict refused by name, map intact");
  inp60::InputAction edit = *move;
  edit.deadzone = 0.3;
  check(inp60::update_action(&map, edit).empty() &&
            near(map.find_action("move_x")->deadzone, 0.3),
        "action update applies");
  edit.deadzone = 2.0;
  check(contains(inp60::update_action(&map, edit),
                 "InputDeadzoneOutOfRange") &&
            near(map.find_action("move_x")->deadzone, 0.3),
        "deadzone refusal named, map intact");
  frame([&] {
    result =
        p78::draw_input_mapping(title.c_str(), &state, &map);
  });
  check(result.draw.rows_shown == 5,
        "rows unchanged after refusals");

  // A directly-constructed invalid map shows its
  // conflict instead of hiding it.
  inp60::InputMap conflicted = map;
  conflicted.bindings.push_back({"jump", "KeyA", 1.0, false});
  frame([&] {
    result = p78::draw_input_mapping(title.c_str(), &state,
                                     &conflicted);
  });
  check(result.conflicts_shown == 1 &&
            contains(result.validation_error,
                     "InputKeyConflict"),
        "conflict surfaced by name");

  inp60::InputMap empty;
  const p78::FrameStats empty_stats = frame([&] {
    result =
        p78::draw_input_mapping(title.c_str(), &state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            empty_stats.vertices > 100,
        "empty input map draws empty state");
  p78::InputResult null_result =
      p78::draw_input_mapping(title.c_str(), nullptr, &map);
  check(contains(null_result.draw.error, "NullRefused"),
        "input null state refused by name");
}

wea64::WeatherPanel sample_weather() {
  wea64::WeatherPanel panel;
  wea64::WeatherPreset storm;
  storm.id = "storm_night";
  storm.settings.state = wea64::WeatherState::Storm;
  storm.settings.precipitation_mm_h = 40.0f;
  storm.settings.wind_speed_mps = 25.0f;
  storm.settings.cloud_cover = 0.95f;
  storm.settings.time_of_day_hours = 22.0f;
  storm.settings.sun_elevation_deg = -20.0f;
  check(wea64::save_preset(&panel, storm).empty(),
        "save storm preset");
  wea64::WeatherPreset morning;
  morning.id = "clear_morning";
  morning.settings.time_of_day_hours = 9.0f;
  morning.settings.sun_elevation_deg = 35.0f;
  check(wea64::save_preset(&panel, morning).empty(),
        "save morning preset");
  check(wea64::validate_panel(panel).empty(),
        "sample weather validates");
  check(!panel.applied_to_scene, "applied_to_scene=false");
  return panel;
}

void test_weather(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "weather");
  wea64::WeatherPanel panel = sample_weather();
  p78::WeatherState78 state;
  state.selected_preset = "storm_night";
  p78::WeatherResult result;
  const p78::FrameStats stats = frame([&] {
    result = p78::draw_weather(title.c_str(), &state, &panel);
  });
  check(result.draw.visible && result.draw.open,
        "weather window visible");
  check(result.presets_shown == 2 &&
            result.draw.rows_shown == 2,
        "preset rows");
  check(!result.applied_to_scene,
        "applied_to_scene=false caliber");
  check(result.draft_valid && !state.draft_dirty,
        "draft synced and valid");
  check(result.validation_error.empty(),
        "weather validation clean");
  check(stats.vertices > 500 && stats.draw_commands >= 1,
        "weather submits geometry");
  const wea64::TransitionPreview preview =
      wea64::preview_transition(
          panel.current,
          panel.find_preset("storm_night")->settings, 0.5f);
  check(preview.ok() && !preview.applied_to_scene &&
            preview.sampled.state == wea64::WeatherState::Storm,
        "transition preview flips at midpoint, not applied");
  check(contains(wea64::apply_to_scene(panel),
                 "WeatherApplyToSceneRefused"),
        "apply to scene refused by name");

  // Draft multi-field transition: rain alone is
  // refused (no precipitation), panel untouched; once
  // precipitation joins the draft it applies.
  state.draft.state = wea64::WeatherState::Rain;
  state.draft_dirty = true;
  const std::string refused =
      p78::apply_weather_draft(&state, &panel);
  check(contains(refused, "WeatherStateContradiction") &&
            panel.current.state == wea64::WeatherState::Clear &&
            state.draft_dirty,
        "rain draft refused by name, panel intact, draft kept");
  frame([&] {
    result = p78::draw_weather(title.c_str(), &state, &panel);
  });
  check(!result.draft_valid && state.draft_dirty,
        "dirty draft survives a frame, shown invalid");
  state.draft.precipitation_mm_h = 8.0f;
  state.draft.cloud_cover = 0.8f;
  check(p78::apply_weather_draft(&state, &panel).empty() &&
            panel.current.state == wea64::WeatherState::Rain &&
            !state.draft_dirty,
        "completed draft applies through set_current");
  frame([&] {
    result = p78::draw_weather(title.c_str(), &state, &panel);
  });
  check(result.draft_valid && result.presets_shown == 2,
        "applied draft redraws clean");

  // Preset apply replaces current only.
  check(wea64::apply_preset(&panel, "clear_morning").empty() &&
            panel.current.state == wea64::WeatherState::Clear &&
            !panel.applied_to_scene,
        "preset apply keeps applied_to_scene=false");
  check(contains(wea64::apply_preset(&panel, "missing"),
                 "WeatherPresetUnknown"),
        "unknown preset refused by name");

  wea64::WeatherPanel empty;
  p78::WeatherState78 empty_state;
  const p78::FrameStats empty_stats = frame([&] {
    result =
        p78::draw_weather(title.c_str(), &empty_state, &empty);
  });
  check(result.draw.rows_shown == 0 &&
            result.presets_shown == 0 &&
            empty_stats.vertices > 100,
        "empty weather draws empty preset state, defaults");
  p78::WeatherResult null_result =
      p78::draw_weather(title.c_str(), nullptr, &panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "weather null state refused by name");
}

void test_combined_frame(const reg::PanelRegistry& registry) {
  lit59::LightingPanel lighting = sample_lighting();
  phy60::PhysicsPanel physics = sample_physics();
  aud60::AudioPanel audio = sample_audio();
  inp60::InputMap input = sample_input();
  wea64::WeatherPanel weather = sample_weather();
  p78::LightingState lighting_state;
  p78::PhysicsState physics_state;
  p78::AudioState audio_state;
  p78::InputState input_state;
  p78::WeatherState78 weather_state;
  const std::string titles[5] = {
      title_of(registry, "lighting"),
      title_of(registry, "physics"),
      title_of(registry, "audio"),
      title_of(registry, "input"),
      title_of(registry, "weather")};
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
    const p78::LightingResult lighting_result =
        p78::draw_lighting(titles[0].c_str(), &lighting_state,
                           &lighting);
    visible_panels += lighting_result.draw.visible ? 1 : 0;
    total_rows += lighting_result.draw.rows_shown;
    place(430.0f, 0.0f);
    const p78::PhysicsResult physics_result =
        p78::draw_physics(titles[1].c_str(), &physics_state,
                          &physics);
    visible_panels += physics_result.draw.visible ? 1 : 0;
    total_rows += physics_result.draw.rows_shown;
    place(860.0f, 0.0f);
    const p78::AudioResult audio_result = p78::draw_audio(
        titles[2].c_str(), &audio_state, &audio);
    visible_panels += audio_result.draw.visible ? 1 : 0;
    total_rows += audio_result.draw.rows_shown;
    place(0.0f, 350.0f);
    const p78::InputResult input_result =
        p78::draw_input_mapping(titles[3].c_str(),
                                &input_state, &input);
    visible_panels += input_result.draw.visible ? 1 : 0;
    total_rows += input_result.draw.rows_shown;
    place(430.0f, 350.0f);
    const p78::WeatherResult weather_result =
        p78::draw_weather(titles[4].c_str(), &weather_state,
                          &weather);
    visible_panels += weather_result.draw.visible ? 1 : 0;
    total_rows += weather_result.draw.rows_shown;
    ImGui::Render();
    return p78::collect_frame_stats();
  };
  draw_all();
  const p78::FrameStats stats = draw_all();
  check(visible_panels == 5, "combined frame shows five");
  check(total_rows == 3 + 3 + 5 + 5 + 2,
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

  test_lighting(registry);
  test_physics(registry);
  test_audio(registry);
  test_input(registry);
  test_weather(registry);
  test_combined_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor78 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
