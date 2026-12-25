// Shuttleforge software-layer integration slice 2
// (2026-12-25): proves the second wave of CPU layers
// compose in one deterministic scene -- weather schedule
// kinds (snow -> rain -> clear) driving snowpack +
// shallow water, touch joystick / WASD source switching
// driving the character controller through wading drag,
// perception + behavior tree + NavGrid fleeing animal,
// slope brake-hold then pond engine-drown vehicle,
// destruction bridge impact cascade, mid-run save /
// restore continuing bit-compatibly (quantized hash)
// with the straight run, and a localized HUD string.
//
// Honesty bounds: CPU software integration only. No RHI,
// GPU, shaders, editor, real network, real audio device,
// or real touch device is touched; real GPU and device
// feel remain NOT_VERIFIED. Precipitation accumulation
// uses a stated time-compression factor (one sim second
// = 180 weather seconds for snow/water accumulation
// only) so a 120 s harness sees measurable snowpack and
// pond rise; character/animal/vehicle run in real time.
// This is a harness convenience, not a physical claim.
// M7 delivery gate untouched; carrier 0/4, template 0/7,
// READY NONE unchanged.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/ai_behavior.h"
#include "weftforge/framework/input_actions.h"
#include "weftforge/framework/localization_accessibility.h"
#include "weftforge/physics/destruction.h"
#include "weftforge/physics/terrain_collision.h"
#include "weftforge/physics/vehicle_dynamics.h"
#include "weftforge/world/save_versioning.h"
#include "weftforge/world/shallow_water.h"
#include "weftforge/world/weather.h"

using wf::Vec3;
namespace ai = wf::ai;
namespace inp = wf::input;
namespace l10n = wf::l10n;
namespace phys = wf::physics;
namespace world = wf::world;

namespace {

constexpr float kDt = 0.1f;
constexpr int kSteps = 1200;          // 120 sim seconds
constexpr int kSaveStep = 600;        // mid rain phase
constexpr float kPrecipCompression = 180.0f;
constexpr float kPondX = 8.0f;
constexpr float kPondSurface = -0.55f;

float smoothstep01(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

// Flat lane at z=0 with a pond bowl at (8,0); a slope
// strip for z>=25 rising eastward (vehicle brake-hold).
float terrain_height(float x, float z) {
  const float dx = x - kPondX;
  const float bowl =
      -1.4f * std::exp(-(dx * dx + z * z) / 18.0f);
  const float strip = smoothstep01((z - 15.0f) / 10.0f);
  // Slope strip fades eastward so the strip transition
  // stays walkable away from the vehicle pad at x=-20
  // (first run: refuge slope 1.25 > NavGrid max 0.9).
  const float u = (x + 20.0f) / 25.0f;
  const float slope =
      0.22f * (x + 20.0f) * strip * std::exp(-u * u);
  return bowl + slope;
}

phys::HeightfieldGrid make_terrain() {
  constexpr std::int32_t kN = 81;
  std::vector<float> heights;
  heights.reserve(kN * kN);
  for (std::int32_t iz = 0; iz < kN; ++iz)
    for (std::int32_t ix = 0; ix < kN; ++ix)
      heights.push_back(
          terrain_height(-40.0f + ix, -40.0f + iz));
  return phys::HeightfieldGrid(Vec3{-40.0f, 0.0f, -40.0f},
                               1.0f, kN, kN,
                               std::move(heights));
}

phys::StructureGraph make_bridge() {
  phys::StructureGraph g;
  auto node = [&g](std::uint32_t id, Vec3 p, float mass,
                   bool anchored) {
    phys::StructureNode n;
    n.id = id;
    n.position = p;
    n.mass_kg = mass;
    n.anchored = anchored;
    REQUIRE(g.add_node(n) == phys::DestructionError::None);
  };
  node(1, Vec3{-4.0f, 2.0f, -12.0f}, 500.0f, true);   // west anchor
  node(2, Vec3{0.0f, 2.0f, -12.0f}, 2000.0f, false);  // deck west
  node(3, Vec3{4.0f, 2.0f, -12.0f}, 2000.0f, false);  // deck mid
  node(4, Vec3{8.0f, 2.0f, -12.0f}, 2000.0f, false);  // deck east
  node(5, Vec3{12.0f, 2.0f, -12.0f}, 500.0f, true);   // east anchor
  auto link = [&g](std::uint32_t a, std::uint32_t b) {
    phys::StructureLink l;
    l.a = a;
    l.b = b;
    l.capacity_n = 100000.0f;
    REQUIRE(g.add_link(l) == phys::DestructionError::None);
  };
  link(1, 2);
  link(2, 3);
  link(3, 4);
  link(4, 5);
  phys::FractureChunk chunk;
  chunk.id = 7;
  chunk.node_ids = {3};
  chunk.half_extents = Vec3{1.8f, 0.25f, 1.2f};
  REQUIRE(g.add_chunk(chunk) ==
          phys::DestructionError::None);
  return g;
}

// Pick the day's weather kinds from the deterministic
// schedule itself: first snow segment, a later heavy
// rain / thunderstorm segment, then a later clear-ish
// segment. Seed scan is deterministic; the harness then
// compresses those segments into 30 s / 40 s / 50 s.
struct PhaseKinds {
  world::WeatherKind snow;
  world::WeatherKind rain;
  world::WeatherKind clear;
  std::uint64_t seed = 0;
};

PhaseKinds pick_phase_kinds() {
  for (std::uint64_t seed = 1; seed <= 2000; ++seed) {
    auto schedule =
        world::weather_schedule_for_day(seed, 0, -1.0f);
    int stage = 0;
    PhaseKinds out{world::WeatherKind::Snow,
                   world::WeatherKind::HeavyRain,
                   world::WeatherKind::Clear, seed};
    for (const auto& seg : schedule) {
      if (stage == 0 && seg.kind == world::WeatherKind::Snow) {
        out.snow = seg.kind;
        stage = 1;
      } else if (stage == 1 &&
                 (seg.kind == world::WeatherKind::HeavyRain ||
                  seg.kind ==
                      world::WeatherKind::Thunderstorm)) {
        out.rain = seg.kind;
        stage = 2;
      } else if (stage == 2 &&
                 (seg.kind == world::WeatherKind::Clear ||
                  seg.kind ==
                      world::WeatherKind::PartlyCloudy)) {
        out.clear = seg.kind;
        stage = 3;
        break;
      }
    }
    if (stage == 3) {
      // Schedule lookup agrees with the picked order.
      REQUIRE(world::weather_segment_at(schedule, 12.0f) !=
              nullptr);
      return out;
    }
  }
  REQUIRE(false);  // no seed produced snow->rain->clear
  return {world::WeatherKind::Snow,
          world::WeatherKind::HeavyRain,
          world::WeatherKind::Clear, 0};
}

struct Metrics {
  std::uint64_t hash = 0;
  std::vector<std::string> events;
  float peak_snow_m = 0.0f;
  float final_snow_m = 0.0f;
  float pond_depth_rain_start = 0.0f;
  float pond_depth_rain_end = 0.0f;
  double water_residual_m3 = 0.0;
  float dry_speed = 0.0f;
  float pond_speed = 0.0f;
  float char_final_x = 0.0f;
  float char_ground_err = 0.0f;
  int alert_step = -1;
  float dist_at_alert = 0.0f;
  float dist_after_alert = 0.0f;
  int graze_ticks = 0;
  bool refuge_reached = false;
  float animal_refuge_dist = 0.0f;
  float path_wall_cross_x = -999.0f;
  float vehicle_park_displacement = 0.0f;
  bool brake_hold_seen = false;
  bool drowned_seen = false;
  float vehicle_final_speed = 0.0f;
  float vehicle_drown_displacement = 0.0f;
  std::size_t bridge_standing_before = 0;
  std::size_t bridge_standing_after = 0;
  bool touch_hidden_after_wasd = false;
  bool move_preserved_on_switch = false;
  bool touch_restored = false;
  std::size_t switch_events = 0;
  float coupled_exposure_drop_ev = 0.0f;
  std::string hud;
  // Final-state diagnostics (also used to localize any
  // save/restore divergence to a layer).
  Vec3 char_final_pos{};
  Vec3 animal_final_pos{};
  Vec3 vehicle_final_pos{};
  float final_cloud_cover = 0.0f;
  float final_precip_mm_h = 0.0f;
  float final_temperature_c = 0.0f;
  float pond_final_depth = 0.0f;
  double water_final_volume_m3 = 0.0;
};

class Sim {
 public:
  explicit Sim(PhaseKinds kinds)
      : kinds_(kinds),
        terrain_(make_terrain()),
        nav_(terrain_, 0.9f),
        weather_(kinds.snow),
        water_(world::ShallowWater::from_heightfield(terrain_)),
        character_(phys::CharacterConfig{},
                   Vec3{-34.0f,
                        terrain_height(-34.0f, 0.0f), 0.0f}),
        vehicle_(phys::VehicleParams{}),
        bridge_(make_bridge()),
        joystick_(inp::JoystickConfig{}),
        switcher_(true),
        action_map_(inp::default_action_map()) {
    REQUIRE(terrain_.valid());
    REQUIRE(nav_.valid());
    REQUIRE(water_.valid());
    REQUIRE(action_map_.find("move") != nullptr);
    // Pre-fill the pond to a still surface.
    for (std::int32_t iz = 0; iz < terrain_.nz(); ++iz)
      for (std::int32_t ix = 0; ix < terrain_.nx(); ++ix) {
        const float bed = terrain_.height_at_index(ix, iz);
        if (bed < kPondSurface)
          REQUIRE(water_.set_depth(ix, iz,
                                   kPondSurface - bed) ==
                  world::WaterError::None);
      }
    // Obstacle wall the fleeing animal must route around:
    // z=14, x in [-12,12]; gap to the east.
    for (std::int32_t ix = 28; ix <= 52; ++ix)
      REQUIRE(nav_.set_blocked(ix, 54, true));
    // Vehicle parked facing uphill on the slope strip.
    const float gy = terrain_height(-20.0f, 25.0f);
    vehicle_.reset(
        Vec3{-20.0f,
             gy + vehicle_.params().rest_height_m(), 25.0f},
        0.0f);
    vehicle_park_start_ = vehicle_.position();
    metrics_.bridge_standing_before =
        bridge_.evaluate_now().events.empty()
            ? bridge_.standing_nodes()
            : 0;
    blackboard_.set("alert", ai::BbValue(false));
    bt_ = ai::bt_selector({
        ai::bt_sequence({
            ai::bt_condition("alert", ai::BbValue(true)),
            ai::bt_action([this](double dt, ai::Blackboard&) {
              return flee_tick(dt);
            }),
        }),
        ai::bt_action([this](double, ai::Blackboard&) {
          ++metrics_.graze_ticks;
          return ai::BtStatus::Success;
        }),
    });
    // Touch joystick claimed at full east deflection.
    REQUIRE(joystick_.touch_down(1, inp::Vec2{190.0f, 520.0f}));
    switcher_.set_move(joystick_.output());
  }

  Sim(const Sim&) = delete;
  Sim& operator=(const Sim&) = delete;

  void step() {
    const double now_s = step_ * kDt;
    // ---- input source script --------------------------
    inp::Vec2 move{1.0f, 0.0f};
    if (step_ < 450) {
      move = joystick_.output();
    } else if (step_ == 450) {
      const inp::Vec2 before = switcher_.move();
      REQUIRE(joystick_.touch_up(1));
      switcher_.on_keyboard_activity(now_s);  // WASD
      metrics_.touch_hidden_after_wasd =
          !switcher_.touch_controls_visible();
      metrics_.move_preserved_on_switch =
          switcher_.move().x == before.x &&
          switcher_.move().y == before.y;
      events_.push_back("wasd_switch");
      move = inp::Vec2{1.0f, 0.0f};
    } else if (step_ < 900) {
      move = inp::Vec2{1.0f, 0.0f};  // held D key vector
    } else if (step_ == 900) {
      switcher_.on_touch_activity(now_s);
      REQUIRE(joystick_.touch_down(2, inp::Vec2{190.0f, 520.0f}));
      metrics_.touch_restored =
          switcher_.touch_controls_visible();
      events_.push_back("touch_restore");
      move = joystick_.output();
    } else {
      move = joystick_.output();
    }
    switcher_.set_move(move);
    inp::ActionState actions;
    actions.set_analog2d("move", move);
    const inp::Vec2 action_move = actions.analog2d("move");

    // ---- weather phases from the day schedule ---------
    if (step_ == 300)
      REQUIRE(weather_.transition_to(kinds_.rain, 10.0f) ==
              world::WeatherError::None);
    if (step_ == 700)
      REQUIRE(weather_.transition_to(kinds_.clear, 10.0f) ==
              world::WeatherError::None);
    if (step_ == 300)
      metrics_.pond_depth_rain_start = pond_center_depth();
    if (step_ == 700)
      metrics_.pond_depth_rain_end = pond_center_depth();
    REQUIRE(weather_.update(kDt) == world::WeatherError::None);
    const world::WeatherParams& wp = weather_.params();
    REQUIRE(snowpack_.update(kDt * kPrecipCompression, wp) ==
            world::WeatherError::None);
    metrics_.peak_snow_m =
        std::max(metrics_.peak_snow_m, snowpack_.depth_m());
    const float liquid_mm_h =
        wp.precip_mm_h * (1.0f - wp.snow_fraction);
    REQUIRE(water_.step(kDt,
                        liquid_mm_h * kPrecipCompression,
                        0.0f) == world::WaterError::None);
    if (step_ == 650) {
      // M8 coupling: rain cloud eats noon exposure.
      world::DayEnvInput env;
      env.exposure_ev = 1.3f;
      env.fog_start_m = 300.0f;
      env.fog_end_m = 900.0f;
      env.sun_elevation_deg = 55.0f;
      const auto coupled = world::couple_weather_env(env, wp);
      const auto clear = world::couple_weather_env(
          env, world::weather_preset(world::WeatherKind::Clear));
      metrics_.coupled_exposure_drop_ev =
          clear.exposure_ev - coupled.exposure_ev;
      REQUIRE(coupled.fog_end_m <= clear.fog_end_m);
      metrics_.hud = make_hud();
    }

    // ---- character wading east ------------------------
    const Vec3 char_before = character_.state().position;
    float drag = 0.0f;
    if (auto w = water_.wading_at(char_before.x, char_before.z))
      drag = w->drag_factor;
    phys::CharacterInput ci;
    ci.move_dir = Vec3{action_move.x, 0.0f, -action_move.y};
    ci.speed = 0.6f * (1.0f - 0.6f * drag);
    character_.step(kDt, ci, terrain_);
    const Vec3 char_after = character_.state().position;
    const float inst_speed =
        (char_after.x - char_before.x) / kDt;
    if (char_before.x >= -20.0f && char_before.x <= -10.0f) {
      dry_speed_sum_ += inst_speed;
      ++dry_speed_n_;
    }
    if (char_before.x >= 5.0f && char_before.x <= 11.0f) {
      pond_speed_sum_ += inst_speed;
      ++pond_speed_n_;
    }

    // ---- animal perception + behavior tree ------------
    ai::Sensor sensor;
    sensor.position = animal_pos_ + Vec3{0.0f, 1.5f, 0.0f};
    sensor.forward = animal_forward_;
    sensor.fov_degrees = 120.0f;
    sensor.sight_range = 25.0f;
    sensor.hearing_range = 20.0f;
    ai::Stimulus stim;
    stim.position = char_after + Vec3{0.0f, 1.5f, 0.0f};
    stim.loudness = 0.6f;
    // No occlusion callback: line-of-sight NOT claimed.
    const ai::PerceptionResult seen =
        ai::perceive(sensor, stim, nullptr);
    memory_.observe(seen, char_after);
    memory_.update(kDt);
    if (seen.seen && !alert_) {
      alert_ = true;
      blackboard_.set("alert", ai::BbValue(true));
      metrics_.alert_step = step_;
      metrics_.dist_at_alert = seen.distance;
      events_.push_back("animal_alert");
    }
    if (metrics_.alert_step >= 0 &&
        step_ == metrics_.alert_step + 100)
      metrics_.dist_after_alert =
          (animal_pos_ - char_after).length();
    bt_.tick(kDt, blackboard_);

    // ---- vehicle: brake hold, then pond drown ---------
    if (step_ == 800) {
      const float gy = terrain_height(kPondX, 0.0f);
      vehicle_.reset(
          Vec3{kPondX,
               gy + vehicle_.params().rest_height_m(), 0.0f},
          0.0f);
      vehicle_mode_ = 1;
      vehicle_drown_start_ = vehicle_.position();
      events_.push_back("vehicle_to_pond");
    }
    phys::VehicleDriveInput drive;
    if (vehicle_mode_ == 0) {
      drive.brake = 1.0f;
    } else {
      drive.throttle = 1.0f;
    }
    auto wading = water_.wading_at(vehicle_.position().x,
                                   vehicle_.position().z);
    for (int sub = 0; sub < 2; ++sub)
      REQUIRE(vehicle_.step(drive, kDt * 0.5f, &terrain_,
                            wading) ==
              phys::VehicleError::None);
    if (vehicle_mode_ == 0) {
      metrics_.brake_hold_seen =
          metrics_.brake_hold_seen ||
          vehicle_.telemetry().brake_hold;
      metrics_.vehicle_park_displacement =
          (vehicle_.position() - vehicle_park_start_).length();
    } else if (vehicle_.telemetry().engine_drowned &&
               !metrics_.drowned_seen) {
      metrics_.drowned_seen = true;
      events_.push_back("engine_drowned");
    }

    // ---- bridge impact cascade ------------------------
    if (step_ == 950) {
      phys::ImpactResult r = bridge_.apply_impact(
          Vec3{4.0f, 2.0f, -12.0f}, 300000.0f, 4.5f,
          Vec3{0.0f, -1.0f, 0.0f});
      REQUIRE(r.error == phys::DestructionError::None);
      for (const auto& e : r.events) {
        switch (e.kind) {
          case phys::DestructionEventKind::LinkBroken:
            events_.push_back("bridge_link_broken");
            break;
          case phys::DestructionEventKind::NodeCracked:
            events_.push_back("bridge_node_cracked");
            break;
          case phys::DestructionEventKind::NodeBroken:
            events_.push_back("bridge_node_broken");
            break;
          case phys::DestructionEventKind::ComponentFalling:
            events_.push_back("bridge_component_falling");
            break;
          case phys::DestructionEventKind::ChunkDetached:
            events_.push_back("bridge_chunk_detached");
            break;
        }
      }
      metrics_.bridge_standing_after = bridge_.standing_nodes();
    }
    ++step_;
  }

  // ---- save / restore ---------------------------------
  world::SaveValue snapshot() const {
    world::SaveObject o;
    o["step"] = world::SaveValue(
        static_cast<std::int64_t>(step_));
    o["weather_kind"] = world::SaveValue(static_cast<std::int64_t>(
        static_cast<std::uint8_t>(weather_.kind())));
    const world::WeatherParams& p = weather_.params();
    {
      world::SaveArray params;
      params.push_back(
          world::SaveValue(static_cast<double>(p.cloud_cover)));
      params.push_back(
          world::SaveValue(static_cast<double>(p.precip_mm_h)));
      params.push_back(world::SaveValue(
          static_cast<double>(p.snow_fraction)));
      params.push_back(world::SaveValue(
          static_cast<double>(p.visibility_m)));
      params.push_back(world::SaveValue(
          static_cast<double>(p.wind_speed_ms)));
      params.push_back(
          world::SaveValue(static_cast<double>(p.wind_dir_rad)));
      params.push_back(world::SaveValue(
          static_cast<double>(p.temperature_c)));
      params.push_back(world::SaveValue(
          static_cast<double>(p.lightning_per_min)));
      o["weather_params"] =
          world::SaveValue(std::move(params));
    }
    o["snow_depth_m"] =
        world::SaveValue(static_cast<double>(snowpack_.depth_m()));
    world::SaveArray water_entries;
    for (std::int32_t iz = 0; iz < water_.nz(); ++iz)
      for (std::int32_t ix = 0; ix < water_.nx(); ++ix) {
        const float d = water_.depth_at_index(ix, iz);
        if (d > 1e-6f) {
          world::SaveArray pair;
          pair.reserve(2);
          pair.emplace_back(static_cast<std::int64_t>(
              iz * water_.nx() + ix));
          pair.emplace_back(static_cast<double>(d));
          water_entries.emplace_back();
          water_entries.back().v = std::move(pair);
        }
      }
    o["water_entries"].v = std::move(water_entries);
    auto vec3 = [](Vec3 v) {
      world::SaveArray a;
      a.push_back(world::SaveValue(static_cast<double>(v.x)));
      a.push_back(world::SaveValue(static_cast<double>(v.y)));
      a.push_back(world::SaveValue(static_cast<double>(v.z)));
      return world::SaveValue(std::move(a));
    };
    o["char_pos"] = vec3(character_.state().position);
    o["animal_pos"] = vec3(animal_pos_);
    o["animal_forward"] = vec3(animal_forward_);
    o["alert"] = world::SaveValue(alert_);
    o["memory_confidence"] =
        world::SaveValue(static_cast<double>(memory_.confidence));
    world::SaveArray path;
    for (const Vec3& pt : path_points_)
      path.push_back(vec3(pt));
    o["animal_path"] = world::SaveValue(std::move(path));
    o["animal_wp"] = world::SaveValue(
        static_cast<std::int64_t>(path_wp_));
    o["vehicle_pos"] = vec3(vehicle_.position());
    o["vehicle_heading"] = world::SaveValue(
        static_cast<double>(vehicle_.heading_rad()));
    o["vehicle_mode"] = world::SaveValue(
        static_cast<std::int64_t>(vehicle_mode_));
    o["active_source"] = world::SaveValue(static_cast<std::int64_t>(
        static_cast<int>(switcher_.active())));
    o["refuge_reached"] =
        world::SaveValue(metrics_.refuge_reached);
    o["drowned_seen"] = world::SaveValue(metrics_.drowned_seen);
    o["brake_hold_seen"] =
        world::SaveValue(metrics_.brake_hold_seen);
    world::SaveArray ev;
    for (const auto& e : events_)
      ev.push_back(world::SaveValue(e));
    o["events"] = world::SaveValue(std::move(ev));
    return world::SaveValue(std::move(o));
  }

  void restore(const world::SaveValue& doc) {
    auto get_double = [&doc](const char* key) {
      const world::SaveValue* v = doc.find(key);
      REQUIRE(v != nullptr);
      const double* d = std::get_if<double>(&v->v);
      REQUIRE(d != nullptr);
      return static_cast<float>(*d);
    };
    auto get_int = [&doc](const char* key) {
      const world::SaveValue* v = doc.find(key);
      REQUIRE(v != nullptr);
      const std::int64_t* i = std::get_if<std::int64_t>(&v->v);
      REQUIRE(i != nullptr);
      return static_cast<int>(*i);
    };
    auto get_vec3 = [&doc](const char* key) {
      const world::SaveValue* v = doc.find(key);
      REQUIRE(v != nullptr);
      const world::SaveArray* a =
          std::get_if<world::SaveArray>(&v->v);
      REQUIRE((a != nullptr && a->size() == 3));
      Vec3 out;
      out.x = static_cast<float>(
          std::get<double>((*a)[0].v));
      out.y = static_cast<float>(
          std::get<double>((*a)[1].v));
      out.z = static_cast<float>(
          std::get<double>((*a)[2].v));
      return out;
    };
    step_ = get_int("step");
    // Weather: rebuild with saved kind, land exactly on
    // saved params via a completed custom transition.
    // (Save point is chosen outside any transition.)
    const auto kind = static_cast<world::WeatherKind>(
        static_cast<std::uint8_t>(get_int("weather_kind")));
    weather_ = world::WeatherSystem(kind);
    world::WeatherParams p;
    {
      const world::SaveValue* v = doc.find("weather_params");
      REQUIRE(v != nullptr);
      const world::SaveArray* a =
          std::get_if<world::SaveArray>(&v->v);
      REQUIRE((a != nullptr && a->size() == 8));
      auto f = [&a](std::size_t i) {
        return static_cast<float>(std::get<double>((*a)[i].v));
      };
      p.cloud_cover = f(0);
      p.precip_mm_h = f(1);
      p.snow_fraction = f(2);
      p.visibility_m = f(3);
      p.wind_speed_ms = f(4);
      p.wind_dir_rad = f(5);
      p.temperature_c = f(6);
      p.lightning_per_min = f(7);
    }
    REQUIRE(weather_.transition_to(kind, 0.001f, &p) ==
            world::WeatherError::None);
    REQUIRE(weather_.update(0.001f) ==
            world::WeatherError::None);
    // Snowpack has no setter; rebuild depth through one
    // crafted accumulation hour below freezing.
    snowpack_ = world::Snowpack{};
    const float snow_depth = get_double("snow_depth_m");
    if (snow_depth > 0.0f) {
      world::WeatherParams sp;
      sp.cloud_cover = 0.9f;
      sp.precip_mm_h = snow_depth * 100.0f;
      sp.snow_fraction = 1.0f;
      sp.visibility_m = 3000.0f;
      sp.wind_speed_ms = 0.0f;
      sp.temperature_c = -3.0f;
      REQUIRE(snowpack_.update(3600.0f, sp) ==
              world::WeatherError::None);
    }
    // Water: fresh grid, exact saved depths.
    water_ = world::ShallowWater::from_heightfield(terrain_);
    {
      const world::SaveValue* v = doc.find("water_entries");
      REQUIRE(v != nullptr);
      const world::SaveArray* a =
          std::get_if<world::SaveArray>(&v->v);
      REQUIRE(a != nullptr);
      for (const auto& entry : *a) {
        const world::SaveArray* pair =
            std::get_if<world::SaveArray>(&entry.v);
        REQUIRE((pair != nullptr && pair->size() == 2));
        const auto idx = static_cast<std::int32_t>(
            std::get<std::int64_t>((*pair)[0].v));
        const float depth = static_cast<float>(
            std::get<double>((*pair)[1].v));
        REQUIRE(water_.set_depth(idx % water_.nx(),
                                 idx / water_.nx(), depth) ==
                world::WaterError::None);
      }
    }
    character_ = phys::CharacterController(
        phys::CharacterConfig{}, get_vec3("char_pos"));
    animal_pos_ = get_vec3("animal_pos");
    animal_forward_ = get_vec3("animal_forward");
    {
      const world::SaveValue* v = doc.find("alert");
      REQUIRE(v != nullptr);
      alert_ = std::get<bool>(v->v);
      blackboard_.set("alert", ai::BbValue(alert_));
    }
    memory_.confidence = get_double("memory_confidence");
    memory_.has_last_known = alert_;
    path_points_.clear();
    {
      const world::SaveValue* v = doc.find("animal_path");
      REQUIRE(v != nullptr);
      const world::SaveArray* a =
          std::get_if<world::SaveArray>(&v->v);
      REQUIRE(a != nullptr);
      for (const auto& pt : *a) {
        const world::SaveArray* c =
            std::get_if<world::SaveArray>(&pt.v);
        REQUIRE((c != nullptr && c->size() == 3));
        path_points_.push_back(Vec3{
            static_cast<float>(std::get<double>((*c)[0].v)),
            static_cast<float>(std::get<double>((*c)[1].v)),
            static_cast<float>(std::get<double>((*c)[2].v))});
      }
    }
    path_wp_ = static_cast<std::size_t>(get_int("animal_wp"));
    vehicle_.reset(get_vec3("vehicle_pos"),
                   get_double("vehicle_heading"));
    vehicle_mode_ = get_int("vehicle_mode");
    // Input source: replay the switch that produced the
    // saved state (save point is in keyboard mode, the
    // joystick is unclaimed there).
    if (get_int("active_source") ==
        static_cast<int>(inp::ActiveSource::KeyboardMouse)) {
      REQUIRE(joystick_.touch_up(1));
      switcher_.on_keyboard_activity(step_ * kDt);
    }
    events_.clear();
    {
      const world::SaveValue* v = doc.find("events");
      REQUIRE(v != nullptr);
      const world::SaveArray* a =
          std::get_if<world::SaveArray>(&v->v);
      REQUIRE(a != nullptr);
      for (const auto& e : *a)
        events_.push_back(std::get<std::string>(e.v));
    }
    metrics_.alert_step = alert_ ? 0 : -1;  // already alerted
    auto get_bool = [&doc](const char* key) {
      const world::SaveValue* v = doc.find(key);
      REQUIRE(v != nullptr);
      return std::get<bool>(v->v);
    };
    metrics_.refuge_reached = get_bool("refuge_reached");
    metrics_.drowned_seen = get_bool("drowned_seen");
    metrics_.brake_hold_seen = get_bool("brake_hold_seen");
  }

  Metrics finish() {
    metrics_.events = events_;
    metrics_.final_snow_m = snowpack_.depth_m();
    metrics_.water_residual_m3 =
        water_.accounting().balance_residual_m3;
    metrics_.dry_speed =
        dry_speed_n_ ? dry_speed_sum_ / dry_speed_n_ : 0.0f;
    metrics_.pond_speed =
        pond_speed_n_ ? pond_speed_sum_ / pond_speed_n_ : 0.0f;
    const Vec3 cp = character_.state().position;
    metrics_.char_final_x = cp.x;
    if (auto s = terrain_.sample(cp.x, cp.z))
      metrics_.char_ground_err = std::fabs(cp.y - s->height);
    metrics_.animal_refuge_dist =
        (animal_pos_ - refuge_).length();
    metrics_.vehicle_final_speed =
        vehicle_.telemetry().speed_mps;
    metrics_.vehicle_drown_displacement =
        (vehicle_.position() - vehicle_drown_start_).length();
    metrics_.switch_events = switcher_.events().size();
    metrics_.char_final_pos = cp;
    metrics_.animal_final_pos = animal_pos_;
    metrics_.vehicle_final_pos = vehicle_.position();
    metrics_.final_cloud_cover = weather_.params().cloud_cover;
    metrics_.final_precip_mm_h = weather_.params().precip_mm_h;
    metrics_.final_temperature_c =
        weather_.params().temperature_c;
    metrics_.pond_final_depth = pond_center_depth();
    metrics_.water_final_volume_m3 = water_.total_volume_m3();
    metrics_.hash = world_hash();
    return metrics_;
  }

 private:
  float pond_center_depth() const {
    auto d = water_.depth_at(kPondX, 0.0f);
    return d ? *d : -1.0f;
  }

  std::string make_hud() {
    l10n::StringTable table;
    REQUIRE(table.add("en", "hud.weather",
                      "Weather: {0}, snowpack {1} cm") ==
            l10n::L10nError::None);
    REQUIRE(table.add("zh-CN", "hud.weather",
                      "天气：{0}，积雪 {1} 厘米") ==
            l10n::L10nError::None);
    const std::string templ = table.get("zh-CN", "hud.weather");
    auto formatted = l10n::StringTable::format(
        templ,
        {"降雨", std::to_string(static_cast<int>(
                     snowpack_.depth_m() * 100.0f + 0.5f))});
    REQUIRE(formatted.second == l10n::L10nError::None);
    REQUIRE(formatted.first.has_value());
    // Missing key falls back to the key and is reported.
    REQUIRE(table.get("zh-CN", "hud.missing") == "hud.missing");
    REQUIRE(table.missing_report().count("zh-CN:hud.missing") ==
            1);
    // Placeholder mismatch is a named reject.
    auto bad = l10n::StringTable::format(templ, {"降雨"});
    REQUIRE(bad.second == l10n::L10nError::PlaceholderMismatch);
    return *formatted.first;
  }

  ai::BtStatus flee_tick(double dt) {
    if (path_points_.empty()) {
      ai::NavPath path = nav_.find_path(
          animal_pos_.x, animal_pos_.z, refuge_.x, refuge_.z);
      REQUIRE(path.result == ai::NavResult::Ok);
      REQUIRE(path.points.size() >= 2);
      path_points_ = path.points;
      path_wp_ = 1;
      float cross_x = 1e9f;
      for (const Vec3& pt : path_points_)
        if (pt.z >= 13.0f) cross_x = std::min(cross_x, pt.x);
      metrics_.path_wall_cross_x = cross_x;
      events_.push_back("animal_path_planned");
    }
    if ((animal_pos_ - refuge_).length() < 1.5f) {
      if (!metrics_.refuge_reached) {
        metrics_.refuge_reached = true;
        events_.push_back("animal_refuge");
      }
      return ai::BtStatus::Success;
    }
    while (path_wp_ < path_points_.size() &&
           (path_points_[path_wp_] - animal_pos_).length() <
               0.6f)
      ++path_wp_;
    if (path_wp_ >= path_points_.size())
      return ai::BtStatus::Success;
    Vec3 to = path_points_[path_wp_] - animal_pos_;
    to.y = 0.0f;
    const float dist = to.length();
    if (dist > 1e-4f) {
      animal_forward_ = to.normalized();
      const float step_len =
          std::min(dist, 2.5f * static_cast<float>(dt));
      animal_pos_ = animal_pos_ + animal_forward_ * step_len;
      if (auto s =
              terrain_.sample(animal_pos_.x, animal_pos_.z))
        animal_pos_.y = s->height;
    }
    return ai::BtStatus::Running;
  }

  std::uint64_t world_hash() const {
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](std::uint64_t v) {
      h ^= v;
      h *= 1099511628211ull;
    };
    auto mixf = [&mix](float v, float scale) {
      mix(static_cast<std::uint64_t>(
          std::llround(static_cast<double>(v) * scale)));
    };
    mix(static_cast<std::uint64_t>(step_));
    const Vec3 cp = character_.state().position;
    mixf(cp.x, 10000.0f);
    mixf(cp.y, 10000.0f);
    mixf(cp.z, 10000.0f);
    mixf(animal_pos_.x, 10000.0f);
    mixf(animal_pos_.z, 10000.0f);
    mix(alert_ ? 1u : 0u);
    mixf(vehicle_.position().x, 10000.0f);
    mixf(vehicle_.position().z, 10000.0f);
    mixf(vehicle_.heading_rad(), 10000.0f);
    mix(vehicle_.telemetry().engine_drowned ? 1u : 0u);
    mixf(snowpack_.depth_m(), 10000.0f);
    const world::WeatherParams& p = weather_.params();
    mixf(p.cloud_cover, 10000.0f);
    mixf(p.precip_mm_h, 10000.0f);
    mixf(p.temperature_c, 10000.0f);
    for (std::int32_t iz = 0; iz < water_.nz(); iz += 2)
      for (std::int32_t ix = 0; ix < water_.nx(); ix += 2)
        mixf(water_.depth_at_index(ix, iz), 100000.0f);
    mix(bridge_.state_hash());
    mix(switcher_.events().size());
    mix(static_cast<std::uint64_t>(switcher_.active()));
    for (const auto& e : events_)
      for (char c : e) mix(static_cast<unsigned char>(c));
    return h;
  }

  PhaseKinds kinds_;
  phys::HeightfieldGrid terrain_;
  ai::NavGrid nav_;
  world::WeatherSystem weather_;
  world::Snowpack snowpack_;
  world::ShallowWater water_;
  phys::CharacterController character_;
  phys::VehicleDynamics vehicle_;
  phys::StructureGraph bridge_;
  inp::VirtualJoystick joystick_;
  inp::SourceSwitcher switcher_;
  inp::ActionMap action_map_;
  ai::Blackboard blackboard_;
  ai::BtNode bt_;
  ai::PerceptionMemory memory_;
  Vec3 animal_pos_{0.0f, terrain_height(0.0f, 8.0f), 8.0f};
  Vec3 animal_forward_{-1.0f, 0.0f, 0.0f};
  Vec3 refuge_{18.0f, terrain_height(18.0f, 20.0f), 20.0f};
  std::vector<Vec3> path_points_;
  std::size_t path_wp_ = 0;
  bool alert_ = false;
  int vehicle_mode_ = 0;
  Vec3 vehicle_park_start_{};
  Vec3 vehicle_drown_start_{};
  int step_ = 0;
  std::vector<std::string> events_;
  Metrics metrics_;
  float dry_speed_sum_ = 0.0f;
  float pond_speed_sum_ = 0.0f;
  int dry_speed_n_ = 0;
  int pond_speed_n_ = 0;
};

Metrics run_straight(const PhaseKinds& kinds) {
  auto sim = std::make_unique<Sim>(kinds);
  for (int i = 0; i < kSteps; ++i) sim->step();
  return sim->finish();
}

Metrics run_save_restore(const PhaseKinds& kinds) {
  auto sim = std::make_unique<Sim>(kinds);
  for (int i = 0; i < kSaveStep; ++i) sim->step();
  // Save through the real envelope + slot manager.
  const std::string bytes = world::pack_save(
      world::kSaveDocCurrentVersion, sim->snapshot());
  world::SlotManager slots;
  world::SlotMeta meta;
  meta.label = "integration-slice2";
  meta.play_seconds = kSaveStep * kDt;
  REQUIRE(slots.save("slot1", bytes, meta) ==
          world::SaveError::None);
  auto loaded = slots.load("slot1");
  REQUIRE(loaded.ok());
  world::UnpackedSave unpacked =
      world::unpack_save(loaded.bytes);
  REQUIRE(unpacked.ok());
  REQUIRE(unpacked.version == world::kSaveDocCurrentVersion);
  // A flipped payload byte is a named CRC reject.
  std::string corrupt = bytes;
  corrupt.back() = static_cast<char>(corrupt.back() ^ 0x5a);
  REQUIRE(world::unpack_save(corrupt).error ==
          world::SaveError::CrcMismatch);
  auto fresh = std::make_unique<Sim>(kinds);
  fresh->restore(unpacked.doc);
  sim = std::move(fresh);
  for (int i = kSaveStep; i < kSteps; ++i) sim->step();
  return sim->finish();
}

int event_index(const std::vector<std::string>& events,
                const std::string& name) {
  for (std::size_t i = 0; i < events.size(); ++i)
    if (events[i] == name) return static_cast<int>(i);
  return -1;
}

}  // namespace

TEST_CASE(
    "integration slice 2: weather/water/input/AI/vehicle/"
    "destruction/save compose",
    "[integration][weather][water][input][ai][vehicle]"
    "[destruction][save][l10n]") {
  const PhaseKinds kinds = pick_phase_kinds();
  const Metrics a = run_straight(kinds);
  const Metrics b = run_save_restore(kinds);
  const Metrics c = run_straight(kinds);

#ifdef WF_SLICE2_DEBUG
  auto dump = [](const char* tag, const Metrics& m) {
    std::printf(
        "%s hash=%016llx char=(%.5f,%.5f,%.5f) "
        "animal=(%.5f,%.5f) vehicle=(%.5f,%.5f) snow=%.6f "
        "cloud=%.5f precip=%.5f temp=%.5f pond=%.6f "
        "volume=%.4f switch=%zu events=%zu\n",
        tag, (unsigned long long)m.hash, m.char_final_pos.x,
        m.char_final_pos.y, m.char_final_pos.z,
        m.animal_final_pos.x, m.animal_final_pos.z,
        m.vehicle_final_pos.x, m.vehicle_final_pos.z,
        m.final_snow_m, m.final_cloud_cover,
        m.final_precip_mm_h, m.final_temperature_c,
        m.pond_final_depth, m.water_final_volume_m3,
        m.switch_events, m.events.size());
    std::printf(
        "  peak_snow=%.4f pond_rain=%.4f->%.4f dry=%.3f "
        "pond_speed=%.3f alert_step=%d dist=%.2f->%.2f "
        "graze=%d wall_cross_x=%.2f park_disp=%.4f "
        "drown_disp=%.4f final_speed=%.3f bridge=%zu->%zu "
        "exposure_drop=%.2f hud=%s\n",
        m.peak_snow_m, m.pond_depth_rain_start,
        m.pond_depth_rain_end, m.dry_speed, m.pond_speed,
        m.alert_step, m.dist_at_alert, m.dist_after_alert,
        m.graze_ticks, m.path_wall_cross_x,
        m.vehicle_park_displacement,
        m.vehicle_drown_displacement, m.vehicle_final_speed,
        m.bridge_standing_before, m.bridge_standing_after,
        m.coupled_exposure_drop_ev, m.hud.c_str());
    for (const auto& e : m.events)
      std::printf("  ev %s\n", e.c_str());
  };
  dump("A straight", a);
  dump("B restored", b);
  dump("C straight", c);
#endif
  // Determinism + save/restore continuation equality.
  REQUIRE(a.hash == c.hash);
  REQUIRE(a.hash == b.hash);
  REQUIRE(a.events == b.events);

  // Weather -> snowpack accumulate then melt away;
  // rain -> pond depth rises, volume accounting closes.
  REQUIRE(a.peak_snow_m > 0.035f);
  REQUIRE(a.final_snow_m < 0.005f);
  REQUIRE(a.pond_depth_rain_end >
          a.pond_depth_rain_start + 0.015f);
  REQUIRE(std::fabs(a.water_residual_m3) < 0.01);
  REQUIRE(a.coupled_exposure_drop_ev > 0.5f);
  REQUIRE(a.hud.find("天气") != std::string::npos);
  REQUIRE(a.hud.find("厘米") != std::string::npos);

  // Input switching + wading drag on the character.
  REQUIRE(a.touch_hidden_after_wasd);
  REQUIRE(a.move_preserved_on_switch);
  REQUIRE(a.touch_restored);
  REQUIRE(a.switch_events == 2);
  REQUIRE(a.dry_speed > 0.55f);
  REQUIRE(a.pond_speed > 0.05f);
  REQUIRE(a.pond_speed < a.dry_speed * 0.75f);
  REQUIRE(a.char_final_x > 16.0f);
  REQUIRE(a.char_ground_err < 0.05f);

  // Animal: grazes, perceives, flees around the wall
  // (crossing z=13 only east of the wall end), refuge.
  REQUIRE(a.graze_ticks > 0);
  REQUIRE(a.alert_step > 0);
  REQUIRE(a.dist_after_alert > a.dist_at_alert);
  REQUIRE(a.path_wall_cross_x > 10.5f);
  REQUIRE(a.refuge_reached);
  REQUIRE(a.animal_refuge_dist < 2.0f);

  // Vehicle: brake holds on the slope, then the pond
  // drowns the engine and full throttle goes nowhere.
  REQUIRE(a.brake_hold_seen);
  REQUIRE(a.vehicle_park_displacement < 0.10f);
  REQUIRE(a.drowned_seen);
  REQUIRE(a.vehicle_final_speed < 0.5f);
  REQUIRE(a.vehicle_drown_displacement < 2.0f);

  // Bridge: impact breaks links before the unsupported
  // deck component falls and its chunk detaches.
  REQUIRE(a.bridge_standing_before == 5);
  REQUIRE(a.bridge_standing_after == 4);
  const int link_i = event_index(a.events, "bridge_link_broken");
  const int fall_i =
      event_index(a.events, "bridge_component_falling");
  const int chunk_i =
      event_index(a.events, "bridge_chunk_detached");
  REQUIRE(link_i >= 0);
  REQUIRE(fall_i > link_i);
  REQUIRE(chunk_i > link_i);

  // Cross-layer event order sanity.
  REQUIRE(event_index(a.events, "animal_alert") >= 0);
  REQUIRE(event_index(a.events, "animal_alert") <
          event_index(a.events, "wasd_switch"));
  REQUIRE(event_index(a.events, "wasd_switch") <
          event_index(a.events, "touch_restore"));
  REQUIRE(event_index(a.events, "engine_drowned") >
          event_index(a.events, "vehicle_to_pond"));
}
