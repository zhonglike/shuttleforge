// Sixty-fourth cut B group: editor step 14 data layers --
// weather / environment panel data (state clear/cloudy/
// rain/snow/fog/storm, per-field ranges, state cross-field
// contradictions, day period and sun/time gate, presets
// saved/applied transactionally, deterministic transition
// interpolation preview, applied_to_scene=false), vehicle
// panel data (wheeled/tracked/boat/aircraft, mass/power/
// torque/top-speed/steering, wheel count and positions
// matched to type, suspension, fuel/battery, power-to-mass
// cap and report, simulated=false), quest / dialogue data
// (objectives reach/collect/kill/dialogue/interact with
// count rules, prerequisite dangling + cycle refusal,
// rewards, dialogue nodes/choices/conditions with dangling
// jump refusal, unreachable-node report, deterministic
// serialization round-trip, executed=false).
// Own main, single TU, header-only. Real-window GUI /
// real scene weather / real physics simulation / real
// quest execution NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor64.cpp -o /tmp/t64editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_quest64.h"
#include "weftforge/editor/editor_vehicle64.h"
#include "weftforge/editor/editor_weather64.h"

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
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t pos = text.find(from);
  if (pos != std::string::npos)
    text.replace(pos, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Weather -------------------------------------------------------
namespace wx = wf::editor::weather64;

wx::WeatherSettings rain_settings() {
  wx::WeatherSettings s;
  s.state = wx::WeatherState::Rain;
  s.precipitation_mm_h = 12.0f;
  s.wind_speed_mps = 8.0f;
  s.wind_direction_deg = 10.0f;
  s.fog_density = 0.1f;
  s.temperature_c = 14.0f;
  s.humidity_percent = 90.0f;
  s.cloud_cover = 0.9f;
  return s;
}
wx::WeatherPreset preset(const std::string& id,
                         const wx::WeatherSettings& settings) {
  wx::WeatherPreset entry;
  entry.id = id;
  entry.settings = settings;
  return entry;
}

void test_weather_field_validation() {
  wx::WeatherSettings s;
  check(wx::validate_settings(s).empty(),
        "weather default clear ok");
  s.precipitation_mm_h = -1.0f;
  check(contains(wx::validate_settings(s),
                 "WeatherFieldOutOfRange") &&
            contains(wx::validate_settings(s),
                     "precipitation_mm_h"),
        "precipitation negative named with field");
  s = wx::WeatherSettings{};
  s.wind_speed_mps = 61.0f;
  check(contains(wx::validate_settings(s), "wind_speed_mps"),
        "wind speed over cap named");
  s = wx::WeatherSettings{};
  s.wind_direction_deg = 360.0f;
  check(contains(wx::validate_settings(s),
                 "wind_direction_deg") &&
            contains(wx::validate_settings(s),
                     "exclusive_high=true"),
        "wind direction 360 named exclusive");
  s = wx::WeatherSettings{};
  s.fog_density = 1.5f;
  check(contains(wx::validate_settings(s), "fog_density"),
        "fog density over one named");
  s = wx::WeatherSettings{};
  s.temperature_c = kNan;
  check(contains(wx::validate_settings(s), "temperature_c"),
        "temperature nan named");
  s = wx::WeatherSettings{};
  s.humidity_percent = 101.0f;
  check(contains(wx::validate_settings(s), "humidity_percent"),
        "humidity over 100 named");
  s = wx::WeatherSettings{};
  s.cloud_cover = -0.1f;
  check(contains(wx::validate_settings(s), "cloud_cover"),
        "cloud cover negative named");
  s = wx::WeatherSettings{};
  s.time_of_day_hours = 24.0f;
  check(contains(wx::validate_settings(s),
                 "time_of_day_hours"),
        "time of day 24 named");
  s = wx::WeatherSettings{};
  s.sun_elevation_deg = 91.0f;
  check(contains(wx::validate_settings(s),
                 "sun_elevation_deg"),
        "sun elevation over 90 named");
  s = wx::WeatherSettings{};
  s.sun_azimuth_deg = kInf;
  check(contains(wx::validate_settings(s), "sun_azimuth_deg"),
        "sun azimuth inf named");
  s = wx::WeatherSettings{};
  s.transition_seconds = 3601.0f;
  check(contains(wx::validate_settings(s),
                 "transition_seconds"),
        "transition too long named");
  check(std::string(wx::weather_state_name(
            wx::WeatherState::Storm)) == "storm",
        "weather state name");
  check(wx::day_period(2.0f) == wx::DayPeriod::Night &&
            wx::day_period(6.0f) == wx::DayPeriod::Dawn &&
            wx::day_period(12.0f) == wx::DayPeriod::Day &&
            wx::day_period(18.0f) == wx::DayPeriod::Dusk &&
            wx::day_period(23.0f) == wx::DayPeriod::Night,
        "day periods deterministic");
}

void test_weather_state_contradictions() {
  wx::WeatherSettings s;
  s.precipitation_mm_h = 5.0f;  // still clear
  check(contains(wx::validate_settings(s),
                 "WeatherStateContradiction") &&
            contains(wx::validate_settings(s), "state=clear"),
        "clear with precipitation named");
  s = wx::WeatherSettings{};
  s.cloud_cover = 0.8f;
  check(contains(wx::validate_settings(s), "state=clear") &&
            contains(wx::validate_settings(s), "cloud_cover"),
        "clear with heavy cloud named");
  s = wx::WeatherSettings{};
  s.state = wx::WeatherState::Cloudy;  // cover still 0.1
  check(contains(wx::validate_settings(s), "state=cloudy"),
        "cloudy with thin cloud named");
  s.cloud_cover = 0.6f;
  check(wx::validate_settings(s).empty(), "cloudy ok");
  s.precipitation_mm_h = 1.0f;
  check(contains(wx::validate_settings(s), "state=cloudy"),
        "cloudy with precipitation named");
  s = rain_settings();
  check(wx::validate_settings(s).empty(), "rain ok");
  s.precipitation_mm_h = 0.0f;
  check(contains(wx::validate_settings(s), "state=rain"),
        "rain without precipitation named");
  s = rain_settings();
  s.temperature_c = -10.0f;
  check(contains(wx::validate_settings(s), "use=snow"),
        "freezing rain points at snow");
  s = rain_settings();
  s.state = wx::WeatherState::Snow;
  s.temperature_c = -2.0f;
  check(wx::validate_settings(s).empty(), "snow ok");
  s.temperature_c = 20.0f;
  check(contains(wx::validate_settings(s), "use=rain"),
        "warm snow points at rain");
  s = wx::WeatherSettings{};
  s.state = wx::WeatherState::Fog;
  check(contains(wx::validate_settings(s), "state=fog") &&
            contains(wx::validate_settings(s), "fog_density"),
        "fog without density named");
  s.fog_density = 0.7f;
  check(wx::validate_settings(s).empty(), "fog ok");
  s = rain_settings();
  s.state = wx::WeatherState::Storm;
  check(contains(wx::validate_settings(s), "state=storm") &&
            contains(wx::validate_settings(s), "wind_speed_mps"),
        "storm without wind named");
  s.wind_speed_mps = 25.0f;
  check(wx::validate_settings(s).empty(), "storm ok");
  s.precipitation_mm_h = 0.0f;
  check(contains(wx::validate_settings(s), "state=storm"),
        "dry storm named");
  // Sun / time sanity gate.
  s = wx::WeatherSettings{};
  s.time_of_day_hours = 1.0f;
  s.sun_elevation_deg = 70.0f;
  check(contains(wx::validate_settings(s),
                 "WeatherSunTimeMismatch") &&
            contains(wx::validate_settings(s), "period=night"),
        "high sun at deep night named");
  s = wx::WeatherSettings{};
  s.sun_elevation_deg = -70.0f;  // midday default time
  check(contains(wx::validate_settings(s),
                 "WeatherSunTimeMismatch"),
        "deep sun at midday named");
  s = wx::WeatherSettings{};
  s.time_of_day_hours = 1.0f;
  s.sun_elevation_deg = -30.0f;
  check(wx::validate_settings(s).empty(), "night sun below ok");
}

void test_weather_presets_transactions() {
  wx::WeatherPanel panel;
  check(wx::validate_panel(panel).empty(),
        "weather panel default ok");
  check(wx::save_preset(&panel, preset("harbour-rain",
                                       rain_settings()))
            .empty(),
        "save preset ok");
  check(panel.presets.size() == 1, "preset stored");
  const wx::WeatherPanel before = panel;
  check(contains(wx::save_preset(
                     &panel, preset("harbour-rain",
                                    rain_settings())),
                 "WeatherPresetIdDuplicate"),
        "duplicate preset id named");
  check(contains(wx::save_preset(
                     &panel, preset("bad id!", rain_settings())),
                 "WeatherPresetIdInvalid"),
        "bad preset id named");
  wx::WeatherSettings broken = rain_settings();
  broken.precipitation_mm_h = 0.0f;
  check(contains(wx::save_preset(&panel,
                                 preset("broken", broken)),
                 "preset_id=broken"),
        "invalid preset named with preset id");
  check(panel == before,
        "refused preset saves leave panel untouched");
  check(wx::apply_preset(&panel, "harbour-rain").empty(),
        "apply preset ok");
  check(panel.current.state == wx::WeatherState::Rain &&
            !panel.applied_to_scene,
        "apply preset sets current, not scene");
  check(contains(wx::apply_preset(&panel, "nope"),
                 "WeatherPresetUnknown"),
        "apply unknown preset named");
  wx::WeatherPreset updated = preset("harbour-rain",
                                     rain_settings());
  updated.settings.precipitation_mm_h = 30.0f;
  check(wx::update_preset(&panel, updated).empty(),
        "update preset ok");
  check(near(panel.find_preset("harbour-rain")
                 ->settings.precipitation_mm_h,
             30.0),
        "update preset applied");
  check(near(panel.current.precipitation_mm_h, 12.0),
        "update preset does not change current");
  check(contains(wx::update_preset(&panel,
                                   preset("nope",
                                          rain_settings())),
                 "WeatherPresetUnknown"),
        "update unknown preset named");
  const wx::WeatherPanel mid = panel;
  check(contains(wx::set_current(&panel, broken),
                 "WeatherStateContradiction"),
        "set broken current named");
  check(panel == mid, "refused set_current leaves panel");
  check(wx::remove_preset(&panel, "harbour-rain").empty(),
        "remove preset ok");
  check(contains(wx::remove_preset(&panel, "harbour-rain"),
                 "WeatherPresetUnknown"),
        "remove missing preset named");
  wx::WeatherPanel applied = panel;
  applied.applied_to_scene = true;
  check(contains(wx::validate_panel(applied),
                 "WeatherAppliedToSceneInDataLayer"),
        "applied-to-scene claim in data layer named");
  check(contains(wx::apply_to_scene(panel),
                 "WeatherApplyToSceneRefused") &&
            contains(wx::apply_to_scene(panel),
                     "applied_to_scene=false"),
        "apply to scene refused in data layer");
  check(contains(wx::describe_panel(panel), "NOT_VERIFIED") &&
            contains(wx::describe_panel(panel),
                     "applied_to_scene=false") &&
            contains(wx::describe_panel(panel), "period=day"),
        "weather describe carries caliber");
  check(!wx::kRealSceneWeatherVerified &&
            !wx::kRealWindowVerified,
        "weather verified flags false");
}

void test_weather_transition_preview() {
  wx::WeatherSettings from;
  from.wind_direction_deg = 350.0f;
  from.time_of_day_hours = 23.0f;
  from.sun_elevation_deg = -20.0f;
  wx::WeatherSettings to = rain_settings();
  to.time_of_day_hours = 1.0f;
  to.sun_elevation_deg = -10.0f;
  const wx::TransitionPreview start =
      wx::preview_transition(from, to, 0.0f);
  check(start.ok() && !start.applied_to_scene,
        "preview at t=0 ok, not applied");
  check(start.sampled.state == wx::WeatherState::Clear &&
            near(start.sampled.precipitation_mm_h, 0.0) &&
            near(start.sampled.wind_direction_deg, 350.0),
        "preview t=0 equals from");
  const wx::TransitionPreview mid =
      wx::preview_transition(from, to, 0.5f);
  check(mid.ok(), "preview midpoint ok");
  check(near(mid.sampled.precipitation_mm_h, 6.0),
        "preview precipitation lerped");
  check(near(mid.sampled.wind_direction_deg, 0.0),
        "preview wind direction shortest arc 350->10");
  check(near(mid.sampled.time_of_day_hours, 0.0),
        "preview time wraps 23->1 through midnight");
  check(mid.sampled.state == wx::WeatherState::Rain,
        "preview state flips at midpoint");
  const wx::TransitionPreview early =
      wx::preview_transition(from, to, 0.25f);
  check(early.sampled.state == wx::WeatherState::Clear &&
            near(early.sampled.precipitation_mm_h, 3.0),
        "preview before midpoint keeps from state");
  const wx::TransitionPreview end =
      wx::preview_transition(from, to, 1.0f);
  check(end.sampled == to, "preview t=1 equals to");
  const wx::TransitionPreview again =
      wx::preview_transition(from, to, 0.5f);
  check(again.sampled == mid.sampled,
        "preview deterministic");
  check(contains(wx::preview_transition(from, to, 1.5f).error,
                 "WeatherTransitionTOutOfRange"),
        "preview t over one named");
  check(contains(wx::preview_transition(from, to, kNan).error,
                 "WeatherTransitionTOutOfRange"),
        "preview t nan named");
  wx::WeatherSettings broken = rain_settings();
  broken.precipitation_mm_h = 0.0f;
  check(contains(wx::preview_transition(from, broken, 0.5f)
                     .error,
                 "endpoint=to"),
        "preview invalid to endpoint named");
  check(contains(wx::preview_transition(broken, to, 0.5f)
                     .error,
                 "endpoint=from"),
        "preview invalid from endpoint named");
}

// ---- Vehicle -------------------------------------------------------
namespace veh = wf::editor::vehicle64;

veh::Vehicle car() {
  veh::Vehicle v;
  v.id = "harbour-car";
  v.wheels = {{-0.8f, 1.4f}, {0.8f, 1.4f},
              {-0.8f, -1.4f}, {0.8f, -1.4f}};
  return v;
}
veh::Vehicle tracked() {
  veh::Vehicle v;
  v.id = "yard-track";
  v.type = veh::VehicleType::Tracked;
  v.mass_kg = 20000.0f;
  v.engine_power_kw = 400.0f;
  v.torque_nm = 2000.0f;
  v.top_speed_kmh = 60.0f;
  v.steering_angle_deg = 0.0f;
  v.wheel_count = 12;
  v.fuel_capacity_l = 400.0f;
  v.fuel_level_l = 200.0f;
  return v;
}
veh::Vehicle boat() {
  veh::Vehicle v;
  v.id = "ferry";
  v.type = veh::VehicleType::Boat;
  v.mass_kg = 50000.0f;
  v.engine_power_kw = 1000.0f;
  v.torque_nm = 8000.0f;
  v.top_speed_kmh = 45.0f;
  v.steering_angle_deg = 35.0f;  // rudder
  v.wheel_count = 0;
  v.suspension = veh::Suspension{0.0f, 0.0f, 0.0f, 0.0f};
  v.fuel_capacity_l = 5000.0f;
  v.fuel_level_l = 2500.0f;
  return v;
}
veh::Vehicle aircraft() {
  veh::Vehicle v;
  v.id = "seaplane";
  v.type = veh::VehicleType::Aircraft;
  v.mass_kg = 3000.0f;
  v.engine_power_kw = 600.0f;
  v.torque_nm = 1500.0f;
  v.top_speed_kmh = 320.0f;
  v.steering_angle_deg = 20.0f;
  v.wheel_count = 3;
  v.wheels = {{0.0f, 2.0f}, {-1.2f, -0.5f}, {1.2f, -0.5f}};
  v.fuel_capacity_l = 0.0f;
  v.fuel_level_l = 0.0f;
  v.battery_capacity_kwh = 200.0f;
  v.battery_level_kwh = 150.0f;
  return v;
}

void test_vehicle_field_validation() {
  check(veh::validate_vehicle(car()).empty(), "car ok");
  check(veh::validate_vehicle(tracked()).empty(), "tracked ok");
  check(veh::validate_vehicle(boat()).empty(), "boat ok");
  check(veh::validate_vehicle(aircraft()).empty(),
        "aircraft ok");
  veh::Vehicle v = car();
  v.id = "bad id!";
  check(contains(veh::validate_vehicle(v), "VehicleIdInvalid"),
        "vehicle id named");
  v = car();
  v.mass_kg = 0.0f;
  check(contains(veh::validate_vehicle(v),
                 "VehicleFieldOutOfRange") &&
            contains(veh::validate_vehicle(v), "mass_kg") &&
            contains(veh::validate_vehicle(v), "id=harbour-car"),
        "mass zero named with id and field");
  v = car();
  v.engine_power_kw = kNan;
  check(contains(veh::validate_vehicle(v), "engine_power_kw"),
        "power nan named");
  v = car();
  v.torque_nm = -5.0f;
  check(contains(veh::validate_vehicle(v), "torque_nm"),
        "torque negative named");
  v = tracked();
  v.top_speed_kmh = 200.0f;
  check(contains(veh::validate_vehicle(v), "top_speed_kmh") &&
            contains(veh::validate_vehicle(v), "type=tracked") &&
            contains(veh::validate_vehicle(v),
                     "type_cap_kmh=120"),
        "tracked top speed over type cap named");
  v = car();
  v.steering_angle_deg = 90.0f;
  check(contains(veh::validate_vehicle(v),
                 "steering_angle_deg"),
        "wheeled steering over cap named");
  v = boat();
  v.steering_angle_deg = 50.0f;
  check(contains(veh::validate_vehicle(v), "type=boat"),
        "rudder over cap named");
  v = tracked();
  v.steering_angle_deg = 10.0f;
  check(contains(veh::validate_vehicle(v),
                 "VehicleSteeringNotApplicable"),
        "tracked steering angle named");
  check(std::string(veh::vehicle_type_name(
            veh::VehicleType::Boat)) == "boat",
        "vehicle type name");
}

void test_vehicle_wheels_and_suspension() {
  veh::Vehicle v = car();
  v.wheel_count = 3;
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelCountMismatch") &&
            contains(veh::validate_vehicle(v), "expected=even"),
        "wheeled odd wheel count named");
  v = car();
  v.wheels.pop_back();
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelPositionsMismatch"),
        "wheel positions short of count named");
  v = car();
  v.wheels[1] = v.wheels[0];
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelPositionDuplicate"),
        "duplicate wheel position named");
  v = car();
  v.wheels[0].lateral_m = 0.0f;
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelOnCentreline"),
        "wheeled wheel on centreline named");
  v = car();
  v.wheels[1].lateral_m = -0.9f;  // 3 left, 1 right
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelsAsymmetric"),
        "asymmetric wheels named");
  v = car();
  v.wheels[0].longitudinal_m = kInf;
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelPositionOutOfRange"),
        "wheel position inf named");
  v = boat();
  v.wheel_count = 4;
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelCountMismatch"),
        "boat with wheels named");
  v = boat();
  v.wheels = {{-1.0f, 0.0f}};
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelPositionsNotApplicable"),
        "boat wheel positions named");
  v = tracked();
  v.wheel_count = 2;
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelCountMismatch"),
        "tracked too few road wheels named");
  v = aircraft();
  v.wheel_count = 2;
  v.wheels.resize(2);
  check(contains(veh::validate_vehicle(v),
                 "VehicleWheelCountMismatch"),
        "aircraft two gear wheels named");
  v = aircraft();
  v.wheel_count = 0;
  v.wheels.clear();
  check(veh::validate_vehicle(v).empty(),
        "aircraft gear not authored ok");
  v = boat();
  v.suspension.stiffness_n_per_m = 1000.0f;
  check(contains(veh::validate_vehicle(v),
                 "VehicleSuspensionNotApplicable"),
        "boat suspension named");
  v = car();
  v.suspension.stiffness_n_per_m = 0.0f;
  check(contains(veh::validate_vehicle(v),
                 "suspension.stiffness_n_per_m"),
        "zero stiffness named");
  v = car();
  v.suspension.travel_m = 0.5f;  // == rest length
  check(contains(veh::validate_vehicle(v),
                 "VehicleSuspensionTravelNotBelowRest"),
        "travel at rest length named");
  v = car();
  v.suspension.damping_n_s_per_m = -1.0f;
  check(contains(veh::validate_vehicle(v),
                 "suspension.damping_n_s_per_m"),
        "negative damping named");
}

void test_vehicle_energy_and_ratio() {
  veh::Vehicle v = car();
  v.fuel_level_l = 60.0f;  // capacity 50
  check(contains(veh::validate_vehicle(v),
                 "VehicleFuelLevelOverCapacity"),
        "fuel over capacity named");
  v = aircraft();
  v.battery_level_kwh = 250.0f;
  check(contains(veh::validate_vehicle(v),
                 "VehicleBatteryLevelOverCapacity"),
        "battery over capacity named");
  v = car();
  v.fuel_capacity_l = 0.0f;
  v.fuel_level_l = 0.0f;
  check(contains(veh::validate_vehicle(v),
                 "VehicleNoEnergySource"),
        "no energy source named");
  v = car();
  v.battery_capacity_kwh = 60.0f;
  v.battery_level_kwh = 30.0f;
  check(veh::validate_vehicle(v).empty(),
        "hybrid fuel+battery ok");
  const veh::VehicleReport report = veh::report_vehicle(car());
  check(report.ok() && !report.simulated,
        "car report ok, not simulated");
  check(near(report.power_to_mass_kw_per_tonne,
             110.0 / 1.2, 1e-3),
        "power-to-mass arithmetic");
  check(!report.over_ratio_limit && !report.ratio_warning &&
            report.power_to_mass_headroom_kw_per_tonne > 0.0f,
        "car ratio within limits");
  check(near(report.fuel_fraction, 0.5) &&
            near(report.battery_fraction, 0.0),
        "car energy fractions");
  veh::Vehicle hot = car();
  hot.mass_kg = 1000.0f;
  hot.engine_power_kw = 600.0f;  // 600 kW/t: warn, not refuse
  const veh::VehicleReport hot_report =
      veh::report_vehicle(hot);
  check(hot_report.ok() && hot_report.ratio_warning &&
            !hot_report.over_ratio_limit,
        "ratio warning reported without refusal");
  veh::Vehicle absurd = car();
  absurd.mass_kg = 100.0f;
  absurd.engine_power_kw = 500.0f;  // 5000 kW/t
  check(contains(veh::validate_vehicle(absurd),
                 "VehiclePowerToMassOverLimit"),
        "ratio over cap refused by name");
  const veh::VehicleReport absurd_report =
      veh::report_vehicle(absurd);
  check(!absurd_report.ok() && absurd_report.over_ratio_limit &&
            absurd_report.power_to_mass_headroom_kw_per_tonne <
                0.0f,
        "over-limit report flags and headroom");
}

void test_vehicle_panel_transactions() {
  veh::VehiclePanel panel;
  check(veh::add_vehicle(&panel, car()).empty(), "add car ok");
  check(veh::add_vehicle(&panel, boat()).empty(),
        "add boat ok");
  check(veh::validate_panel(panel).empty(),
        "vehicle panel valid");
  const veh::VehiclePanel before = panel;
  check(contains(veh::add_vehicle(&panel, car()),
                 "VehicleIdDuplicate"),
        "duplicate vehicle id named");
  veh::Vehicle broken = tracked();
  broken.mass_kg = -1.0f;
  check(contains(veh::add_vehicle(&panel, broken), "mass_kg"),
        "add broken vehicle named");
  check(panel == before,
        "refused vehicle adds leave panel untouched");
  veh::Vehicle faster = car();
  faster.top_speed_kmh = 200.0f;
  check(veh::update_vehicle(&panel, faster).empty(),
        "update vehicle ok");
  check(near(panel.find_vehicle("harbour-car")->top_speed_kmh,
             200.0),
        "update vehicle applied");
  check(contains(veh::update_vehicle(&panel, tracked()),
                 "VehicleUnknown"),
        "update unknown vehicle named");
  check(veh::remove_vehicle(&panel, "ferry").empty(),
        "remove vehicle ok");
  check(contains(veh::remove_vehicle(&panel, "ferry"),
                 "VehicleUnknown"),
        "remove missing vehicle named");
  veh::VehiclePanel simulated = panel;
  simulated.simulated = true;
  check(contains(veh::validate_panel(simulated),
                 "VehicleSimulatedInDataLayer"),
        "simulated claim in data layer named");
  check(contains(veh::simulate(panel),
                 "VehicleSimulationRefused") &&
            contains(veh::simulate(panel), "simulated=false") &&
            contains(veh::simulate(panel), "NOT_VERIFIED"),
        "simulate refused in data layer");
  check(contains(veh::describe_panel(panel), "NOT_VERIFIED") &&
            contains(veh::describe_panel(panel),
                     "simulated=false") &&
            contains(veh::describe_panel(panel), "wheeled=1"),
        "vehicle describe carries caliber");
  check(!veh::kRealPhysicsVerified && !veh::kRealWindowVerified,
        "vehicle verified flags false");
}

// ---- Quest / dialogue ----------------------------------------------
namespace qst = wf::editor::quest64;

qst::Objective objective(const std::string& id,
                         qst::ObjectiveType type,
                         const std::string& target,
                         std::uint32_t count = 1) {
  qst::Objective entry;
  entry.id = id;
  entry.type = type;
  entry.target_id = target;
  entry.required_count = count;
  return entry;
}
qst::Quest quest(const std::string& id) {
  qst::Quest entry;
  entry.id = id;
  entry.title = "任务 " + id;
  entry.objectives = {objective("go", qst::ObjectiveType::Reach,
                                "harbour")};
  return entry;
}
qst::DialogueChoice choice(const std::string& id,
                           const std::string& next) {
  qst::DialogueChoice entry;
  entry.id = id;
  entry.text = "选项 " + id;
  entry.next_node_id = next;
  return entry;
}
qst::DialogueNode node(const std::string& id, bool terminal) {
  qst::DialogueNode entry;
  entry.id = id;
  entry.speaker = "铃丸";
  entry.text = "台词 " + id;
  entry.is_terminal = terminal;
  return entry;
}
qst::DialogueTree tree(const std::string& id) {
  qst::DialogueTree entry;
  entry.id = id;
  entry.start_node_id = "start";
  qst::DialogueNode start = node("start", false);
  start.choices = {choice("ask", "answer"),
                   choice("leave", "bye")};
  qst::DialogueNode answer = node("answer", false);
  answer.choices = {choice("thanks", "bye")};
  qst::DialogueNode bye = node("bye", true);
  qst::DialogueNode orphan = node("orphan", true);
  entry.nodes = {start, answer, bye, orphan};
  return entry;
}
// q1 -> dialogue (owned by q1) -> q2 requires q1 and
// talks through the dialogue. Addition order matters:
// quest first, then its dialogue, then dependents.
qst::QuestPanel sample_quest_panel() {
  qst::QuestPanel panel;
  qst::Quest first = quest("q1");
  first.rewards = {{qst::RewardKind::Currency, 100, ""},
                   {qst::RewardKind::Item, 1, "brass-key"}};
  (void)qst::add_quest(&panel, first);
  qst::DialogueTree talk = tree("talk");
  talk.quest_id = "q1";
  talk.nodes[0].choices[0].condition = {
      qst::ConditionKind::QuestCompleted, "q1"};
  talk.nodes[0].choices[1].condition = {
      qst::ConditionKind::HasItem, "brass-key"};
  (void)qst::add_dialogue(&panel, talk);
  qst::Quest second = quest("q2");
  second.prerequisite_quest_ids = {"q1"};
  second.objectives = {
      objective("talk", qst::ObjectiveType::Dialogue, "talk"),
      objective("gather", qst::ObjectiveType::Collect,
                "shell", 5),
      objective("drive-off", qst::ObjectiveType::Kill,
                "gull", 3),
      objective("ring", qst::ObjectiveType::Interact, "bell")};
  second.rewards = {{qst::RewardKind::Xp, 250, ""}};
  (void)qst::add_quest(&panel, second);
  return panel;
}

void test_quest_field_validation() {
  check(qst::validate_quest(quest("q1")).empty(),
        "quest default ok");
  qst::Quest entry = quest("bad id!");
  check(contains(qst::validate_quest(entry), "QuestIdInvalid"),
        "quest id named");
  entry = quest("q1");
  entry.title.clear();
  check(contains(qst::validate_quest(entry),
                 "QuestTitleInvalid"),
        "empty title named");
  entry = quest("q1");
  entry.objectives.clear();
  check(contains(qst::validate_quest(entry),
                 "QuestObjectiveCountListInvalid"),
        "quest without objectives named");
  entry = quest("q1");
  entry.objectives = {objective("go", qst::ObjectiveType::Reach,
                                "harbour", 2)};
  check(contains(qst::validate_quest(entry),
                 "QuestObjectiveCountInvalid") &&
            contains(qst::validate_quest(entry), "expected=1"),
        "reach count two named");
  entry.objectives = {objective("gather",
                                qst::ObjectiveType::Collect,
                                "shell", 0)};
  check(contains(qst::validate_quest(entry),
                 "QuestObjectiveCountInvalid"),
        "collect count zero named");
  entry.objectives = {objective("gather",
                                qst::ObjectiveType::Collect,
                                "shell", 100001)};
  check(contains(qst::validate_quest(entry),
                 "QuestObjectiveCountInvalid"),
        "collect count over cap named");
  entry.objectives = {objective("go", qst::ObjectiveType::Reach,
                                "bad target!")};
  check(contains(qst::validate_quest(entry),
                 "QuestObjectiveTargetInvalid"),
        "objective target named");
  entry = quest("q1");
  entry.objectives.push_back(entry.objectives[0]);
  check(contains(qst::validate_quest(entry),
                 "QuestObjectiveIdDuplicate"),
        "duplicate objective id named");
  entry = quest("q1");
  entry.prerequisite_quest_ids = {"q1"};
  check(contains(qst::validate_quest(entry),
                 "QuestPrerequisiteSelf"),
        "self prerequisite named");
  entry.prerequisite_quest_ids = {"q0", "q0"};
  check(contains(qst::validate_quest(entry),
                 "QuestPrerequisiteDuplicate"),
        "duplicate prerequisite named");
  entry = quest("q1");
  entry.rewards = {{qst::RewardKind::Currency, 0, ""}};
  check(contains(qst::validate_quest(entry),
                 "QuestRewardAmountInvalid"),
        "reward amount zero named");
  entry.rewards = {{qst::RewardKind::Item, 1, ""}};
  check(contains(qst::validate_quest(entry),
                 "QuestRewardItemInvalid"),
        "item reward without item named");
  entry.rewards = {{qst::RewardKind::Xp, 10, "brass-key"}};
  check(contains(qst::validate_quest(entry),
                 "QuestRewardItemNotApplicable"),
        "xp reward with item named");
  check(std::string(qst::objective_type_name(
            qst::ObjectiveType::Kill)) == "kill",
        "objective type name");
}

void test_dialogue_field_validation() {
  check(qst::validate_dialogue(tree("talk")).empty(),
        "dialogue tree ok");
  qst::DialogueTree entry = tree("talk");
  entry.start_node_id = "nowhere";
  check(contains(qst::validate_dialogue(entry),
                 "DialogueStartNodeUnknown"),
        "start node unknown named");
  entry = tree("talk");
  entry.nodes[0].choices[0].next_node_id = "void";
  check(contains(qst::validate_dialogue(entry),
                 "DialogueJumpDangling") &&
            contains(qst::validate_dialogue(entry),
                     "next_node_id=void") &&
            contains(qst::validate_dialogue(entry),
                     "choice_id=ask"),
        "dangling jump named with choice");
  entry = tree("talk");
  entry.nodes[2].choices = {choice("again", "start")};
  check(contains(qst::validate_dialogue(entry),
                 "DialogueTerminalNodeHasChoices"),
        "terminal node with choices named");
  entry = tree("talk");
  entry.nodes[1].choices.clear();
  check(contains(qst::validate_dialogue(entry),
                 "DialogueNodeNoChoices"),
        "non-terminal node without choices named");
  entry = tree("talk");
  entry.nodes.push_back(entry.nodes[0]);
  check(contains(qst::validate_dialogue(entry),
                 "DialogueNodeIdDuplicate"),
        "duplicate node id named");
  entry = tree("talk");
  entry.nodes[0].choices.push_back(entry.nodes[0].choices[0]);
  check(contains(qst::validate_dialogue(entry),
                 "DialogueChoiceIdDuplicate"),
        "duplicate choice id named");
  entry = tree("talk");
  entry.nodes[0].text.clear();
  check(contains(qst::validate_dialogue(entry),
                 "DialogueTextInvalid"),
        "empty node text named");
  entry = tree("talk");
  entry.nodes[0].choices[0].condition = {
      qst::ConditionKind::Always, "q1"};
  check(contains(qst::validate_dialogue(entry),
                 "DialogueConditionRefNotApplicable"),
        "always condition with ref named");
  entry.nodes[0].choices[0].condition = {
      qst::ConditionKind::FlagSet, "bad flag!"};
  check(contains(qst::validate_dialogue(entry),
                 "DialogueConditionRefInvalid"),
        "flag condition bad ref named");
  entry.nodes.clear();
  check(contains(qst::validate_dialogue(entry),
                 "DialogueNodeCountInvalid"),
        "dialogue without nodes named");
}

void test_quest_panel_transactions() {
  qst::QuestPanel panel = sample_quest_panel();
  check(qst::validate_panel(panel).empty(),
        "sample quest panel valid");
  check(panel.quests.size() == 2 && panel.dialogues.size() == 1,
        "sample quest counts");
  const qst::QuestPanel before = panel;
  check(contains(qst::add_quest(&panel, quest("q1")),
                 "QuestIdDuplicate"),
        "duplicate quest id named");
  qst::Quest dangling = quest("q3");
  dangling.prerequisite_quest_ids = {"ghost"};
  check(contains(qst::add_quest(&panel, dangling),
                 "QuestPrerequisiteUnknown") &&
            contains(qst::add_quest(&panel, dangling),
                     "prerequisite_id=ghost"),
        "dangling prerequisite named");
  qst::Quest no_tree = quest("q3");
  no_tree.objectives = {objective(
      "talk", qst::ObjectiveType::Dialogue, "missing-tree")};
  check(contains(qst::add_quest(&panel, no_tree),
                 "QuestObjectiveDialogueUnknown"),
        "dialogue objective unknown tree named");
  check(panel == before,
        "refused quest adds leave panel untouched");
  // Prerequisite cycle via update: q1 <- q2, make q1
  // require q2.
  qst::Quest cyclic = *panel.find_quest("q1");
  cyclic.prerequisite_quest_ids = {"q2"};
  check(contains(qst::update_quest(&panel, cyclic),
                 "QuestPrerequisiteCycle"),
        "prerequisite cycle named");
  check(panel == before, "refused cycle update leaves panel");
  check(contains(qst::update_quest(&panel, quest("ghost")),
                 "QuestUnknown"),
        "update unknown quest named");
  qst::DialogueTree orphan_tree = tree("talk");
  orphan_tree.quest_id = "ghost";
  check(contains(qst::update_dialogue(&panel, orphan_tree),
                 "DialogueQuestUnknown"),
        "dialogue owner quest unknown named");
  qst::DialogueTree bad_condition = *panel.find_dialogue("talk");
  bad_condition.nodes[0].choices[0].condition = {
      qst::ConditionKind::QuestCompleted, "ghost"};
  check(contains(qst::update_dialogue(&panel, bad_condition),
                 "DialogueConditionQuestUnknown"),
        "condition quest unknown named");
  check(panel == before,
        "refused dialogue updates leave panel untouched");
  check(contains(qst::remove_quest(&panel, "q1"),
                 "QuestInUseAsPrerequisite"),
        "remove prerequisite quest named");
  check(contains(qst::remove_dialogue(&panel, "talk"),
                 "DialogueInUseByObjective"),
        "remove dialogue in use named");
  check(panel == before, "refused removes leave panel");
  check(qst::remove_quest(&panel, "q2").empty(),
        "remove dependent quest ok");
  check(qst::remove_dialogue(&panel, "talk").empty(),
        "remove dialogue ok");
  check(qst::remove_quest(&panel, "q1").empty(),
        "remove quest ok after references gone");
  check(contains(qst::remove_quest(&panel, "q1"),
                 "QuestUnknown"),
        "remove missing quest named");
  qst::QuestPanel executed = sample_quest_panel();
  executed.executed = true;
  check(contains(qst::validate_panel(executed),
                 "QuestExecutedInDataLayer"),
        "executed claim in data layer named");
}

void test_dialogue_reachability_report() {
  const qst::QuestPanel panel = sample_quest_panel();
  const qst::DialogueReport report =
      qst::report_dialogue(panel, "talk");
  check(report.ok() && !report.executed,
        "dialogue report ok, not executed");
  check(report.reachable_nodes == 3,
        "reachable nodes counted");
  check(report.unreachable_node_ids.size() == 1 &&
            report.unreachable_node_ids[0] == "orphan",
        "unreachable node reported by id");
  check(report.terminal_nodes == 2, "terminal nodes counted");
  check(contains(qst::report_dialogue(panel, "nope").error,
                 "DialogueUnknown"),
        "report unknown dialogue named");
  check(contains(qst::execute(panel),
                 "QuestExecutionRefused") &&
            contains(qst::execute(panel), "executed=false") &&
            contains(qst::execute(panel), "NOT_VERIFIED"),
        "execute refused in data layer");
  check(contains(qst::describe_panel(panel), "NOT_VERIFIED") &&
            contains(qst::describe_panel(panel),
                     "executed=false") &&
            contains(qst::describe_panel(panel), "quests=2"),
        "quest describe carries caliber");
  check(!qst::kRealExecutionVerified &&
            !qst::kRealWindowVerified,
        "quest verified flags false");
}

void test_quest_serialization_round_trip() {
  qst::QuestPanel panel = sample_quest_panel();
  // Strings that must survive escaping: spaces, %, =,
  // ~ and non-ASCII text.
  qst::Quest tricky = quest("q3");
  tricky.title = "100% 完成 = ~ok~";
  tricky.prerequisite_quest_ids = {"q2"};
  check(qst::add_quest(&panel, tricky).empty(),
        "add tricky-title quest ok");
  qst::DialogueTree standalone = tree("aside");
  standalone.nodes[0].text = "旁白 % = ~ 100%";
  check(qst::add_dialogue(&panel, standalone).empty(),
        "add standalone dialogue ok");
  const qst::SerializeResult serialized =
      qst::serialize_panel(panel);
  check(serialized.ok() && !serialized.executed,
        "serialize ok, not executed");
  check(contains(serialized.text, "quest64-panel v1") &&
            contains(serialized.text, "executed=false"),
        "serialized header carries caliber");
  check(qst::serialize_panel(panel).text == serialized.text,
        "serialization deterministic");
  qst::QuestPanel restored;
  check(qst::deserialize_panel(serialized.text, &restored)
            .empty(),
        "deserialize ok");
  check(restored == panel, "round-trip panel equal");
  check(qst::serialize_panel(restored).text == serialized.text,
        "round-trip bytes stable");
  // Empty panel round-trips too.
  const qst::QuestPanel empty;
  qst::QuestPanel empty_restored = panel;
  check(qst::deserialize_panel(
            qst::serialize_panel(empty).text, &empty_restored)
            .empty() &&
            empty_restored == empty,
        "empty panel round-trip replaces target");
  // Tampered / malformed input is refused by name and
  // leaves the target untouched.
  qst::QuestPanel target = panel;
  const qst::QuestPanel target_before = target;
  check(contains(qst::deserialize_panel(
                     replaced(serialized.text,
                              "quest64-panel v1",
                              "quest64-panel v2"),
                     &target),
                 "QuestDeserializeInvalid"),
        "bad header named");
  check(contains(qst::deserialize_panel(
                     replaced(serialized.text, "executed=false",
                              "executed=true"),
                     &target),
                 "executed_not_false"),
        "executed=true in file named");
  check(contains(qst::deserialize_panel(
                     serialized.text + "extra=1\n", &target),
                 "trailing_lines"),
        "trailing lines named");
  check(contains(qst::deserialize_panel(
                     replaced(serialized.text, "next=answer",
                              "next=void"),
                     &target),
                 "DialogueJumpDangling"),
        "serialized dangling jump named");
  check(contains(qst::deserialize_panel(
                     replaced(serialized.text, "quests=3",
                              "quests=4"),
                     &target),
                 "QuestDeserializeInvalid"),
        "quest count mismatch named");
  check(contains(qst::deserialize_panel(
                     replaced(serialized.text, "title=",
                              "title=%ZZ"),
                     &target),
                 "QuestDeserializeInvalid"),
        "bad percent escape named");
  check(contains(qst::deserialize_panel("", &target),
                 "QuestDeserializeInvalid"),
        "empty input named");
  check(target == target_before,
        "refused deserializes leave target untouched");
  // Serializing an invalid panel refuses by name.
  qst::QuestPanel invalid = panel;
  invalid.quests[0].title.clear();
  check(contains(qst::serialize_panel(invalid).error,
                 "QuestTitleInvalid"),
        "serialize invalid panel named");
}

}  // namespace

int main() {
  test_weather_field_validation();
  test_weather_state_contradictions();
  test_weather_presets_transactions();
  test_weather_transition_preview();
  test_vehicle_field_validation();
  test_vehicle_wheels_and_suspension();
  test_vehicle_energy_and_ratio();
  test_vehicle_panel_transactions();
  test_quest_field_validation();
  test_dialogue_field_validation();
  test_quest_panel_transactions();
  test_dialogue_reachability_report();
  test_quest_serialization_round_trip();
  std::printf("editor64 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
