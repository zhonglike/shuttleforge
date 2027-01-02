#pragma once

// Shuttleforge editor step 28 (seventy-ninth cut B
// group, 2026-12-26): fourth batch of real ImGui
// rendering for five registry panels that were
// data-layer stubs after the seventy-eighth cut.
// The five, by registry id (panel name in
// parentheses), each drawn from its existing data
// layer, never from invented rows:
//
//   vehicle (Vehicle)            -- vehicle64
//     VehiclePanel: vehicle rows (type, mass, power,
//     power-to-mass ratio with warning line, energy
//     fill fractions), selected-vehicle sliders and
//     suspension, top-down wheel-position plot.
//     Edited through add/update/remove_vehicle;
//     simulated=false and simulate is refused by
//     name, real physics NOT_VERIFIED.
//   quest (Quest / Dialogue)     -- quest64
//     QuestPanel: quest rows with objective /
//     prerequisite / reward rows, dialogue rows
//     with node and choice rows, node-graph canvas
//     with choice arrows, dialogue reachability
//     report. Edited through add/update/remove for
//     quests and dialogues; executed=false and
//     execute is refused by name.
//   ecology (Ecology / Foliage)  -- ecology65
//     EcologyPanel: species rows (kind, density vs
//     spacing cap, height, years to mature, bands,
//     season/foliage), distribution-zone rows with
//     the deterministic scatter preview (instance
//     count, checksum) and a zone-rectangle map.
//     Edited through add/update/remove for species
//     and zones; applied_to_scene=false and
//     apply_to_scene is refused by name.
//   building (Building)          -- building65
//     BuildingPanel: component rows (kind, material,
//     cell, size, rotation, support, footprint,
//     volume, world position), top-down footprint
//     map, material bill and slenderness report,
//     snap-grid slider. Edited through add/update/
//     remove_component and set_snap_grid; built=
//     false and build is refused by name, real
//     building placement NOT_VERIFIED.
//   replay (Replay / Photo Mode) -- replay65
//     ReplayPanel: replay settings sliders, bookmark
//     rows on a timeline bar with trim region and
//     playhead preview (frame index, nearest
//     bookmark), photo settings with exposure-value
//     band bar and composition-grid preview. Photo
//     edits go through a draft (as weather78) so
//     cross-field EV-band transitions stay reachable
//     field by field; executed=false, captured=
//     false, play/capture refused by name.
//
// Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. With these five, implemented
// panels are 20 (window75 + panels76 + panels77 +
// panels78) + 5 = 25 of 65 and the remaining
// data-layer stubs are 40; stub_panels79 below is
// the stub set EditorApp still submits as labelled
// stubs. Empty documents draw their named empty
// state; nothing is fabricated to fill a panel
// (replay starts at its data layer's own defaults,
// disclosed in the window; Add buttons author new
// rows with data-layer defaults on user action
// only). Caliber: kRealWindowVerified stays false
// -- the VM has no DISPLAY, real-window GUI
// rendering is NOT_VERIFIED, and real clicks are not
// verified either. What is verified headless
// (tests/test_editor79.cpp) is that each draw
// function submits real ImGui vertices/draw commands
// for real data-layer rows in a headless ImGui
// context. A3 stays unauthorized; no AiPolicy is
// widened. Header-only; the vendored ImGui is the
// docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_buff161.h"
#include "weftforge/editor/editor_building164.h"
#include "weftforge/editor/editor_building65.h"
#include "weftforge/editor/editor_craft159.h"
#include "weftforge/editor/editor_dialogue154.h"
#include "weftforge/editor/editor_agriculture170.h"
#include "weftforge/editor/editor_ecology165.h"
#include "weftforge/editor/editor_fisheries171.h"
#include "weftforge/editor/editor_mining172.h"
#include "weftforge/editor/editor_logistics173.h"
#include "weftforge/editor/editor_port174.h"
#include "weftforge/editor/editor_rail175.h"
#include "weftforge/editor/editor_airport176.h"
#include "weftforge/editor/editor_basestation177.h"
#include "weftforge/editor/editor_waterworks178.h"
#include "weftforge/editor/editor_firerescue179.h"
#include "weftforge/editor/editor_hospital180.h"
#include "weftforge/editor/editor_school181.h"
#include "weftforge/editor/editor_police182.h"
#include "weftforge/editor/editor_tourism183.h"
#include "weftforge/editor/editor_stadium184.h"
#include "weftforge/editor/editor_retail185.h"
#include "weftforge/editor/editor_food186.h"
#include "weftforge/editor/editor_hotel187.h"
#include "weftforge/editor/editor_office188.h"
#include "weftforge/editor/editor_residential189.h"
#include "weftforge/editor/editor_factory190.h"
#include "weftforge/editor/editor_powerplant191.h"
#include "weftforge/editor/editor_recycling192.h"
#include "weftforge/editor/editor_park193.h"
#include "weftforge/editor/editor_cemetery194.h"
#include "weftforge/editor/editor_worship195.h"
#include "weftforge/editor/editor_theatre196.h"
#include "weftforge/editor/editor_library197.h"
#include "weftforge/editor/editor_museum198.h"
#include "weftforge/editor/editor_zoo199.h"
#include "weftforge/editor/editor_amusement200.h"
#include "weftforge/editor/editor_cinema201.h"
#include "weftforge/editor/editor_fitness202.h"
#include "weftforge/editor/editor_beauty203.h"
#include "weftforge/editor/editor_pet204.h"
#include "weftforge/editor/editor_autorepair205.h"
#include "weftforge/editor/editor_fuelstation206.h"
#include "weftforge/editor/editor_parking207.h"
#include "weftforge/editor/editor_transit209.h"
#include "weftforge/editor/editor_taxi210.h"
#include "weftforge/editor/editor_courier211.h"
#include "weftforge/editor/editor_bank212.h"
#include "weftforge/editor/editor_civic213.h"
#include "weftforge/editor/editor_court214.h"
#include "weftforge/editor/editor_prison216.h"
#include "weftforge/editor/editor_insurance217.h"
#include "weftforge/editor/editor_telecom218.h"
#include "weftforge/editor/editor_media219.h"
#include "weftforge/editor/editor_datacenter220.h"
#include "weftforge/editor/editor_ecommerce221.h"
#include "weftforge/editor/editor_freight222.h"
#include "weftforge/editor/editor_coldchain223.h"
#include "weftforge/editor/editor_customs224.h"
#include "weftforge/editor/editor_quality225.h"
#include "weftforge/editor/editor_meteorology226.h"
#include "weftforge/editor/editor_seismic227.h"
#include "weftforge/editor/editor_hydrology228.h"
#include "weftforge/editor/editor_forestry229.h"
#include "weftforge/editor/editor_ocean230.h"
#include "weftforge/editor/editor_mining_admin231.h"
#include "weftforge/editor/editor_eco_admin232.h"
#include "weftforge/editor/editor_emergency233.h"
#include "weftforge/editor/editor_safety234.h"
#include "weftforge/editor/editor_market235.h"
#include "weftforge/editor/editor_traffic236.h"
#include "weftforge/editor/editor_urban237.h"
#include "weftforge/editor/editor_health238.h"
#include "weftforge/editor/editor_education_admin239.h"
#include "weftforge/editor/editor_civil_affairs240.h"
#include "weftforge/editor/editor_human_resources241.h"
#include "weftforge/editor/editor_medical_insurance242.h"
#include "weftforge/editor/editor_housing_construction243.h"
#include "weftforge/editor/editor_natural_resources_planning244.h"
#include "weftforge/editor/editor_transport_operations245.h"
#include "weftforge/editor/editor_water246.h"
#include "weftforge/editor/editor_agriculture_rural247.h"
#include "weftforge/editor/editor_ecology65.h"
#include "weftforge/editor/editor_encounter157.h"
#include "weftforge/editor/editor_inventory155.h"
#include "weftforge/editor/editor_loot160.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_power168.h"
#include "weftforge/editor/editor_quest153.h"
#include "weftforge/editor/editor_quest64.h"
#include "weftforge/editor/editor_replay65.h"
#include "weftforge/editor/editor_shop158.h"
#include "weftforge/editor/editor_skill156.h"
#include "weftforge/editor/editor_road167.h"
#include "weftforge/editor/editor_vehicle163.h"
#include "weftforge/editor/editor_vehicle64.h"

namespace wf::editor::panels79 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels78's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels78::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels78::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles every batch identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"vehicle", "Vehicle", "editor_vehicle64.h"},
    {"quest", "Quest / Dialogue", "editor_quest64.h"},
    {"ecology", "Ecology / Foliage",
     "editor_ecology65.h"},
    {"building", "Building", "editor_building65.h"},
    {"replay", "Replay / Photo Mode",
     "editor_replay65.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: window75 five
// plus panels76/77/78 fifteen plus these five.
inline constexpr std::size_t kImplementedTotal =
    panels78::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered79(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76, panels77,
// panels78 or this batch).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels78::is_rendered_any(panel_id) ||
         is_rendered79(panel_id);
}

// "" when every rendered id exists in the registry
// and none collides with an earlier batch's window
// (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels78::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels79UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels78::is_rendered_any(panel.panel_id))
      return std::string("Panels79AlreadyImplemented:id=") +
             panel.panel_id;
  }
  return "";
}

// Data-layer stubs remaining after this batch:
// registry panels with no real window at all.
inline std::size_t stub_remaining_count(
    const reg::PanelRegistry& registry) {
  if (registry.panels.size() <= kImplementedTotal) return 0;
  return registry.panels.size() - kImplementedTotal;
}

// Visible panels EditorApp still submits as labelled
// data-layer stubs (panels78 stub set minus the five
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels79(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels78::stub_panels78(registry, visibility))
    if (!is_rendered79(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header, registry
// sorted order.
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered79(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels79(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels79 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered79=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels79(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

namespace detail {

inline bool slider_float(const char* label, float* value,
                         float lo, float hi,
                         const char* fmt) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderFloat(label, value, lo, hi, fmt);
}

inline bool slider_double(const char* label, double* value,
                          double lo, double hi,
                          const char* fmt) {
  float v = static_cast<float>(*value);
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderFloat(label, &v, static_cast<float>(lo),
                         static_cast<float>(hi), fmt)) {
    *value = static_cast<double>(v);
    return true;
  }
  return false;
}

inline bool slider_int(const char* label, int* value, int lo,
                       int hi) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderInt(label, value, lo, hi);
}

inline void error_line(const std::string& error) {
  if (!error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s",
                       error.c_str());
}

// First "<prefix>_<n>" id (n from *next) the exists
// predicate does not know; *next advances past it.
template <typename Exists>
std::string unique_id(const char* prefix, int* next,
                      Exists&& exists) {
  for (;;) {
    const std::string id =
        std::string(prefix) + "_" + std::to_string(*next);
    ++(*next);
    if (!exists(id)) return id;
  }
}

}  // namespace detail

// ---- Vehicle (vehicle) -----------------------------
struct VehicleState {
  std::string selected_id;  // empty = none
  int next_id = 1;
  std::string last_error;
  // 163rd cut: vehicle definition section state
  // (vehicle definitions, power parameters, seat
  // table data layer), drawn below the vehicle64
  // rows / selected-vehicle sliders / wheel plot.
  // No new panel exists in the registry.
  vehicle163::State163 vehicle163 =
      vehicle163::make_default_state163();
  // 167th cut: road-network definition section
  // state (network definitions, node table,
  // segment table, connectivity data layer), drawn
  // below the vehicle163 section. No new panel
  // exists in the registry.
  road167::State167 road167 =
      road167::make_default_state167();
};

struct VehicleResult {
  DrawResult draw;  // rows_shown = vehicles drawn
  std::size_t wheels_shown = 0;
  std::size_t ratio_warnings_shown = 0;
  bool simulated = false;  // no simulation runs here
  std::string validation_error;
  // 163rd cut: vehicle definition section probe,
  // filled by draw_vehicle (section of that
  // panel, registry stays 68).
  vehicle163::Probe163 vehicle163_probe;
  // 167th cut: road-network definition section
  // probe, filled by draw_vehicle (section of that
  // panel, registry stays 68).
  road167::Probe167 road167_probe;
};

// A new vehicle of the given type with data-layer
// defaults adjusted only where the type rules demand
// it (wheel positions, steering, suspension, energy).
inline vehicle64::Vehicle default_vehicle(
    const std::string& id, vehicle64::VehicleType type) {
  vehicle64::Vehicle vehicle;
  vehicle.id = id;
  vehicle.type = type;
  switch (type) {
    case vehicle64::VehicleType::Wheeled:
      vehicle.wheels = {{-0.8f, 1.4f}, {0.8f, 1.4f},
                        {-0.8f, -1.4f}, {0.8f, -1.4f}};
      break;
    case vehicle64::VehicleType::Tracked:
      vehicle.mass_kg = 20000.0f;
      vehicle.engine_power_kw = 800.0f;
      vehicle.torque_nm = 3000.0f;
      vehicle.top_speed_kmh = 60.0f;
      vehicle.steering_angle_deg = 0.0f;
      vehicle.wheel_count = 8;
      vehicle.fuel_capacity_l = 600.0f;
      vehicle.fuel_level_l = 300.0f;
      break;
    case vehicle64::VehicleType::Boat:
      vehicle.mass_kg = 5000.0f;
      vehicle.engine_power_kw = 300.0f;
      vehicle.torque_nm = 900.0f;
      vehicle.top_speed_kmh = 60.0f;
      vehicle.steering_angle_deg = 30.0f;
      vehicle.wheel_count = 0;
      vehicle.suspension = vehicle64::Suspension{
          0.0f, 0.0f, 0.0f, 0.0f};
      vehicle.fuel_capacity_l = 400.0f;
      vehicle.fuel_level_l = 200.0f;
      break;
    case vehicle64::VehicleType::Aircraft:
      vehicle.mass_kg = 20000.0f;
      vehicle.engine_power_kw = 5000.0f;
      vehicle.torque_nm = 20000.0f;
      vehicle.top_speed_kmh = 800.0f;
      vehicle.steering_angle_deg = 20.0f;
      vehicle.wheel_count = 0;
      vehicle.fuel_capacity_l = 5000.0f;
      vehicle.fuel_level_l = 2500.0f;
      break;
  }
  return vehicle;
}

inline VehicleResult draw_vehicle(
    const char* window_title, VehicleState* state,
    vehicle64::VehiclePanel* panel) {
  VehicleResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels79NullRefused:vehicle";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Vehicle");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu vehicles; simulated=false, real physics "
        "NOT_VERIFIED)",
        panel->vehicles.size());
    result.validation_error = vehicle64::validate_panel(*panel);
    result.simulated = panel->simulated;
    detail::error_line(result.validation_error);

    if (panel->vehicles.empty())
      ImGui::TextDisabled(
          "No vehicles in this panel (empty document; "
          "add one below, none is invented)");
    for (const vehicle64::Vehicle& vehicle : panel->vehicles) {
      ImGui::PushID(vehicle.id.c_str());
      const vehicle64::VehicleReport report =
          vehicle64::report_vehicle(vehicle);
      char label[320];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] %.3g kg %.3g kW %.3g kW/t%s top %.3g "
          "km/h wheels %u",
          vehicle.id.c_str(),
          vehicle64::vehicle_type_name(vehicle.type),
          static_cast<double>(vehicle.mass_kg),
          static_cast<double>(vehicle.engine_power_kw),
          static_cast<double>(
              report.power_to_mass_kw_per_tonne),
          report.ratio_warning ? " ratio-warning" : "",
          static_cast<double>(vehicle.top_speed_kmh),
          vehicle.wheel_count);
      if (ImGui::Selectable(label,
                            state->selected_id == vehicle.id))
        state->selected_id = vehicle.id;
      ImGui::TextDisabled(
          "  torque %.3g Nm steering %.3g deg, fuel %.3g/"
          "%.3g L (%.0f%%), battery %.3g/%.3g kWh (%.0f%%)",
          static_cast<double>(vehicle.torque_nm),
          static_cast<double>(vehicle.steering_angle_deg),
          static_cast<double>(vehicle.fuel_level_l),
          static_cast<double>(vehicle.fuel_capacity_l),
          static_cast<double>(report.fuel_fraction * 100.0f),
          static_cast<double>(vehicle.battery_level_kwh),
          static_cast<double>(vehicle.battery_capacity_kwh),
          static_cast<double>(
              report.battery_fraction * 100.0f));
      if (report.ratio_warning) ++result.ratio_warnings_shown;
      result.wheels_shown += vehicle.wheels.size();
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    const auto add_vehicle = [&](vehicle64::VehicleType type,
                                 const char* prefix) {
      const std::string id = detail::unique_id(
          prefix, &state->next_id,
          [&](const std::string& candidate) {
            return panel->find_vehicle(candidate) != nullptr;
          });
      state->last_error = vehicle64::add_vehicle(
          panel, default_vehicle(id, type));
      if (state->last_error.empty()) state->selected_id = id;
    };
    if (ImGui::SmallButton("Add Wheeled"))
      add_vehicle(vehicle64::VehicleType::Wheeled, "wheeled");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Tracked"))
      add_vehicle(vehicle64::VehicleType::Tracked, "tracked");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Boat"))
      add_vehicle(vehicle64::VehicleType::Boat, "boat");
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Aircraft"))
      add_vehicle(vehicle64::VehicleType::Aircraft,
                  "aircraft");
    const vehicle64::Vehicle* selected =
        panel->find_vehicle(state->selected_id);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Selected")) {
        state->last_error = vehicle64::remove_vehicle(
            panel, state->selected_id);
        if (state->last_error.empty())
          state->selected_id.clear();
        selected = panel->find_vehicle(state->selected_id);
      }
    }

    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected: %s [%s]", selected->id.c_str(),
                  vehicle64::vehicle_type_name(selected->type));
      vehicle64::Vehicle edit = *selected;
      bool edited = false;
      // Mass/power bounded against each other through
      // the power-to-mass cap so the pair cannot
      // deadlock on validation.
      const float mass_lo = std::max(
          1.0f, edit.engine_power_kw * 1000.0f /
                    vehicle64::kMaxPowerToMassKwPerTonne);
      edited |= detail::slider_float("Mass (kg)", &edit.mass_kg,
                                     mass_lo, 100000.0f,
                                     "%.3g");
      ImGui::SameLine();
      const float power_hi = std::min(
          vehicle64::kMaxEnginePowerKw,
          edit.mass_kg *
              vehicle64::kMaxPowerToMassKwPerTonne / 1000.0f);
      edited |= detail::slider_float(
          "Engine power (kW)", &edit.engine_power_kw, 0.1f,
          std::max(0.1f, power_hi), "%.3g");
      edited |= detail::slider_float("Torque (Nm)",
                                     &edit.torque_nm, 0.1f,
                                     100000.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Top speed (km/h)", &edit.top_speed_kmh, 0.1f,
          vehicle64::top_speed_cap_kmh(edit.type), "%.3g");
      if (edit.type == vehicle64::VehicleType::Tracked) {
        ImGui::TextDisabled(
            "Steering: differential (tracked, angle must "
            "be 0)");
      } else {
        const float steer_cap =
            edit.type == vehicle64::VehicleType::Wheeled
                ? 60.0f
                : edit.type == vehicle64::VehicleType::Boat
                      ? 45.0f
                      : 30.0f;
        edited |= detail::slider_float(
            "Steering angle (deg)", &edit.steering_angle_deg,
            0.1f, steer_cap, "%.3g");
      }
      // Energy pairs bounded level <= capacity; at
      // least one source must stay (fuel floor lifts
      // when there is no battery).
      const float fuel_cap_lo =
          edit.battery_capacity_kwh > 0.0f ? 0.0f : 0.1f;
      edited |= detail::slider_float(
          "Fuel capacity (L)", &edit.fuel_capacity_l,
          std::max(fuel_cap_lo, edit.fuel_level_l), 10000.0f,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Fuel level (L)", &edit.fuel_level_l, 0.0f,
          std::max(0.0f, edit.fuel_capacity_l), "%.3g");
      edited |= detail::slider_float(
          "Battery capacity (kWh)", &edit.battery_capacity_kwh,
          edit.battery_level_kwh, 1000.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Battery level (kWh)", &edit.battery_level_kwh, 0.0f,
          std::max(0.0f, edit.battery_capacity_kwh), "%.3g");
      if (edit.type != vehicle64::VehicleType::Boat) {
        edited |= detail::slider_float(
            "Suspension stiffness (N/m)",
            &edit.suspension.stiffness_n_per_m, 100.0f,
            200000.0f, "%.3g");
        ImGui::SameLine();
        edited |= detail::slider_float(
            "Suspension damping (N s/m)",
            &edit.suspension.damping_n_s_per_m, 0.0f,
            20000.0f, "%.3g");
        edited |= detail::slider_float(
            "Suspension travel (m)", &edit.suspension.travel_m,
            0.01f,
            std::max(0.01f,
                     edit.suspension.rest_length_m - 0.01f),
            "%.3g");
        ImGui::SameLine();
        edited |= detail::slider_float(
            "Suspension rest length (m)",
            &edit.suspension.rest_length_m,
            edit.suspension.travel_m + 0.01f, 3.0f, "%.3g");
      } else {
        ImGui::TextDisabled(
            "Suspension: none (boat, all zero by rule)");
      }
      if (edited)
        state->last_error =
            vehicle64::update_vehicle(panel, edit);

      // Top-down wheel plot of the selection (authored
      // positions only; tracked/boat author none).
      const vehicle64::Vehicle* current =
          panel->find_vehicle(state->selected_id);
      if (current != nullptr && !current->wheels.empty()) {
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float width =
            std::min(ImGui::GetContentRegionAvail().x, 300.0f);
        const float height = 150.0f;
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(26, 28, 34, 255));
        float extent = 1.0f;
        for (const vehicle64::WheelPosition& wheel :
             current->wheels)
          extent = std::max(
              extent, std::max(std::fabs(wheel.lateral_m),
                               std::fabs(wheel.longitudinal_m)));
        const ImVec2 centre(origin.x + width * 0.5f,
                            origin.y + height * 0.5f);
        draw->AddLine(ImVec2(centre.x, origin.y),
                      ImVec2(centre.x, origin.y + height),
                      IM_COL32(60, 64, 76, 255));
        draw->AddText(ImVec2(centre.x + 4.0f, origin.y + 2.0f),
                      IM_COL32(160, 165, 178, 255), "front");
        for (const vehicle64::WheelPosition& wheel :
             current->wheels) {
          const ImVec2 point(
              centre.x + wheel.lateral_m / extent * width * 0.42f,
              centre.y -
                  wheel.longitudinal_m / extent * height * 0.42f);
          draw->AddCircleFilled(point, 7.0f,
                                IM_COL32(120, 200, 240, 255));
          draw->AddCircle(point, 7.0f,
                          IM_COL32(220, 225, 235, 255));
        }
        draw->AddRect(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(90, 95, 110, 255));
        ImGui::Dummy(ImVec2(width, height));
        ImGui::TextDisabled(
            "Wheel positions top-down (%zu authored, "
            "extent %.3g m)",
            current->wheels.size(),
            static_cast<double>(extent));
      } else if (current != nullptr) {
        ImGui::TextDisabled(
            "No authored wheel positions for this type "
            "(%s)",
            vehicle64::vehicle_type_name(current->type));
      }
    }
    // 163rd cut: vehicle definition section
    // (vehicle definitions, power parameters,
    // seat table, named diagnostics) inside this
    // Vehicle panel below the vehicle64 rows /
    // selected-vehicle sliders / wheel plot; not
    // registered, registry stays 68.
    const vehicle163::SectionResult163 vehicle_section =
        vehicle163::render_section163(
            &state->vehicle163, &result.vehicle163_probe);
    if (!vehicle_section.error.empty() &&
        state->last_error.empty())
      state->last_error = vehicle_section.error;
    if (vehicle_section.error.empty() &&
        state->last_error.compare(0, 10, "Vehicle163") == 0)
      state->last_error.clear();
    // 167th cut: road-network definition section
    // (network definitions, node / segment tables,
    // named diagnostics) inside this Vehicle panel
    // below the vehicle163 section; not registered,
    // registry stays 68.
    const road167::SectionResult167 road_section =
        road167::render_section167(&state->road167,
                                   &result.road167_probe);
    if (!road_section.error.empty() &&
        state->last_error.empty())
      state->last_error = road_section.error;
    if (road_section.error.empty() &&
        state->last_error.compare(0, 7, "Road167") == 0)
      state->last_error.clear();

    if (ImGui::SmallButton("Simulate"))
      state->last_error = vehicle64::simulate(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        vehicle64::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Quest / Dialogue (quest) ----------------------
struct QuestState {
  std::string selected_quest;     // empty = none
  std::string selected_dialogue;  // empty = none
  int next_id = 1;
  std::string last_error;
  // 153rd cut: quest chain / objective section
  // state (quest definitions, objective conditions,
  // prerequisite chain, derived state machine),
  // drawn below the quest64 editor.
  quest153::State153 quest153 =
      quest153::make_default_state153();
  // 154th cut: dialogue tree / branch section state
  // (dialogue nodes, choice branches, named
  // conditions, jump targets), drawn below the
  // quest153 section.
  dialogue154::State154 dialogue154 =
      dialogue154::make_default_state154();
  // 155th cut: backpack / item-definition section
  // state (item definitions, backpack slots, stack
  // merge/split, weight totals), drawn below the
  // dialogue154 section. No inventory panel exists
  // in the registry; this panel already authors
  // item references (rewards, has-item conditions).
  inventory155::State155 inventory155 =
      inventory155::make_default_state155();
  // 158th cut: shop / economy definition section
  // state (shop definitions, stock entries, buy /
  // sell price data layer), drawn below the
  // inventory155 section so shops sit beside the
  // item definitions they reference. No shop panel
  // exists in the registry.
  shop158::State158 shop158 =
      shop158::make_default_state158();
  // 159th cut: crafting / recipe definition
  // section state (recipe definitions, material
  // and output entries, station / duration data
  // layer), drawn below the shop158 section so
  // recipes sit beside the item definitions they
  // reference. No crafting panel exists in the
  // registry.
  craft159::State159 craft159 =
      craft159::make_default_state159();
  // 160th cut: loot table definition section
  // state (loot table definitions, weighted
  // entries, rolls / pity data layer), drawn
  // below the craft159 section so tables sit
  // beside the item definitions they reference.
  // No loot panel exists in the registry.
  loot160::State160 loot160 =
      loot160::make_default_state160();
  // 161st cut: status effect / buff definition
  // section state (buff definitions, duration /
  // stack policy / dispel / modifier / tick data
  // layer), drawn below the loot160 section so
  // effects sit beside the skills and loot that
  // would grant them. No buff panel exists in the
  // registry.
  buff161::State161 buff161 =
      buff161::make_default_state161();
  // 156th cut: skill / ability definition section
  // state (skill definitions, cooldown / cost /
  // prerequisite levels, loadout entries), drawn
  // below the inventory155 section. No skill panel
  // exists in the registry; this panel already
  // authors progression unlock references.
  skill156::State156 skill156 =
      skill156::make_default_state156();
};

struct QuestResult {
  DrawResult draw;  // rows_shown = quests + dialogues
  std::size_t quests_shown = 0;
  std::size_t objectives_shown = 0;
  std::size_t rewards_shown = 0;
  std::size_t dialogues_shown = 0;
  std::size_t nodes_shown = 0;
  std::size_t choices_shown = 0;
  std::size_t unreachable_shown = 0;
  bool executed = false;  // nothing executes here
  std::string validation_error;
  // 153rd cut: quest chain / objective section
  // probe, filled by draw_quest (section of that
  // panel, registry stays 68).
  quest153::Probe153 quest153_probe;
  // 154th cut: dialogue tree / branch section
  // probe, filled by draw_quest (section of that
  // panel, registry stays 68).
  dialogue154::Probe154 dialogue154_probe;
  // 155th cut: backpack / item-definition section
  // probe, filled by draw_quest (section of that
  // panel, registry stays 68).
  inventory155::Probe155 inventory155_probe;
  // 158th cut: shop / economy definition section
  // probe, filled by draw_quest (section of that
  // panel, registry stays 68).
  shop158::Probe158 shop158_probe;
  // 159th cut: crafting / recipe definition
  // section probe, filled by draw_quest (section
  // of that panel, registry stays 68).
  craft159::Probe159 craft159_probe;
  // 160th cut: loot table definition section
  // probe, filled by draw_quest (section of that
  // panel, registry stays 68).
  loot160::Probe160 loot160_probe;
  // 161st cut: status effect / buff definition
  // section probe, filled by draw_quest (section
  // of that panel, registry stays 68).
  buff161::Probe161 buff161_probe;
  // 156th cut: skill / ability definition section
  // probe, filled by draw_quest (section of that
  // panel, registry stays 68).
  skill156::Probe156 skill156_probe;
};

inline QuestResult draw_quest(const char* window_title,
                              QuestState* state,
                              quest64::QuestPanel* panel) {
  QuestResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels79NullRefused:quest";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Quest / Dialogue");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu quests, %zu dialogues; executed=false, "
        "quest/dialogue execution NOT_VERIFIED)",
        panel->quests.size(), panel->dialogues.size());
    result.validation_error = quest64::validate_panel(*panel);
    result.executed = panel->executed;
    detail::error_line(result.validation_error);

    ImGui::TextUnformatted("Quests");
    if (panel->quests.empty())
      ImGui::TextDisabled(
          "No quests in this panel (empty document; "
          "none is invented)");
    for (const quest64::Quest& quest : panel->quests) {
      ImGui::PushID(quest.id.c_str());
      char label[320];
      std::snprintf(label, sizeof(label),
                    "%s \"%s\" objectives %zu prerequisites "
                    "%zu rewards %zu",
                    quest.id.c_str(), quest.title.c_str(),
                    quest.objectives.size(),
                    quest.prerequisite_quest_ids.size(),
                    quest.rewards.size());
      if (ImGui::Selectable(label,
                            state->selected_quest == quest.id))
        state->selected_quest = quest.id;
      for (const quest64::Objective& objective :
           quest.objectives) {
        ImGui::TextDisabled(
            "  objective %s [%s] target %s count %u",
            objective.id.c_str(),
            quest64::objective_type_name(objective.type),
            objective.target_id.c_str(),
            objective.required_count);
        ++result.objectives_shown;
      }
      for (const std::string& prereq :
           quest.prerequisite_quest_ids)
        ImGui::TextDisabled("  prerequisite %s",
                            prereq.c_str());
      for (const quest64::Reward& reward : quest.rewards) {
        ImGui::TextDisabled(
            "  reward [%s] amount %lld%s%s",
            quest64::reward_kind_name(reward.kind),
            static_cast<long long>(reward.amount),
            reward.item_id.empty() ? "" : " item ",
            reward.item_id.c_str());
        ++result.rewards_shown;
      }
      ++result.quests_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (ImGui::SmallButton("Add Quest")) {
      quest64::Quest quest;
      quest.id = detail::unique_id(
          "quest", &state->next_id,
          [&](const std::string& id) {
            return panel->find_quest(id) != nullptr;
          });
      quest.title = "New quest " + quest.id;
      quest64::Objective objective;
      objective.id = "objective_1";
      objective.type = quest64::ObjectiveType::Reach;
      objective.target_id = "reach_target";
      objective.required_count = 1;
      quest.objectives.push_back(objective);
      state->last_error = quest64::add_quest(panel, quest);
      if (state->last_error.empty())
        state->selected_quest = quest.id;
    }
    const quest64::Quest* selected_quest =
        panel->find_quest(state->selected_quest);
    if (selected_quest != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Quest")) {
        state->last_error = quest64::remove_quest(
            panel, state->selected_quest);
        if (state->last_error.empty())
          state->selected_quest.clear();
        selected_quest = panel->find_quest(state->selected_quest);
      }
    }
    if (selected_quest != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected quest: %s \"%s\"",
                  selected_quest->id.c_str(),
                  selected_quest->title.c_str());
      quest64::Quest edit = *selected_quest;
      bool edited = false;
      // Count sliders for collect/kill objectives only;
      // single objectives must stay at count 1 by rule.
      for (std::size_t i = 0; i < edit.objectives.size();
           ++i) {
        quest64::Objective& objective = edit.objectives[i];
        if (objective.type == quest64::ObjectiveType::Collect ||
            objective.type == quest64::ObjectiveType::Kill) {
          ImGui::PushID(static_cast<int>(i));
          int count = static_cast<int>(objective.required_count);
          char count_label[128];
          std::snprintf(count_label, sizeof(count_label),
                        "%s count", objective.id.c_str());
          if (detail::slider_int(count_label, &count, 1, 1000)) {
            objective.required_count =
                static_cast<std::uint32_t>(count);
            edited = true;
          }
          ImGui::PopID();
        }
      }
      for (std::size_t i = 0; i < edit.rewards.size(); ++i) {
        ImGui::PushID(1000 + static_cast<int>(i));
        int amount = static_cast<int>(std::min<std::int64_t>(
            edit.rewards[i].amount, 100000));
        char amount_label[128];
        std::snprintf(amount_label, sizeof(amount_label),
                      "%s reward amount",
                      quest64::reward_kind_name(
                          edit.rewards[i].kind));
        if (detail::slider_int(amount_label, &amount, 1,
                               100000)) {
          edit.rewards[i].amount = amount;
          edited = true;
        }
        ImGui::PopID();
      }
      if (ImGui::SmallButton("Add Collect Objective")) {
        quest64::Objective objective;
        objective.id = detail::unique_id(
            "objective", &state->next_id,
            [&](const std::string& id) {
              for (const quest64::Objective& entry :
                   edit.objectives)
                if (entry.id == id) return true;
              return false;
            });
        objective.type = quest64::ObjectiveType::Collect;
        objective.target_id = "collect_target";
        objective.required_count = 3;
        edit.objectives.push_back(objective);
        edited = true;
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Add XP Reward")) {
        quest64::Reward reward;
        reward.kind = quest64::RewardKind::Xp;
        reward.amount = 100;
        edit.rewards.push_back(reward);
        edited = true;
      }
      if (edited)
        state->last_error = quest64::update_quest(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Dialogues");
    if (panel->dialogues.empty())
      ImGui::TextDisabled(
          "No dialogue trees in this panel (empty "
          "document; none is invented)");
    for (const quest64::DialogueTree& tree : panel->dialogues) {
      ImGui::PushID(tree.id.c_str());
      char label[320];
      std::snprintf(label, sizeof(label),
                    "%s quest %s start %s nodes %zu",
                    tree.id.c_str(),
                    tree.quest_id.empty() ? "(standalone)"
                                          : tree.quest_id.c_str(),
                    tree.start_node_id.c_str(),
                    tree.nodes.size());
      if (ImGui::Selectable(
              label, state->selected_dialogue == tree.id))
        state->selected_dialogue = tree.id;
      for (const quest64::DialogueNode& node : tree.nodes) {
        ImGui::TextDisabled(
            "  node %s %s: \"%s\"%s", node.id.c_str(),
            node.speaker.c_str(), node.text.c_str(),
            node.is_terminal ? " [terminal]" : "");
        ++result.nodes_shown;
        for (const quest64::DialogueChoice& choice :
             node.choices) {
          ImGui::TextDisabled(
              "    choice %s \"%s\" -> %s [%s%s%s]",
              choice.id.c_str(), choice.text.c_str(),
              choice.next_node_id.c_str(),
              quest64::condition_kind_name(
                  choice.condition.kind),
              choice.condition.ref_id.empty() ? "" : " ",
              choice.condition.ref_id.c_str());
          ++result.choices_shown;
        }
      }
      ++result.dialogues_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (ImGui::SmallButton("Add Dialogue")) {
      quest64::DialogueTree tree;
      tree.id = detail::unique_id(
          "dialogue", &state->next_id,
          [&](const std::string& id) {
            return panel->find_dialogue(id) != nullptr;
          });
      tree.start_node_id = "start";
      quest64::DialogueNode start;
      start.id = "start";
      start.speaker = "Speaker";
      start.text = "Opening line.";
      quest64::DialogueChoice choice;
      choice.id = "continue";
      choice.text = "Continue";
      choice.next_node_id = "end";
      start.choices.push_back(choice);
      quest64::DialogueNode end;
      end.id = "end";
      end.speaker = "Speaker";
      end.text = "Closing line.";
      end.is_terminal = true;
      tree.nodes = {start, end};
      state->last_error = quest64::add_dialogue(panel, tree);
      if (state->last_error.empty())
        state->selected_dialogue = tree.id;
    }
    const quest64::DialogueTree* selected_dialogue =
        panel->find_dialogue(state->selected_dialogue);
    if (selected_dialogue != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Dialogue")) {
        state->last_error = quest64::remove_dialogue(
            panel, state->selected_dialogue);
        if (state->last_error.empty())
          state->selected_dialogue.clear();
        selected_dialogue =
            panel->find_dialogue(state->selected_dialogue);
      }
    }

    // Node-graph canvas + reachability for the
    // selected dialogue (authored nodes/choices only).
    if (selected_dialogue != nullptr) {
      const quest64::DialogueReport report =
          quest64::report_dialogue(*panel,
                                   selected_dialogue->id);
      if (!report.ok()) {
        detail::error_line(report.error);
      } else {
        result.unreachable_shown =
            report.unreachable_node_ids.size();
        std::string line =
            "Dialogue " + selected_dialogue->id +
            ": reachable " +
            std::to_string(report.reachable_nodes) + "/" +
            std::to_string(selected_dialogue->nodes.size()) +
            ", terminal " +
            std::to_string(report.terminal_nodes) +
            ", unreachable";
        if (report.unreachable_node_ids.empty())
          line += " (none)";
        for (const std::string& id :
             report.unreachable_node_ids)
          line += " " + id;
        line += "; executed=false (report only)";
        ImGui::TextWrapped("%s", line.c_str());
      }
      const std::size_t node_count =
          selected_dialogue->nodes.size();
      if (node_count > 0) {
        const int columns =
            static_cast<int>(std::ceil(std::sqrt(
                static_cast<double>(node_count))));
        const float cell_w = 130.0f;
        const float cell_h = 54.0f;
        const int rows = static_cast<int>(
            (node_count + static_cast<std::size_t>(columns) - 1) /
            static_cast<std::size_t>(columns));
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float width = columns * cell_w;
        const float height = rows * cell_h;
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(
            origin, ImVec2(origin.x + width, origin.y + height),
            IM_COL32(26, 28, 34, 255));
        const auto node_centre = [&](std::size_t index) {
          const int col =
              static_cast<int>(index) % columns;
          const int row =
              static_cast<int>(index) / columns;
          return ImVec2(origin.x + col * cell_w + cell_w * 0.5f,
                        origin.y + row * cell_h + cell_h * 0.5f);
        };
        const auto index_of = [&](const std::string& id) {
          for (std::size_t i = 0; i < node_count; ++i)
            if (selected_dialogue->nodes[i].id == id)
              return static_cast<int>(i);
          return -1;
        };
        for (std::size_t i = 0; i < node_count; ++i)
          for (const quest64::DialogueChoice& choice :
               selected_dialogue->nodes[i].choices) {
            const int target = index_of(choice.next_node_id);
            if (target < 0) continue;
            draw->AddLine(
                node_centre(i),
                node_centre(static_cast<std::size_t>(target)),
                IM_COL32(120, 200, 240, 255), 1.5f);
          }
        for (std::size_t i = 0; i < node_count; ++i) {
          const quest64::DialogueNode& node =
              selected_dialogue->nodes[i];
          const ImVec2 centre = node_centre(i);
          const ImVec2 lo(centre.x - cell_w * 0.42f,
                          centre.y - cell_h * 0.38f);
          const ImVec2 hi(centre.x + cell_w * 0.42f,
                          centre.y + cell_h * 0.38f);
          const bool is_start =
              node.id == selected_dialogue->start_node_id;
          draw->AddRectFilled(
              lo, hi,
              node.is_terminal ? IM_COL32(70, 60, 90, 255)
                               : IM_COL32(45, 58, 78, 255));
          draw->AddRect(lo, hi,
                        is_start
                            ? IM_COL32(255, 210, 90, 255)
                            : IM_COL32(120, 130, 150, 255),
                        0.0f, 0, is_start ? 2.0f : 1.0f);
          draw->AddText(ImVec2(lo.x + 5.0f, lo.y + 4.0f),
                        IM_COL32(225, 230, 240, 255),
                        node.id.c_str());
          draw->AddText(ImVec2(lo.x + 5.0f, lo.y + 20.0f),
                        IM_COL32(160, 165, 178, 255),
                        node.speaker.c_str());
        }
        ImGui::Dummy(ImVec2(width, height));
        ImGui::TextDisabled(
            "Dialogue graph (yellow = start, purple = "
            "terminal, arrows = choices)");
      }
    }
    if (ImGui::SmallButton("Execute"))
      state->last_error = quest64::execute(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    // 153rd cut: quest chain / objective section
    // (quest definitions, objective conditions,
    // prerequisite chain, derived locked / available
    // / active / completed / failed state, named
    // diagnostics) inside this Quest / Dialogue
    // panel; not registered, registry stays 68.
    const quest153::SectionResult153 chain_section =
        quest153::render_section153(&state->quest153,
                                    &result.quest153_probe);
    if (!chain_section.error.empty() &&
        state->last_error.empty())
      state->last_error = chain_section.error;
    if (chain_section.error.empty() &&
        state->last_error.compare(0, 8, "Quest153") == 0)
      state->last_error.clear();
    // 154th cut: dialogue tree / branch section
    // (dialogue nodes, choice branches, named
    // conditions, jump targets, named diagnostics)
    // inside this Quest / Dialogue panel; not
    // registered, registry stays 68.
    const dialogue154::SectionResult154 dialogue_section =
        dialogue154::render_section154(
            &state->dialogue154, &result.dialogue154_probe);
    if (!dialogue_section.error.empty() &&
        state->last_error.empty())
      state->last_error = dialogue_section.error;
    if (dialogue_section.error.empty() &&
        state->last_error.compare(0, 11, "Dialogue154") == 0)
      state->last_error.clear();
    // 155th cut: backpack / item-definition section
    // (item definitions, backpack slots, stack
    // merge/split, weight totals, named diagnostics)
    // inside this Quest / Dialogue panel; not
    // registered, registry stays 68.
    const inventory155::SectionResult155 inventory_section =
        inventory155::render_section155(
            &state->inventory155,
            &result.inventory155_probe);
    if (!inventory_section.error.empty() &&
        state->last_error.empty())
      state->last_error = inventory_section.error;
    if (inventory_section.error.empty() &&
        state->last_error.compare(0, 12, "Inventory155") == 0)
      state->last_error.clear();
    // 158th cut: shop / economy definition section
    // (shop definitions, stock entries, buy / sell
    // prices, named diagnostics) inside this Quest /
    // Dialogue panel below the inventory155 section;
    // not registered, registry stays 68.
    const shop158::SectionResult158 shop_section =
        shop158::render_section158(&state->shop158,
                                   &result.shop158_probe);
    if (!shop_section.error.empty() &&
        state->last_error.empty())
      state->last_error = shop_section.error;
    if (shop_section.error.empty() &&
        state->last_error.compare(0, 7, "Shop158") == 0)
      state->last_error.clear();
    // 159th cut: crafting / recipe definition
    // section (recipe definitions, material and
    // output entries, station / duration, named
    // diagnostics) inside this Quest / Dialogue
    // panel below the shop158 section; not
    // registered, registry stays 68.
    const craft159::SectionResult159 craft_section =
        craft159::render_section159(&state->craft159,
                                    &result.craft159_probe);
    if (!craft_section.error.empty() &&
        state->last_error.empty())
      state->last_error = craft_section.error;
    if (craft_section.error.empty() &&
        state->last_error.compare(0, 8, "Craft159") == 0)
      state->last_error.clear();
    // 160th cut: loot table definition section
    // (loot table definitions, weighted entries,
    // rolls / pity, named diagnostics) inside
    // this Quest / Dialogue panel below the
    // craft159 section; not registered, registry
    // stays 68.
    const loot160::SectionResult160 loot_section =
        loot160::render_section160(&state->loot160,
                                   &result.loot160_probe);
    if (!loot_section.error.empty() &&
        state->last_error.empty())
      state->last_error = loot_section.error;
    if (loot_section.error.empty() &&
        state->last_error.compare(0, 7, "Loot160") == 0)
      state->last_error.clear();
    // 161st cut: status effect / buff definition
    // section (buff definitions, duration / stack
    // policy / dispel / modifier / tick, named
    // diagnostics) inside this Quest / Dialogue
    // panel below the loot160 section; not
    // registered, registry stays 68.
    const buff161::SectionResult161 buff_section =
        buff161::render_section161(&state->buff161,
                                   &result.buff161_probe);
    if (!buff_section.error.empty() &&
        state->last_error.empty())
      state->last_error = buff_section.error;
    if (buff_section.error.empty() &&
        state->last_error.compare(0, 7, "Buff161") == 0)
      state->last_error.clear();
    // 156th cut: skill / ability definition section
    // (skill definitions, cooldown / cost /
    // prerequisite levels, loadout entries, named
    // diagnostics) inside this Quest / Dialogue
    // panel; not registered, registry stays 68.
    const skill156::SectionResult156 skill_section =
        skill156::render_section156(
            &state->skill156, &result.skill156_probe);
    if (!skill_section.error.empty() &&
        state->last_error.empty())
      state->last_error = skill_section.error;
    if (skill_section.error.empty() &&
        state->last_error.compare(0, 8, "Skill156") == 0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        quest64::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Ecology / Foliage (ecology) -------------------
struct EcologyState {
  std::string selected_species;  // empty = none
  std::string selected_zone;     // empty = none
  int seed = 1;
  int next_id = 1;
  std::string last_error;
  // 157th cut: enemy / encounter definition
  // section state (enemy definitions, spawn
  // points, encounter waves and groups), drawn
  // below the ecology rows. No encounter panel
  // exists in the registry; this panel already
  // authors species rows and distribution zones.
  encounter157::State157 encounter157 =
      encounter157::make_default_state157();
  // 165th cut: biome definition section state
  // (biome climate definitions, species table,
  // diversity data layer), drawn below the
  // ecology65 species rows / zones and the
  // encounter157 section. No new panel exists in
  // the registry.
  ecology165::State165 ecology165 =
      ecology165::make_default_state165();
  // 170th cut: agriculture / crop definition
  // section state (farm definitions, plot table
  // with authored crop definitions, irrigation
  // channel table, connectivity data layer),
  // drawn below the ecology165 section. No new
  // panel exists in the registry.
  agriculture170::State170 agriculture170 =
      agriculture170::make_default_state170();
  // 171st cut: fisheries / livestock definition
  // section state (site definitions, pond / pen
  // node table with authored species definitions,
  // waterway / passage link table, connectivity
  // data layer), drawn below the agriculture170
  // section. No new panel exists in the registry.
  fisheries171::State171 fisheries171 =
      fisheries171::make_default_state171();
  // 172nd cut: mining / resource-point definition
  // section state (mine definitions, vein /
  // extraction-face node table with authored
  // mineral definitions, haulage-drift link
  // table, connectivity data layer), drawn below
  // the fisheries171 section. No new panel exists
  // in the registry.
  mining172::State172 mining172 =
      mining172::make_default_state172();
  // 173rd cut: logistics / warehouse definition
  // section state (warehouse definitions, node
  // table with authored cargo definitions,
  // transport-line link table, connectivity
  // data layer), drawn below the mining172
  // section. No new panel exists in the registry.
  logistics173::State173 logistics173 =
      logistics173::make_default_state173();
  // 174th cut: port / shipping definition
  // section state (port definitions, berth /
  // node table with authored cargo definitions,
  // shipping-route link table, connectivity
  // data layer), drawn below the logistics173
  // section. No new panel exists in the registry.
  port174::State174 port174 =
      port174::make_default_state174();
  // 175th cut: railway / track definition
  // section state (rail network definitions,
  // station / node table with authored freight
  // definitions, railway link table,
  // connectivity data layer), drawn below the
  // port174 section. No new panel exists in
  // the registry.
  rail175::State175 rail175 =
      rail175::make_default_state175();
  // 176th cut: airport / aviation definition
  // section state (airport network definitions,
  // runway / node table with authored cargo
  // definitions, air-route link table,
  // connectivity data layer), drawn below the
  // rail175 section. No new panel exists in
  // the registry.
  airport176::State176 airport176 =
      airport176::make_default_state176();
  // 177th cut: base station / communications
  // definition section state (base-station
  // network definitions, antenna / node table
  // with authored traffic-class definitions,
  // radio link table, connectivity data layer),
  // drawn below the airport176 section. No new
  // panel exists in the registry.
  basestation177::State177 basestation177 =
      basestation177::make_default_state177();
  // 178th cut: waterworks / supply-drainage
  // definition section state (water facility
  // definitions, node table with authored
  // water-class definitions, pipe link table,
  // connectivity data layer), drawn below the
  // basestation177 section. No new panel exists
  // in the registry.
  waterworks178::State178 waterworks178 =
      waterworks178::make_default_state178();
  // 179th cut: fire / rescue definition
  // section state (fire/rescue facility
  // definitions, node table with authored
  // supply-class definitions, route link table,
  // connectivity data layer), drawn below the
  // waterworks178 section. No new panel exists
  // in the registry.
  firerescue179::State179 firerescue179 =
      firerescue179::make_default_state179();
  // 180th cut: medical / hospital definition
  // section state (hospital facility
  // definitions, node table with authored
  // care-class definitions, route link table,
  // connectivity data layer), drawn below the
  // firerescue179 section. No new panel exists
  // in the registry.
  hospital180::State180 hospital180 =
      hospital180::make_default_state180();
  // 181st cut: education / school definition
  // section state (school facility
  // definitions, node table with authored
  // course-class definitions, route link table,
  // connectivity data layer), drawn below the
  // hospital180 section. No new panel exists
  // in the registry.
  school181::State181 school181 =
      school181::make_default_state181();
  // 182nd cut: law enforcement / police
  // definition section state (police facility
  // definitions, node table with authored
  // case-class definitions, route link table,
  // connectivity data layer), drawn below the
  // school181 section. No new panel exists
  // in the registry.
  police182::State182 police182 =
      police182::make_default_state182();
  // 183rd cut: tourism / scenic attractions
  // definition section state (tourism facility
  // definitions, node table with authored
  // ticket-class definitions, route link table,
  // connectivity data layer), drawn below the
  // police182 section. No new panel exists
  // in the registry.
  tourism183::State183 tourism183 =
      tourism183::make_default_state183();
  // 184th cut: stadium / sports venues
  // definition section state (stadium facility
  // definitions, node table with authored
  // seat-class definitions, route link table,
  // connectivity data layer), drawn below the
  // tourism183 section. No new panel exists
  // in the registry.
  stadium184::State184 stadium184 =
      stadium184::make_default_state184();
  // 185th cut: retail / shopping venues
  // definition section state (retail facility
  // definitions, node table with authored
  // goods-class definitions, route link table,
  // connectivity data layer), drawn below the
  // stadium184 section. No new panel exists
  // in the registry.
  retail185::State185 retail185 =
      retail185::make_default_state185();
  // 186th cut: food / dining venues
  // definition section state (food facility
  // definitions, node table with authored
  // menu-class definitions, route link table,
  // connectivity data layer), drawn below the
  // retail185 section. No new panel exists
  // in the registry.
  food186::State186 food186 =
      food186::make_default_state186();
  // 187th cut: hotel / lodging venues
  // definition section state (hotel facility
  // definitions, node table with authored
  // room-class definitions, route link table,
  // connectivity data layer), drawn below the
  // food186 section. No new panel exists
  // in the registry.
  hotel187::State187 hotel187 =
      hotel187::make_default_state187();
  // 188th cut: office / workplace venues
  // definition section state (office facility
  // definitions, node table with authored
  // workspace-class definitions, route link table,
  // connectivity data layer), drawn below the
  // hotel187 section. No new panel exists
  // in the registry.
  office188::State188 office188 =
      office188::make_default_state188();
  // 189th cut: residential / community venues
  // definition section state (residential facility
  // definitions, node table with authored
  // dwelling-class definitions, route link table,
  // connectivity data layer), drawn below the
  // office188 section. No new panel exists
  // in the registry.
  residential189::State189 residential189 =
      residential189::make_default_state189();
  // 190th cut: factory / manufacturing venues
  // definition section state (factory facility
  // definitions, node table with authored
  // workstation-class definitions, route link table,
  // connectivity data layer), drawn below the
  // residential189 section. No new panel exists
  // in the registry.
  factory190::State190 factory190 =
      factory190::make_default_state190();
  // 191st cut: powerplant / energy station
  // definition section state (powerplant facility
  // definitions, node table with authored
  // generator-class definitions, route link table,
  // connectivity data layer), drawn below the
  // factory190 section. No new panel exists
  // in the registry.
  powerplant191::State191 powerplant191 =
      powerplant191::make_default_state191();
  // 192nd cut: recycling / waste sorting
  // definition section state (recycling facility
  // definitions, node table with authored
  // waste-class definitions, route link table,
  // connectivity data layer), drawn below the
  // powerplant191 section. No new panel exists
  // in the registry.
  recycling192::State192 recycling192 =
      recycling192::make_default_state192();
  // 193rd cut: park / green space
  // definition section state (park facility
  // definitions, node table with authored
  // green-class definitions, route link table,
  // connectivity data layer), drawn below the
  // recycling192 section. No new panel exists
  // in the registry.
  park193::State193 park193 =
      park193::make_default_state193();
  // 194th cut: cemetery / memorial
  // definition section state (cemetery facility
  // definitions, node table with authored
  // plot-class definitions, route link table,
  // connectivity data layer), drawn below the
  // park193 section. No new panel exists
  // in the registry.
  cemetery194::State194 cemetery194 =
      cemetery194::make_default_state194();
  // 195th cut: worship / prayer place
  // definition section state (worship facility
  // definitions, node table with authored
  // seat-class definitions, route link table,
  // connectivity data layer), drawn below the
  // cemetery194 section. No new panel exists
  // in the registry.
  worship195::State195 worship195 =
      worship195::make_default_state195();
  // 196th cut: culture / theatre
  // definition section state (theatre facility
  // definitions, node table with authored
  // seat-class definitions, route link table,
  // connectivity data layer), drawn below the
  // worship195 section. No new panel exists
  // in the registry.
  theatre196::State196 theatre196 =
      theatre196::make_default_state196();
  // 197th cut: library / archives
  // definition section state (library facility
  // definitions, node table with authored
  // collection-class definitions, route link table,
  // connectivity data layer), drawn below the
  // theatre196 section. No new panel exists
  // in the registry.
  library197::State197 library197 =
      library197::make_default_state197();
  // 198th cut: museum / exhibition
  // definition section state (museum facility
  // definitions, node table with authored
  // exhibit-class definitions, route link table,
  // connectivity data layer), drawn below the
  // library197 section. No new panel exists
  // in the registry.
  museum198::State198 museum198 =
      museum198::make_default_state198();
  // 199th cut: zoo / aquarium
  // definition section state (zoo facility
  // definitions, node table with authored
  // animal-class definitions, route link table,
  // connectivity data layer), drawn below the
  // museum198 section. No new panel exists
  // in the registry.
  zoo199::State199 zoo199 =
      zoo199::make_default_state199();
  // 200th cut: amusement park / theme park
  // definition section state (amusement facility
  // definitions, node table with authored
  // ride-class definitions, route link table,
  // connectivity data layer), drawn below the
  // zoo199 section. No new panel exists
  // in the registry.
  amusement200::State200 amusement200 =
      amusement200::make_default_state200();
  // 201st cut: cinema / screening
  // definition section state (cinema facility
  // definitions, node table with authored
  // seat-class definitions, route link table,
  // connectivity data layer), drawn below the
  // amusement200 section. No new panel exists
  // in the registry.
  cinema201::State201 cinema201 =
      cinema201::make_default_state201();
  // 202nd cut: fitness / wellness
  // definition section state (fitness facility
  // definitions, node table with authored
  // equipment-class definitions, route link table,
  // connectivity data layer), drawn below the
  // cinema201 section. No new panel exists
  // in the registry.
  fitness202::State202 fitness202 =
      fitness202::make_default_state202();
  // 203rd cut: beauty / personal-care
  // definition section state (beauty facility
  // definitions, node table with authored
  // station-class definitions, route link table,
  // connectivity data layer), drawn below the
  // fitness202 section. No new panel exists
  // in the registry.
  beauty203::State203 beauty203 =
      beauty203::make_default_state203();
  // 204th cut: pet / veterinary-care
  // definition section state (pet facility
  // definitions, node table with authored
  // kennel-class definitions, route link table,
  // connectivity data layer), drawn below the
  // beauty203 section. No new panel exists
  // in the registry.
  pet204::State204 pet204 =
      pet204::make_default_state204();
  // 205th cut: auto-repair / 4S-service
  // definition section state (auto-repair facility
  // definitions, node table with authored
  // bay-class definitions, route link table,
  // connectivity data layer), drawn below the
  // pet204 section. No new panel exists
  // in the registry.
  autorepair205::State205 autorepair205 =
      autorepair205::make_default_state205();
  // 206th cut: fuel-station / EV-charging
  // definition section state (fuel-station facility
  // definitions, node table with authored
  // pump-class definitions, route link table,
  // connectivity data layer), drawn below the
  // autorepair205 section. No new panel exists
  // in the registry.
  fuelstation206::State206 fuelstation206 =
      fuelstation206::make_default_state206();
  // 207th cut: parking / garage
  // definition section state (parking facility
  // definitions, node table with authored
  // space-class definitions, route link table,
  // connectivity data layer), drawn below the
  // fuelstation206 section. No new panel exists
  // in the registry.
  parking207::State207 parking207 =
      parking207::make_default_state207();
  // 209th cut: bus / metro transit
  // definition section state (transit facility
  // definitions, node table with authored
  // service-class definitions, route link table,
  // connectivity data layer), drawn below the
  // parking207 section. No new panel exists
  // in the registry.
  transit209::State209 transit209 =
      transit209::make_default_state209();
  // 210th cut: taxi / ride-hailing
  // definition section state (taxi facility
  // definitions, node table with authored
  // ride-class definitions, route link table,
  // connectivity data layer), drawn below the
  // transit209 section. No new panel exists
  // in the registry.
  taxi210::State210 taxi210 =
      taxi210::make_default_state210();
  // 211th cut: courier / postal
  // definition section state (courier facility
  // definitions, node table with authored
  // parcel-class definitions, route link table,
  // connectivity data layer), drawn below the
  // taxi210 section. No new panel exists
  // in the registry.
  courier211::State211 courier211 =
      courier211::make_default_state211();
  // 212th cut: bank / finance
  // definition section state (bank facility
  // definitions, node table with authored
  // business-class definitions, service link table,
  // connectivity data layer), drawn below the
  // courier211 section. No new panel exists
  // in the registry.
  bank212::State212 bank212 =
      bank212::make_default_state212();
  // 213th cut: civic / municipal
  // definition section state (civic facility
  // definitions, node table with authored
  // matter-class definitions, service link table,
  // connectivity data layer), drawn below the
  // bank212 section. No new panel exists
  // in the registry.
  civic213::State213 civic213 =
      civic213::make_default_state213();
  // 214th cut: court / judicial
  // definition section state (court facility
  // definitions, node table with authored
  // case-class definitions, case link table,
  // connectivity data layer), drawn below the
  // civic213 section. No new panel exists
  // in the registry.
  court214::State214 court214 =
      court214::make_default_state214();
  // 216th cut: prison / correctional
  // definition section state (prison facility
  // definitions, node table with authored
  // custody-class definitions, custody link table,
  // connectivity data layer), drawn below the
  // court214 section. No new panel exists
  // in the registry.
  prison216::State216 prison216 =
      prison216::make_default_state216();
  // 217th cut: insurance / social-security
  // definition section state (insurance facility
  // definitions, node table with authored
  // cover-class definitions, policy/claim link table,
  // connectivity data layer), drawn below the
  // prison216 section. No new panel exists
  // in the registry.
  insurance217::State217 insurance217 =
      insurance217::make_default_state217();
  // 218th cut: telecom / carrier
  // definition section state (telecom facility
  // definitions, node table with authored
  // plan-class definitions, service/repair link table,
  // connectivity data layer), drawn below the
  // insurance217 section. No new panel exists
  // in the registry.
  telecom218::State218 telecom218 =
      telecom218::make_default_state218();
  // 219th cut: media / broadcast
  // definition section state (media facility
  // definitions, node table with authored
  // program-category definitions, broadcast/production link table,
  // connectivity data layer), drawn below the
  // telecom218 section. No new panel exists
  // in the registry.
  media219::State219 media219 =
      media219::make_default_state219();
  // 220th cut: internet / datacenter
  // definition section state (datacenter facility
  // definitions, node table with authored
  // compute-category definitions, data/fabric link table,
  // connectivity data layer), drawn below the
  // media219 section. No new panel exists
  // in the registry.
  datacenter220::State220 datacenter220 =
      datacenter220::make_default_state220();
  // 221st cut: ecommerce / warehouse-distribution
  // definition section state (ecommerce warehouse
  // facility definitions, node table with authored
  // order-category definitions, parcel/conveyor link table,
  // connectivity data layer), drawn below the
  // datacenter220 section. No new panel exists
  // in the registry.
  ecommerce221::State221 ecommerce221 =
      ecommerce221::make_default_state221();
  // 222nd cut: freight / cargo-transfer
  // definition section state (freight yard
  // facility definitions, node table with authored
  // waybill-category definitions, freight/shunt link table,
  // connectivity data layer), drawn below the
  // ecommerce221 section. No new panel exists
  // in the registry.
  freight222::State222 freight222 =
      freight222::make_default_state222();
  // 223rd cut: coldchain / fresh-goods
  // definition section state (coldchain
  // facility definitions, node table with authored
  // fresh-category definitions, coldchain/transfer link table,
  // connectivity data layer), drawn below the
  // freight222 section. No new panel exists
  // in the registry.
  coldchain223::State223 coldchain223 =
      coldchain223::make_default_state223();
  // 224th cut: customs / port
  // definition section state (customs
  // facility definitions, node table with authored
  // declaration-category definitions, customs/inspection link table,
  // connectivity data layer), drawn below the
  // coldchain223 section. No new panel exists
  // in the registry.
  customs224::State224 customs224 =
      customs224::make_default_state224();
  // 225th cut: quality / testing
  // definition section state (quality
  // facility definitions, node table with authored
  // sample-category definitions, quality/testing link table,
  // connectivity data layer), drawn below the
  // customs224 section. No new panel exists
  // in the registry.
  quality225::State225 quality225 =
      quality225::make_default_state225();
  // 226th cut: meteorology / monitoring
  // definition section state (meteorology
  // facility definitions, node table with authored
  // observation-category definitions, meteorology/monitoring link table,
  // connectivity data layer), drawn below the
  // quality225 section. No new panel exists
  // in the registry.
  meteorology226::State226 meteorology226 =
      meteorology226::make_default_state226();
  // 227th cut: seismic / geological
  // definition section state (seismic/geological
  // facility definitions, node table with authored
  // monitoring-category definitions, seismic/geological link table,
  // connectivity data layer), drawn below the
  // meteorology226 section. No new panel exists
  // in the registry.
  seismic227::State227 seismic227 =
      seismic227::make_default_state227();
  // 228th cut: hydrology / flood-control
  // definition section state (hydrology/flood-control
  // facility definitions, node table with authored
  // hydrology-category definitions, hydrology/flood-control link table,
  // connectivity data layer), drawn below the
  // seismic227 section. No new panel exists
  // in the registry.
  hydrology228::State228 hydrology228 =
      hydrology228::make_default_state228();
  // 229th cut: forestry / forest-fire
  // definition section state (forestry/forest-fire
  // facility definitions, node table with authored
  // forestry-category definitions, forestry/forest-fire link table,
  // connectivity data layer), drawn below the
  // hydrology228 section. No new panel exists
  // in the registry.
  forestry229::State229 forestry229 =
      forestry229::make_default_state229();
  // 230th cut: ocean / fishery-administration
  // definition section state (ocean/fishery-administration
  // facility definitions, node table with authored
  // sea-category definitions, ocean/fishery-administration link table,
  // connectivity data layer), drawn below the
  // forestry229 section. No new panel exists
  // in the registry.
  ocean230::State230 ocean230 =
      ocean230::make_default_state230();
  // 231st cut: natural-resource / mining-administration
  // definition section state (natural-resource/mining-administration
  // facility definitions, node table with authored
  // mineral-category definitions, natural-resource/mining-administration link table,
  // connectivity data layer), drawn below the
  // ocean230 section. No new panel exists
  // in the registry.
  miningadmin231::State231 miningadmin231 =
      miningadmin231::make_default_state231();
  // 232nd cut: eco-inspection / emission-supervision
  // definition section state (eco-inspection/emission-supervision
  // facility definitions, node table with authored
  // emission-category definitions, eco-inspection/emission-supervision link table,
  // connectivity data layer), drawn below the
  // miningadmin231 section. No new panel exists
  // in the registry.
  ecoadmin232::State232 ecoadmin232 =
      ecoadmin232::make_default_state232();
  // 233rd cut: emergency-management / rescue
  // definition section state (emergency-management/rescue
  // facility definitions, node table with authored
  // rescue-category definitions, emergency-management/rescue link table,
  // connectivity data layer), drawn below the
  // ecoadmin232 section. No new panel exists
  // in the registry.
  emergency233::State233 emergency233 =
      emergency233::make_default_state233();
  // 234th cut: workplace-safety / safety-supervision
  // definition section state (workplace-safety/safety-supervision
  // facility definitions, node table with authored
  // hazard-category definitions, workplace-safety/safety-supervision link table,
  // connectivity data layer), drawn below the
  // emergency233 section. No new panel exists
  // in the registry.
  safety234::State234 safety234 =
      safety234::make_default_state234();
  // 235th cut: market-regulation / market-supervision
  // definition section state (market-regulation/market-supervision
  // facility definitions, node table with authored
  // license-category definitions, market-regulation/market-supervision link table,
  // connectivity data layer), drawn below the
  // safety234 section. No new panel exists
  // in the registry.
  market235::State235 market235 =
      market235::make_default_state235();
  // 236th cut: traffic-enforcement / traffic-police
  // definition section state (traffic-enforcement/traffic-police
  // facility definitions, node table with authored
  // violation-category definitions, traffic-enforcement/traffic-police link table,
  // connectivity data layer), drawn below the
  // market235 section. No new panel exists
  // in the registry.
  traffic236::State236 traffic236 =
      traffic236::make_default_state236();
  // 237th cut: urban-enforcement / city-appearance
  // definition section state (urban-enforcement/city-appearance
  // facility definitions, node table with authored
  // case-category definitions, urban-enforcement/city-appearance link table,
  // connectivity data layer), drawn below the
  // traffic236 section. No new panel exists
  // in the registry.
  urban237::State237 urban237 =
      urban237::make_default_state237();
  // 238th cut: public-health / disease-control
  // definition section state (public-health/disease-control
  // facility definitions, node table with authored
  // case-category definitions, public-health/disease-control link table,
  // connectivity data layer), drawn below the
  // urban237 section. No new panel exists
  // in the registry.
  health238::State238 health238 =
      health238::make_default_state238();
  // 239th cut: education supervision /
  // teaching-research definition section state
  // (education-supervision/teaching-research
  // facility definitions, node table with authored
  // supervision-category definitions,
  // education-supervision/teaching-research link
  // table, connectivity data layer), drawn below
  // the health238 section. No new panel exists
  // in the registry.
  education_admin239::State239 education_admin239 =
      education_admin239::make_default_state239();
  // 240th cut: civil affairs / relief
  // definition section state
  // (civil-affairs/relief
  // facility definitions, node table with authored
  // relief-category definitions,
  // civil-affairs/relief link
  // table, connectivity data layer), drawn below
  // the education_admin239 section. No new panel exists
  // in the registry.
  civil_affairs240::State240 civil_affairs240 =
      civil_affairs240::make_default_state240();
  // 241st cut: human resources / employment
  // definition section state
  // (human-resources/employment
  // facility definitions, node table with authored
  // employment-category definitions,
  // human-resources/employment link
  // table, connectivity data layer), drawn below
  // the civil_affairs240 section. No new panel exists
  // in the registry.
  human_resources241::State241 human_resources241 =
      human_resources241::make_default_state241();
  // 242nd cut: medical insurance / settlement
  // definition section state
  // (medical-insurance/settlement
  // facility definitions, node table with authored
  // insurance-category definitions,
  // medical-insurance/settlement link
  // table, connectivity data layer), drawn below
  // the human_resources241 section. No new panel exists
  // in the registry.
  medical_insurance242::State242 medical_insurance242 =
      medical_insurance242::make_default_state242();
  // 243rd cut: housing construction / urban
  // construction definition section state
  // (housing-construction/urban-construction
  // facility definitions, node table with authored
  // construction-category definitions,
  // housing-construction/urban-construction link
  // table, connectivity data layer), drawn below
  // the medical_insurance242 section. No new panel
  // exists in the registry.
  housing_construction243::State243 housing_construction243 =
      housing_construction243::make_default_state243();
  // 244th cut: natural resources planning /
  // territorial planning definition section state
  // (natural-resources-planning/territorial-planning
  // facility definitions, node table with authored
  // planning-category definitions,
  // natural-resources-planning/territorial-planning link
  // table, connectivity data layer), drawn below
  // the housing_construction243 section. No new panel
  // exists in the registry.
  natural_resources_planning244::State244 natural_resources_planning244 =
      natural_resources_planning244::make_default_state244();
  // 245th cut: transport operations / transport
  // management definition section state
  // (transport-operations/transport-management
  // facility definitions, node table with authored
  // transport-category definitions,
  // transport-operations/transport-management link
  // table, connectivity data layer), drawn below
  // the natural_resources_planning244 section. No new panel
  // exists in the registry.
  transport_operations245::State245 transport_operations245 =
      transport_operations245::make_default_state245();
  // 246th cut: water affairs / hydrology
  // definition section state
  // (water-affairs/hydrology
  // facility definitions, node table with authored
  // water-category definitions,
  // water-affairs/hydrology link
  // table, connectivity data layer), drawn below
  // the transport_operations245 section. No new panel
  // exists in the registry.
  water246::State246 water246 =
      water246::make_default_state246();
  // 247th cut: agriculture rural affairs /
  // agricultural technology definition section
  // state (agriculture-rural/agritech facility
  // definitions, node table with authored
  // agriculture-category definitions,
  // agriculture-rural/agritech link table,
  // connectivity data layer), drawn below the
  // water246 section. No new panel exists in
  // the registry.
  agriculture_rural247::State247 agriculture_rural247 =
      agriculture_rural247::make_default_state247();
};

struct EcologyResult {
  DrawResult draw;  // rows_shown = species + zones
  std::size_t species_shown = 0;
  std::size_t zones_shown = 0;
  std::uint64_t preview_instances = 0;
  bool applied_to_scene = false;  // data-layer caliber
  std::string validation_error;
  // 157th cut: enemy / encounter definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  encounter157::Probe157 encounter157_probe;
  // 165th cut: biome definition section probe,
  // filled by draw_ecology (section of that
  // panel, registry stays 68).
  ecology165::Probe165 ecology165_probe;
  // 170th cut: agriculture / crop definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  agriculture170::Probe170 agriculture170_probe;
  // 171st cut: fisheries / livestock definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  fisheries171::Probe171 fisheries171_probe;
  // 172nd cut: mining / resource-point definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  mining172::Probe172 mining172_probe;
  // 173rd cut: logistics / warehouse definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  logistics173::Probe173 logistics173_probe;
  // 174th cut: port / shipping definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  port174::Probe174 port174_probe;
  // 175th cut: railway / track definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  rail175::Probe175 rail175_probe;
  // 176th cut: airport / aviation definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  airport176::Probe176 airport176_probe;
  // 177th cut: base station / communications
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  basestation177::Probe177 basestation177_probe;
  // 178th cut: waterworks / supply-drainage
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  waterworks178::Probe178 waterworks178_probe;
  // 179th cut: fire / rescue definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry
  // stays 68).
  firerescue179::Probe179 firerescue179_probe;
  // 180th cut: medical / hospital definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry
  // stays 68).
  hospital180::Probe180 hospital180_probe;
  // 181st cut: education / school definition
  // section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  school181::Probe181 school181_probe;
  // 182nd cut: law enforcement / police
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  police182::Probe182 police182_probe;
  // 183rd cut: tourism / scenic attractions
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  tourism183::Probe183 tourism183_probe;
  // 184th cut: stadium / sports venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  stadium184::Probe184 stadium184_probe;
  // 185th cut: retail / shopping venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  retail185::Probe185 retail185_probe;
  // 186th cut: food / dining venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  food186::Probe186 food186_probe;
  // 187th cut: hotel / lodging venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  hotel187::Probe187 hotel187_probe;
  // 188th cut: office / workplace venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  office188::Probe188 office188_probe;
  // 189th cut: residential / community venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  residential189::Probe189 residential189_probe;
  // 190th cut: factory / manufacturing venues
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  factory190::Probe190 factory190_probe;
  // 191st cut: powerplant / energy station
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  powerplant191::Probe191 powerplant191_probe;
  // 192nd cut: recycling / waste sorting
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  recycling192::Probe192 recycling192_probe;
  // 193rd cut: park / green space
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  park193::Probe193 park193_probe;
  // 194th cut: cemetery / memorial
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  cemetery194::Probe194 cemetery194_probe;
  // 195th cut: worship / prayer place
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  worship195::Probe195 worship195_probe;
  // 196th cut: culture / theatre
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  theatre196::Probe196 theatre196_probe;
  // 197th cut: library / archives
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  library197::Probe197 library197_probe;
  // 198th cut: museum / exhibition
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  museum198::Probe198 museum198_probe;
  // 199th cut: zoo / aquarium
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  zoo199::Probe199 zoo199_probe;
  // 200th cut: amusement park / theme park
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  amusement200::Probe200 amusement200_probe;
  // 201st cut: cinema / screening
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  cinema201::Probe201 cinema201_probe;
  // 202nd cut: fitness / wellness
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  fitness202::Probe202 fitness202_probe;
  // 203rd cut: beauty / personal-care
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  beauty203::Probe203 beauty203_probe;
  // 204th cut: pet / veterinary-care
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  pet204::Probe204 pet204_probe;
  // 205th cut: auto-repair / 4S-service
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  autorepair205::Probe205 autorepair205_probe;
  // 206th cut: fuel-station / EV-charging
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  fuelstation206::Probe206 fuelstation206_probe;
  // 207th cut: parking / garage
  // definition section probe, filled by
  // draw_ecology (section of that panel,
  // registry stays 68).
  parking207::Probe207 parking207_probe;
  // 209th cut: bus / metro transit
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  transit209::Probe209 transit209_probe;
  // 210th cut: taxi / ride-hailing
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  taxi210::Probe210 taxi210_probe;
  // 211th cut: courier / postal
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  courier211::Probe211 courier211_probe;
  // 212th cut: bank / finance
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  bank212::Probe212 bank212_probe;
  // 213th cut: civic / municipal
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  civic213::Probe213 civic213_probe;
  // 214th cut: court / judicial
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  court214::Probe214 court214_probe;
  // 216th cut: prison / correctional
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  prison216::Probe216 prison216_probe;
  // 217th cut: insurance / social-security
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  insurance217::Probe217 insurance217_probe;
  // 218th cut: telecom / carrier
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  telecom218::Probe218 telecom218_probe;
  // 219th cut: media / broadcast
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  media219::Probe219 media219_probe;
  // 220th cut: internet / datacenter
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  datacenter220::Probe220 datacenter220_probe;
  // 221st cut: ecommerce / warehouse-distribution
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  ecommerce221::Probe221 ecommerce221_probe;
  // 222nd cut: freight / cargo-transfer
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  freight222::Probe222 freight222_probe;
  // 223rd cut: coldchain / fresh-goods
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  coldchain223::Probe223 coldchain223_probe;
  // 224th cut: customs / port
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  customs224::Probe224 customs224_probe;
  // 225th cut: quality / testing
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  quality225::Probe225 quality225_probe;
  // 226th cut: meteorology / monitoring
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  meteorology226::Probe226 meteorology226_probe;
  // 227th cut: seismic / geological
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  seismic227::Probe227 seismic227_probe;
  // 228th cut: hydrology / flood-control
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  hydrology228::Probe228 hydrology228_probe;
  // 229th cut: forestry / forest-fire
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  forestry229::Probe229 forestry229_probe;
  // 230th cut: ocean / fishery-administration
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  ocean230::Probe230 ocean230_probe;
  // 231st cut: natural-resource / mining-administration
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  miningadmin231::Probe231 miningadmin231_probe;
  // 232nd cut: eco-inspection / emission-supervision
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  ecoadmin232::Probe232 ecoadmin232_probe;
  // 233rd cut: emergency-management / rescue
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  emergency233::Probe233 emergency233_probe;
  // 234th cut: workplace-safety / safety-supervision
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  safety234::Probe234 safety234_probe;
  // 235th cut: market-regulation / market-supervision
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  market235::Probe235 market235_probe;
  // 236th cut: traffic-enforcement / traffic-police
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  traffic236::Probe236 traffic236_probe;
  // 237th cut: urban-enforcement / city-appearance
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  urban237::Probe237 urban237_probe;
  // 238th cut: public-health / disease-control
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68).
  health238::Probe238 health238_probe;
  // 239th cut: education supervision /
  // teaching-research definition section probe,
  // filled by draw_ecology (section of that
  // panel, registry stays 68).
  education_admin239::Probe239 education_admin239_probe;
  // 240th cut: civil affairs / relief
  // definition section probe,
  // filled by draw_ecology (section of that
  // panel, registry stays 68).
  civil_affairs240::Probe240 civil_affairs240_probe;
  // 241st cut: human resources / employment
  // definition section probe,
  // filled by draw_ecology (section of that
  // panel, registry stays 68).
  human_resources241::Probe241 human_resources241_probe;
  // 242nd cut: medical insurance / settlement
  // definition section probe, filled by draw_ecology
  // (section of that panel, registry stays 68,
  // English copy only).
  medical_insurance242::Probe242 medical_insurance242_probe;
  // 243rd cut: housing construction / urban
  // construction definition section probe, filled by
  // draw_ecology (section of that panel, registry
  // stays 68, English copy only).
  housing_construction243::Probe243 housing_construction243_probe;
  // 244th cut: natural resources planning /
  // territorial planning definition section probe, filled by
  // draw_ecology (section of that panel, registry
  // stays 68, English copy only).
  natural_resources_planning244::Probe244 natural_resources_planning244_probe;
  // 245th cut: transport operations / transport
  // management definition section probe, filled by
  // draw_ecology (section of that panel, registry
  // stays 68, English copy only).
  transport_operations245::Probe245 transport_operations245_probe;
  // 246th cut: water affairs / hydrology
  // definition section probe, filled by
  // draw_ecology (section of that panel, registry
  // stays 68, English copy only).
  water246::Probe246 water246_probe;
  // 247th cut: agriculture rural affairs /
  // agricultural technology definition section
  // probe, filled by draw_ecology (section of
  // that panel, registry stays 68, English copy
  // only).
  agriculture_rural247::Probe247 agriculture_rural247_probe;
};

inline EcologyResult draw_ecology(
    const char* window_title, EcologyState* state,
    ecology65::EcologyPanel* panel) {
  EcologyResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels79NullRefused:ecology";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Ecology / Foliage");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu species, %zu zones; applied_to_scene=false, "
        "real ecology simulation NOT_VERIFIED)",
        panel->species.size(), panel->zones.size());
    result.validation_error = ecology65::validate_panel(*panel);
    result.applied_to_scene = panel->applied_to_scene;
    detail::error_line(result.validation_error);

    ImGui::TextUnformatted("Species");
    if (panel->species.empty())
      ImGui::TextDisabled(
          "No species in this panel (empty document; "
          "none is invented)");
    for (const ecology65::Species& species : panel->species) {
      ImGui::PushID(species.id.c_str());
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] density %.3g/ha (cap %.3g) spacing "
          "%.3g m height %.3g m season %s foliage %s",
          species.id.c_str(),
          ecology65::species_kind_name(species.kind),
          static_cast<double>(species.density_per_hectare),
          static_cast<double>(
              ecology65::density_cap_per_hectare(species)),
          static_cast<double>(species.min_spacing_m),
          static_cast<double>(species.mature_height_m),
          ecology65::season_name(species.season),
          ecology65::foliage_name(species.foliage));
      if (ImGui::Selectable(label,
                            state->selected_species ==
                                species.id))
        state->selected_species = species.id;
      ImGui::TextDisabled(
          "  growth %.3g m/yr lifespan %.3g yr (mature "
          "in %.3g yr), moisture %.2f..%.2f elevation "
          "%.3g..%.3g m temperature %.3g..%.3g C sunlight "
          "%.2f",
          static_cast<double>(species.growth_rate_m_per_year),
          static_cast<double>(species.lifespan_years),
          static_cast<double>(
              ecology65::years_to_mature(species)),
          static_cast<double>(species.moisture_min),
          static_cast<double>(species.moisture_max),
          static_cast<double>(species.elevation_min_m),
          static_cast<double>(species.elevation_max_m),
          static_cast<double>(species.temperature_min_c),
          static_cast<double>(species.temperature_max_c),
          static_cast<double>(species.sunlight_need));
      ++result.species_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    if (ImGui::SmallButton("Add Tree Species")) {
      ecology65::Species species;
      species.id = detail::unique_id(
          "species", &state->next_id,
          [&](const std::string& id) {
            return panel->find_species(id) != nullptr;
          });
      state->last_error =
          ecology65::add_species(panel, species);
      if (state->last_error.empty())
        state->selected_species = species.id;
    }
    const ecology65::Species* selected_species =
        panel->find_species(state->selected_species);
    if (selected_species != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Species")) {
        state->last_error = ecology65::remove_species(
            panel, state->selected_species);
        if (state->last_error.empty())
          state->selected_species.clear();
        selected_species =
            panel->find_species(state->selected_species);
      }
    }
    if (selected_species != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected species: %s [%s]",
                  selected_species->id.c_str(),
                  ecology65::species_kind_name(
                      selected_species->kind));
      ecology65::Species edit = *selected_species;
      bool edited = false;
      // Density/spacing bounded against the spacing cap
      // in both directions (no validation deadlock).
      edited |= detail::slider_float(
          "Density (/ha)", &edit.density_per_hectare, 0.1f,
          std::max(0.1f,
                   ecology65::density_cap_per_hectare(edit)),
          "%.3g");
      ImGui::SameLine();
      const float spacing_lo = std::sqrt(
          10000.0f /
          std::max(0.1f, edit.density_per_hectare));
      edited |= detail::slider_float(
          "Min spacing (m)", &edit.min_spacing_m, spacing_lo,
          100.0f, "%.3g");
      edited |= detail::slider_float(
          "Mature height (m)", &edit.mature_height_m, 0.1f,
          ecology65::height_cap_m(edit.kind), "%.3g");
      ImGui::SameLine();
      const float growth_lo =
          edit.mature_height_m /
          std::max(0.1f, edit.lifespan_years);
      edited |= detail::slider_float(
          "Growth (m/yr)", &edit.growth_rate_m_per_year,
          growth_lo, ecology65::kMaxGrowthRateMPerYear,
          "%.3g");
      edited |= detail::slider_float(
          "Lifespan (yr)", &edit.lifespan_years,
          std::max(0.1f, ecology65::years_to_mature(edit)),
          1000.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Sunlight need", &edit.sunlight_need, 0.0f, 1.0f,
          "%.2f");
      edited |= detail::slider_float(
          "Moisture min", &edit.moisture_min, 0.0f,
          edit.moisture_max, "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Moisture max", &edit.moisture_max, edit.moisture_min,
          1.0f, "%.2f");
      edited |= detail::slider_float(
          "Elevation min (m)", &edit.elevation_min_m,
          ecology65::kMinElevationM, edit.elevation_max_m,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Elevation max (m)", &edit.elevation_max_m,
          edit.elevation_min_m, ecology65::kMaxElevationM,
          "%.3g");
      if (edited)
        state->last_error =
            ecology65::update_species(panel, edit);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Distribution zones");
    if (panel->zones.empty())
      ImGui::TextDisabled(
          "No distribution zones in this panel (empty "
          "document; none is invented)");
    for (const ecology65::DistributionZone& zone :
         panel->zones) {
      ImGui::PushID(zone.id.c_str());
      const ecology65::ScatterPreview preview =
          ecology65::preview_scatter(
              *panel, zone.id,
              static_cast<std::uint64_t>(state->seed));
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s -> %s x %.3g..%.3g z %.3g..%.3g area %.3g "
          "m2 moisture %.2f season %s scale %.2f",
          zone.id.c_str(), zone.species_id.c_str(),
          static_cast<double>(zone.min_x_m),
          static_cast<double>(zone.max_x_m),
          static_cast<double>(zone.min_z_m),
          static_cast<double>(zone.max_z_m),
          ecology65::zone_area_m2(zone),
          static_cast<double>(zone.moisture),
          ecology65::season_name(zone.season),
          static_cast<double>(zone.density_scale));
      if (ImGui::Selectable(label,
                            state->selected_zone == zone.id))
        state->selected_zone = zone.id;
      if (!preview.ok()) {
        detail::error_line(preview.error);
      } else {
        ImGui::TextDisabled(
            "  scatter preview: %llu instances at %.3g/ha "
            "effective, checksum %016llx, "
            "applied_to_scene=false (preview only)",
            static_cast<unsigned long long>(
                preview.instance_count),
            static_cast<double>(
                preview.effective_density_per_hectare),
            static_cast<unsigned long long>(
                preview.position_checksum));
        result.preview_instances += preview.instance_count;
      }
      ++result.zones_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    detail::slider_int("Preview seed", &state->seed, 0, 100000);

    if (selected_species != nullptr &&
        ImGui::SmallButton("Add Zone For Selected Species")) {
      ecology65::DistributionZone zone;
      zone.id = detail::unique_id(
          "zone", &state->next_id, [&](const std::string& id) {
            return panel->find_zone(id) != nullptr;
          });
      zone.species_id = selected_species->id;
      // Author inside the species envelope so the new
      // zone validates as authored.
      zone.moisture = std::clamp(
          0.5f * (selected_species->moisture_min +
                  selected_species->moisture_max),
          selected_species->moisture_min,
          selected_species->moisture_max);
      zone.elevation_min_m = selected_species->elevation_min_m;
      zone.elevation_max_m = std::min(
          selected_species->elevation_max_m,
          selected_species->elevation_min_m + 100.0f);
      zone.season = selected_species->season;
      const float cap =
          ecology65::density_cap_per_hectare(*selected_species);
      zone.density_scale = std::clamp(
          cap / std::max(0.1f,
                         selected_species->density_per_hectare),
          0.01f, 1.0f);
      state->last_error = ecology65::add_zone(panel, zone);
      if (state->last_error.empty())
        state->selected_zone = zone.id;
    }
    const ecology65::DistributionZone* selected_zone =
        panel->find_zone(state->selected_zone);
    if (selected_zone != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Zone")) {
        state->last_error =
            ecology65::remove_zone(panel, state->selected_zone);
        if (state->last_error.empty())
          state->selected_zone.clear();
        selected_zone = panel->find_zone(state->selected_zone);
      }
    }
    if (selected_zone != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected zone: %s -> %s",
                  selected_zone->id.c_str(),
                  selected_zone->species_id.c_str());
      ecology65::DistributionZone edit = *selected_zone;
      bool edited = false;
      edited |= detail::slider_float(
          "Density scale", &edit.density_scale, 0.01f,
          ecology65::kMaxDensityScale, "%.2f");
      ImGui::SameLine();
      edited |= detail::slider_float("Zone moisture",
                                     &edit.moisture, 0.0f,
                                     1.0f, "%.2f");
      edited |= detail::slider_float(
          "Zone min X (m)", &edit.min_x_m, -1000.0f,
          edit.max_x_m - 0.1f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Zone max X (m)", &edit.max_x_m, edit.min_x_m + 0.1f,
          1000.0f, "%.3g");
      edited |= detail::slider_float(
          "Zone min Z (m)", &edit.min_z_m, -1000.0f,
          edit.max_z_m - 0.1f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Zone max Z (m)", &edit.max_z_m, edit.min_z_m + 0.1f,
          1000.0f, "%.3g");
      if (edited)
        state->last_error = ecology65::update_zone(panel, edit);
    }

    // Zone-rectangle map (authored rectangles only).
    if (!panel->zones.empty()) {
      float min_x = panel->zones.front().min_x_m;
      float max_x = panel->zones.front().max_x_m;
      float min_z = panel->zones.front().min_z_m;
      float max_z = panel->zones.front().max_z_m;
      for (const ecology65::DistributionZone& zone :
           panel->zones) {
        min_x = std::min(min_x, zone.min_x_m);
        max_x = std::max(max_x, zone.max_x_m);
        min_z = std::min(min_z, zone.min_z_m);
        max_z = std::max(max_z, zone.max_z_m);
      }
      const float span_x = std::max(1.0f, max_x - min_x);
      const float span_z = std::max(1.0f, max_z - min_z);
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 420.0f);
      const float height = 160.0f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      const ImU32 shades[] = {IM_COL32(90, 170, 90, 160),
                              IM_COL32(70, 160, 140, 160),
                              IM_COL32(140, 190, 80, 160),
                              IM_COL32(90, 140, 200, 160)};
      for (std::size_t i = 0; i < panel->zones.size(); ++i) {
        const ecology65::DistributionZone& zone =
            panel->zones[i];
        const ImVec2 lo(
            origin.x + (zone.min_x_m - min_x) / span_x * width,
            origin.y + (zone.min_z_m - min_z) / span_z * height);
        const ImVec2 hi(
            origin.x + (zone.max_x_m - min_x) / span_x * width,
            origin.y + (zone.max_z_m - min_z) / span_z * height);
        draw->AddRectFilled(lo, hi, shades[i % 4]);
        draw->AddRect(lo, hi,
                      zone.id == state->selected_zone
                          ? IM_COL32(255, 210, 90, 255)
                          : IM_COL32(200, 210, 200, 255));
        draw->AddText(ImVec2(lo.x + 4.0f, lo.y + 3.0f),
                      IM_COL32(20, 24, 20, 255), zone.id.c_str());
      }
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Zone map top-down (x %.3g..%.3g m, z %.3g..%.3g "
          "m; yellow = selected)",
          static_cast<double>(min_x),
          static_cast<double>(max_x),
          static_cast<double>(min_z),
          static_cast<double>(max_z));
    }
    if (ImGui::SmallButton("Apply To Scene"))
      state->last_error = ecology65::apply_to_scene(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    // 157th cut: enemy / encounter definition
    // section (enemy definitions, spawn points,
    // encounter waves, named diagnostics) inside
    // this Ecology / Foliage panel; not
    // registered, registry stays 68.
    const encounter157::SectionResult157
        encounter_section =
            encounter157::render_section157(
                &state->encounter157,
                &result.encounter157_probe);
    if (!encounter_section.error.empty() &&
        state->last_error.empty())
      state->last_error = encounter_section.error;
    if (encounter_section.error.empty() &&
        state->last_error.compare(0, 12, "Encounter157") ==
            0)
      state->last_error.clear();
    // 165th cut: biome definition section (biome
    // climate definitions, species table, named
    // diagnostics) inside this Ecology / Foliage
    // panel; not registered, registry stays 68.
    const ecology165::SectionResult165 ecology_section =
        ecology165::render_section165(
            &state->ecology165, &result.ecology165_probe);
    if (!ecology_section.error.empty() &&
        state->last_error.empty())
      state->last_error = ecology_section.error;
    if (ecology_section.error.empty() &&
        state->last_error.compare(0, 10, "Ecology165") == 0)
      state->last_error.clear();
    // 170th cut: agriculture / crop definition
    // section (farm definitions, plot table with
    // authored crop definitions, irrigation
    // channel table, named diagnostics) inside
    // this Ecology / Foliage panel; not
    // registered, registry stays 68.
    const agriculture170::SectionResult170
        agriculture_section =
            agriculture170::render_section170(
                &state->agriculture170,
                &result.agriculture170_probe);
    if (!agriculture_section.error.empty() &&
        state->last_error.empty())
      state->last_error = agriculture_section.error;
    if (agriculture_section.error.empty() &&
        state->last_error.compare(0, 14,
                                  "Agriculture170") == 0)
      state->last_error.clear();
    // 171st cut: fisheries / livestock definition
    // section (site definitions, pond / pen node
    // table with authored species definitions,
    // waterway / passage link table, named
    // diagnostics) inside this Ecology / Foliage
    // panel; not registered, registry stays 68.
    const fisheries171::SectionResult171
        fisheries_section =
            fisheries171::render_section171(
                &state->fisheries171,
                &result.fisheries171_probe);
    if (!fisheries_section.error.empty() &&
        state->last_error.empty())
      state->last_error = fisheries_section.error;
    if (fisheries_section.error.empty() &&
        state->last_error.compare(0, 12,
                                  "Fisheries171") == 0)
      state->last_error.clear();
    // 172nd cut: mining / resource-point definition
    // section (mine definitions, vein /
    // extraction-face node table with authored
    // mineral definitions, haulage-drift link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const mining172::SectionResult172 mining_section =
        mining172::render_section172(
            &state->mining172, &result.mining172_probe);
    if (!mining_section.error.empty() &&
        state->last_error.empty())
      state->last_error = mining_section.error;
    if (mining_section.error.empty() &&
        state->last_error.compare(0, 9, "Mining172") == 0)
      state->last_error.clear();
    // 173rd cut: logistics / warehouse definition
    // section (warehouse definitions, node table
    // with authored cargo definitions,
    // transport-line link table, named
    // diagnostics) inside this Ecology / Foliage
    // panel; not registered, registry stays 68.
    const logistics173::SectionResult173 logistics_section =
        logistics173::render_section173(
            &state->logistics173,
            &result.logistics173_probe);
    if (!logistics_section.error.empty() &&
        state->last_error.empty())
      state->last_error = logistics_section.error;
    if (logistics_section.error.empty() &&
        state->last_error.compare(0, 12,
                                  "Logistics173") == 0)
      state->last_error.clear();
    // 174th cut: port / shipping definition
    // section (port definitions, berth / node
    // table with authored cargo definitions,
    // shipping-route link table, named
    // diagnostics) inside this Ecology / Foliage
    // panel; not registered, registry stays 68.
    const port174::SectionResult174 port_section =
        port174::render_section174(
            &state->port174, &result.port174_probe);
    if (!port_section.error.empty() &&
        state->last_error.empty())
      state->last_error = port_section.error;
    if (port_section.error.empty() &&
        state->last_error.compare(0, 7, "Port174") == 0)
      state->last_error.clear();
    // 175th cut: railway / track definition
    // section (rail network definitions, station
    // / node table with authored freight
    // definitions, railway link table, named
    // diagnostics) inside this Ecology / Foliage
    // panel; not registered, registry stays 68.
    const rail175::SectionResult175 rail_section =
        rail175::render_section175(
            &state->rail175, &result.rail175_probe);
    if (!rail_section.error.empty() &&
        state->last_error.empty())
      state->last_error = rail_section.error;
    if (rail_section.error.empty() &&
        state->last_error.compare(0, 7, "Rail175") == 0)
      state->last_error.clear();
    // 176th cut: airport / aviation definition
    // section (airport network definitions, runway
    // / node table with authored cargo
    // definitions, air-route link table, named
    // diagnostics) inside this Ecology / Foliage
    // panel; not registered, registry stays 68.
    const airport176::SectionResult176 airport_section =
        airport176::render_section176(
            &state->airport176, &result.airport176_probe);
    if (!airport_section.error.empty() &&
        state->last_error.empty())
      state->last_error = airport_section.error;
    if (airport_section.error.empty() &&
        state->last_error.compare(0, 10, "Airport176") == 0)
      state->last_error.clear();
    // 177th cut: base station / communications
    // definition section (base-station network
    // definitions, antenna / node table with
    // authored traffic-class definitions, radio
    // link table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const basestation177::SectionResult177
        basestation_section =
            basestation177::render_section177(
                &state->basestation177,
                &result.basestation177_probe);
    if (!basestation_section.error.empty() &&
        state->last_error.empty())
      state->last_error = basestation_section.error;
    if (basestation_section.error.empty() &&
        state->last_error.compare(0, 14, "Basestation177") == 0)
      state->last_error.clear();
    // 178th cut: waterworks / supply-drainage
    // definition section (water facility
    // definitions, node table with authored
    // water-class definitions, pipe link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const waterworks178::SectionResult178
        waterworks_section =
            waterworks178::render_section178(
                &state->waterworks178,
                &result.waterworks178_probe);
    if (!waterworks_section.error.empty() &&
        state->last_error.empty())
      state->last_error = waterworks_section.error;
    if (waterworks_section.error.empty() &&
        state->last_error.compare(0, 14, "Waterworks178") == 0)
      state->last_error.clear();
    // 179th cut: fire / rescue definition
    // section (fire/rescue facility
    // definitions, node table with authored
    // supply-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const firerescue179::SectionResult179
        firerescue_section =
            firerescue179::render_section179(
                &state->firerescue179,
                &result.firerescue179_probe);
    if (!firerescue_section.error.empty() &&
        state->last_error.empty())
      state->last_error = firerescue_section.error;
    if (firerescue_section.error.empty() &&
        state->last_error.compare(0, 13, "Firerescue179") == 0)
      state->last_error.clear();
    // 180th cut: medical / hospital definition
    // section (hospital facility
    // definitions, node table with authored
    // care-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const hospital180::SectionResult180
        hospital_section =
            hospital180::render_section180(
                &state->hospital180,
                &result.hospital180_probe);
    if (!hospital_section.error.empty() &&
        state->last_error.empty())
      state->last_error = hospital_section.error;
    if (hospital_section.error.empty() &&
        state->last_error.compare(0, 11, "Hospital180") == 0)
      state->last_error.clear();
    // 181st cut: education / school definition
    // section (school facility
    // definitions, node table with authored
    // course-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const school181::SectionResult181
        school_section =
            school181::render_section181(
                &state->school181,
                &result.school181_probe);
    if (!school_section.error.empty() &&
        state->last_error.empty())
      state->last_error = school_section.error;
    if (school_section.error.empty() &&
        state->last_error.compare(0, 9, "School181") == 0)
      state->last_error.clear();
    // 182nd cut: law enforcement / police
    // definition section (police facility
    // definitions, node table with authored
    // case-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const police182::SectionResult182
        police_section =
            police182::render_section182(
                &state->police182,
                &result.police182_probe);
    if (!police_section.error.empty() &&
        state->last_error.empty())
      state->last_error = police_section.error;
    if (police_section.error.empty() &&
        state->last_error.compare(0, 9, "Police182") == 0)
      state->last_error.clear();
    // 183rd cut: tourism / scenic attractions
    // definition section (tourism facility
    // definitions, node table with authored
    // ticket-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const tourism183::SectionResult183
        tourism_section =
            tourism183::render_section183(
                &state->tourism183,
                &result.tourism183_probe);
    if (!tourism_section.error.empty() &&
        state->last_error.empty())
      state->last_error = tourism_section.error;
    if (tourism_section.error.empty() &&
        state->last_error.compare(0, 10, "Tourism183") == 0)
      state->last_error.clear();
    // 184th cut: stadium / sports venues
    // definition section (stadium facility
    // definitions, node table with authored
    // seat-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const stadium184::SectionResult184
        stadium_section =
            stadium184::render_section184(
                &state->stadium184,
                &result.stadium184_probe);
    if (!stadium_section.error.empty() &&
        state->last_error.empty())
      state->last_error = stadium_section.error;
    if (stadium_section.error.empty() &&
        state->last_error.compare(0, 10, "Stadium184") == 0)
      state->last_error.clear();
    // 185th cut: retail / shopping venues
    // definition section (retail facility
    // definitions, node table with authored
    // goods-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const retail185::SectionResult185
        retail_section =
            retail185::render_section185(
                &state->retail185,
                &result.retail185_probe);
    if (!retail_section.error.empty() &&
        state->last_error.empty())
      state->last_error = retail_section.error;
    if (retail_section.error.empty() &&
        state->last_error.compare(0, 9, "Retail185") == 0)
      state->last_error.clear();
    // 186th cut: food / dining venues
    // definition section (food facility
    // definitions, node table with authored
    // menu-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const food186::SectionResult186
        food_section =
            food186::render_section186(
                &state->food186,
                &result.food186_probe);
    if (!food_section.error.empty() &&
        state->last_error.empty())
      state->last_error = food_section.error;
    if (food_section.error.empty() &&
        state->last_error.compare(0, 7, "Food186") == 0)
      state->last_error.clear();
    // 187th cut: hotel / lodging venues
    // definition section (hotel facility
    // definitions, node table with authored
    // room-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const hotel187::SectionResult187
        hotel_section =
            hotel187::render_section187(
                &state->hotel187,
                &result.hotel187_probe);
    if (!hotel_section.error.empty() &&
        state->last_error.empty())
      state->last_error = hotel_section.error;
    if (hotel_section.error.empty() &&
        state->last_error.compare(0, 8, "Hotel187") == 0)
      state->last_error.clear();
    // 188th cut: office / workplace venues
    // definition section (office facility
    // definitions, node table with authored
    // workspace-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const office188::SectionResult188
        office_section =
            office188::render_section188(
                &state->office188,
                &result.office188_probe);
    if (!office_section.error.empty() &&
        state->last_error.empty())
      state->last_error = office_section.error;
    if (office_section.error.empty() &&
        state->last_error.compare(0, 9, "Office188") == 0)
      state->last_error.clear();
    // 189th cut: residential / community venues
    // definition section (residential facility
    // definitions, node table with authored
    // dwelling-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const residential189::SectionResult189
        residential_section =
            residential189::render_section189(
                &state->residential189,
                &result.residential189_probe);
    if (!residential_section.error.empty() &&
        state->last_error.empty())
      state->last_error = residential_section.error;
    if (residential_section.error.empty() &&
        state->last_error.compare(0, 14, "Residential189") == 0)
      state->last_error.clear();
    // 190th cut: factory / manufacturing venues
    // definition section (factory facility
    // definitions, node table with authored
    // workstation-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const factory190::SectionResult190
        factory_section =
            factory190::render_section190(
                &state->factory190,
                &result.factory190_probe);
    if (!factory_section.error.empty() &&
        state->last_error.empty())
      state->last_error = factory_section.error;
    if (factory_section.error.empty() &&
        state->last_error.compare(0, 10, "Factory190") == 0)
      state->last_error.clear();
    // 191st cut: powerplant / energy station
    // definition section (powerplant facility
    // definitions, node table with authored
    // generator-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const powerplant191::SectionResult191
        powerplant_section =
            powerplant191::render_section191(
                &state->powerplant191,
                &result.powerplant191_probe);
    if (!powerplant_section.error.empty() &&
        state->last_error.empty())
      state->last_error = powerplant_section.error;
    if (powerplant_section.error.empty() &&
        state->last_error.compare(0, 13, "Powerplant191") == 0)
      state->last_error.clear();
    // 192nd cut: recycling / waste sorting
    // definition section (recycling facility
    // definitions, node table with authored
    // waste-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const recycling192::SectionResult192
        recycling_section =
            recycling192::render_section192(
                &state->recycling192,
                &result.recycling192_probe);
    if (!recycling_section.error.empty() &&
        state->last_error.empty())
      state->last_error = recycling_section.error;
    if (recycling_section.error.empty() &&
        state->last_error.compare(0, 12, "Recycling192") == 0)
      state->last_error.clear();
    // 193rd cut: park / green space
    // definition section (park facility
    // definitions, node table with authored
    // green-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const park193::SectionResult193 park_section =
        park193::render_section193(
            &state->park193,
            &result.park193_probe);
    if (!park_section.error.empty() &&
        state->last_error.empty())
      state->last_error = park_section.error;
    if (park_section.error.empty() &&
        state->last_error.compare(0, 7, "Park193") == 0)
      state->last_error.clear();
    // 194th cut: cemetery / memorial
    // definition section (cemetery facility
    // definitions, node table with authored
    // plot-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const cemetery194::SectionResult194
        cemetery_section =
            cemetery194::render_section194(
                &state->cemetery194,
                &result.cemetery194_probe);
    if (!cemetery_section.error.empty() &&
        state->last_error.empty())
      state->last_error = cemetery_section.error;
    if (cemetery_section.error.empty() &&
        state->last_error.compare(0, 11, "Cemetery194") == 0)
      state->last_error.clear();
    // 195th cut: worship / prayer place
    // definition section (worship facility
    // definitions, node table with authored
    // seat-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const worship195::SectionResult195
        worship_section =
            worship195::render_section195(
                &state->worship195,
                &result.worship195_probe);
    if (!worship_section.error.empty() &&
        state->last_error.empty())
      state->last_error = worship_section.error;
    if (worship_section.error.empty() &&
        state->last_error.compare(0, 10, "Worship195") == 0)
      state->last_error.clear();
    // 196th cut: culture / theatre
    // definition section (theatre facility
    // definitions, node table with authored
    // seat-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const theatre196::SectionResult196
        theatre_section =
            theatre196::render_section196(
                &state->theatre196,
                &result.theatre196_probe);
    if (!theatre_section.error.empty() &&
        state->last_error.empty())
      state->last_error = theatre_section.error;
    if (theatre_section.error.empty() &&
        state->last_error.compare(0, 10, "Theatre196") == 0)
      state->last_error.clear();
    // 197th cut: library / archives
    // definition section (library facility
    // definitions, node table with authored
    // collection-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const library197::SectionResult197
        library_section =
            library197::render_section197(
                &state->library197,
                &result.library197_probe);
    if (!library_section.error.empty() &&
        state->last_error.empty())
      state->last_error = library_section.error;
    if (library_section.error.empty() &&
        state->last_error.compare(0, 10, "Library197") == 0)
      state->last_error.clear();
    // 198th cut: museum / exhibition
    // definition section (museum facility
    // definitions, node table with authored
    // exhibit-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const museum198::SectionResult198
        museum_section =
            museum198::render_section198(
                &state->museum198,
                &result.museum198_probe);
    if (!museum_section.error.empty() &&
        state->last_error.empty())
      state->last_error = museum_section.error;
    if (museum_section.error.empty() &&
        state->last_error.compare(0, 10, "Museum198") == 0)
      state->last_error.clear();
    // 199th cut: zoo / aquarium
    // definition section (zoo facility
    // definitions, node table with authored
    // animal-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const zoo199::SectionResult199
        zoo_section =
            zoo199::render_section199(
                &state->zoo199,
                &result.zoo199_probe);
    if (!zoo_section.error.empty() &&
        state->last_error.empty())
      state->last_error = zoo_section.error;
    if (zoo_section.error.empty() &&
        state->last_error.compare(0, 6, "Zoo199") == 0)
      state->last_error.clear();
    // 200th cut: amusement park / theme park
    // definition section (amusement facility
    // definitions, node table with authored
    // ride-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const amusement200::SectionResult200
        amusement_section =
            amusement200::render_section200(
                &state->amusement200,
                &result.amusement200_probe);
    if (!amusement_section.error.empty() &&
        state->last_error.empty())
      state->last_error = amusement_section.error;
    if (amusement_section.error.empty() &&
        state->last_error.compare(0, 12, "Amusement200") == 0)
      state->last_error.clear();
    // 201st cut: cinema / screening
    // definition section (cinema facility
    // definitions, node table with authored
    // seat-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const cinema201::SectionResult201
        cinema_section =
            cinema201::render_section201(
                &state->cinema201,
                &result.cinema201_probe);
    if (!cinema_section.error.empty() &&
        state->last_error.empty())
      state->last_error = cinema_section.error;
    if (cinema_section.error.empty() &&
        state->last_error.compare(0, 9, "Cinema201") == 0)
      state->last_error.clear();
    // 202nd cut: fitness / wellness
    // definition section (fitness facility
    // definitions, node table with authored
    // equipment-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const fitness202::SectionResult202
        fitness_section =
            fitness202::render_section202(
                &state->fitness202,
                &result.fitness202_probe);
    if (!fitness_section.error.empty() &&
        state->last_error.empty())
      state->last_error = fitness_section.error;
    if (fitness_section.error.empty() &&
        state->last_error.compare(0, 10, "Fitness202") == 0)
      state->last_error.clear();
    // 203rd cut: beauty / personal-care
    // definition section (beauty facility
    // definitions, node table with authored
    // station-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const beauty203::SectionResult203
        beauty_section =
            beauty203::render_section203(
                &state->beauty203,
                &result.beauty203_probe);
    if (!beauty_section.error.empty() &&
        state->last_error.empty())
      state->last_error = beauty_section.error;
    if (beauty_section.error.empty() &&
        state->last_error.compare(0, 9, "Beauty203") == 0)
      state->last_error.clear();
    // 204th cut: pet / veterinary-care
    // definition section (pet facility
    // definitions, node table with authored
    // kennel-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const pet204::SectionResult204
        pet_section =
            pet204::render_section204(
                &state->pet204,
                &result.pet204_probe);
    if (!pet_section.error.empty() &&
        state->last_error.empty())
      state->last_error = pet_section.error;
    if (pet_section.error.empty() &&
        state->last_error.compare(0, 6, "Pet204") == 0)
      state->last_error.clear();
    // 205th cut: auto-repair / 4S-service
    // definition section (auto-repair facility
    // definitions, node table with authored
    // bay-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const autorepair205::SectionResult205
        autorepair_section =
            autorepair205::render_section205(
                &state->autorepair205,
                &result.autorepair205_probe);
    if (!autorepair_section.error.empty() &&
        state->last_error.empty())
      state->last_error = autorepair_section.error;
    if (autorepair_section.error.empty() &&
        state->last_error.compare(0, 13, "Autorepair205") == 0)
      state->last_error.clear();
    // 206th cut: fuel-station / EV-charging
    // definition section (fuel-station facility
    // definitions, node table with authored
    // pump-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const fuelstation206::SectionResult206
        fuelstation_section =
            fuelstation206::render_section206(
                &state->fuelstation206,
                &result.fuelstation206_probe);
    if (!fuelstation_section.error.empty() &&
        state->last_error.empty())
      state->last_error = fuelstation_section.error;
    if (fuelstation_section.error.empty() &&
        state->last_error.compare(0, 14, "Fuelstation206") == 0)
      state->last_error.clear();
    // 207th cut: parking / garage
    // definition section (parking facility
    // definitions, node table with authored
    // space-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const parking207::SectionResult207
        parking_section =
            parking207::render_section207(
                &state->parking207,
                &result.parking207_probe);
    if (!parking_section.error.empty() &&
        state->last_error.empty())
      state->last_error = parking_section.error;
    if (parking_section.error.empty() &&
        state->last_error.compare(0, 10, "Parking207") == 0)
      state->last_error.clear();
    // 209th cut: bus / metro transit
    // definition section (transit facility
    // definitions, node table with authored
    // service-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const transit209::SectionResult209
        transit_section =
            transit209::render_section209(
                &state->transit209,
                &result.transit209_probe);
    if (!transit_section.error.empty() &&
        state->last_error.empty())
      state->last_error = transit_section.error;
    if (transit_section.error.empty() &&
        state->last_error.compare(0, 10, "Transit209") == 0)
      state->last_error.clear();
    // 210th cut: taxi / ride-hailing
    // definition section (taxi facility
    // definitions, node table with authored
    // ride-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const taxi210::SectionResult210
        taxi_section =
            taxi210::render_section210(
                &state->taxi210,
                &result.taxi210_probe);
    if (!taxi_section.error.empty() &&
        state->last_error.empty())
      state->last_error = taxi_section.error;
    if (taxi_section.error.empty() &&
        state->last_error.compare(0, 7, "Taxi210") == 0)
      state->last_error.clear();
    // 211th cut: courier / postal
    // definition section (courier facility
    // definitions, node table with authored
    // parcel-class definitions, route link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const courier211::SectionResult211
        courier_section =
            courier211::render_section211(
                &state->courier211,
                &result.courier211_probe);
    if (!courier_section.error.empty() &&
        state->last_error.empty())
      state->last_error = courier_section.error;
    if (courier_section.error.empty() &&
        state->last_error.compare(0, 10, "Courier211") == 0)
      state->last_error.clear();
    // 212th cut: bank / finance
    // definition section (bank facility
    // definitions, node table with authored
    // business-class definitions, service link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const bank212::SectionResult212
        bank_section =
            bank212::render_section212(
                &state->bank212,
                &result.bank212_probe);
    if (!bank_section.error.empty() &&
        state->last_error.empty())
      state->last_error = bank_section.error;
    if (bank_section.error.empty() &&
        state->last_error.compare(0, 7, "Bank212") == 0)
      state->last_error.clear();
    // 213th cut: civic / municipal
    // definition section (civic facility
    // definitions, node table with authored
    // matter-class definitions, service link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const civic213::SectionResult213
        civic_section =
            civic213::render_section213(
                &state->civic213,
                &result.civic213_probe);
    if (!civic_section.error.empty() &&
        state->last_error.empty())
      state->last_error = civic_section.error;
    if (civic_section.error.empty() &&
        state->last_error.compare(0, 8, "Civic213") == 0)
      state->last_error.clear();
    // 214th cut: court / judicial
    // definition section (court facility
    // definitions, node table with authored
    // case-class definitions, case link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const court214::SectionResult214
        court_section =
            court214::render_section214(
                &state->court214,
                &result.court214_probe);
    if (!court_section.error.empty() &&
        state->last_error.empty())
      state->last_error = court_section.error;
    if (court_section.error.empty() &&
        state->last_error.compare(0, 8, "Court214") == 0)
      state->last_error.clear();
    // 216th cut: prison / correctional
    // definition section (prison facility
    // definitions, node table with authored
    // custody-class definitions, custody link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const prison216::SectionResult216
        prison_section =
            prison216::render_section216(
                &state->prison216,
                &result.prison216_probe);
    if (!prison_section.error.empty() &&
        state->last_error.empty())
      state->last_error = prison_section.error;
    if (prison_section.error.empty() &&
        state->last_error.compare(0, 9, "Prison216") == 0)
      state->last_error.clear();
    // 217th cut: insurance / social-security
    // definition section (insurance facility
    // definitions, node table with authored
    // cover-class definitions, policy/claim link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const insurance217::SectionResult217
        insurance_section =
            insurance217::render_section217(
                &state->insurance217,
                &result.insurance217_probe);
    if (!insurance_section.error.empty() &&
        state->last_error.empty())
      state->last_error = insurance_section.error;
    if (insurance_section.error.empty() &&
        state->last_error.compare(0, 12, "Insurance217") == 0)
      state->last_error.clear();
    // 218th cut: telecom / carrier
    // definition section (telecom facility
    // definitions, node table with authored
    // plan-class definitions, service/repair link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const telecom218::SectionResult218
        telecom_section =
            telecom218::render_section218(
                &state->telecom218,
                &result.telecom218_probe);
    if (!telecom_section.error.empty() &&
        state->last_error.empty())
      state->last_error = telecom_section.error;
    if (telecom_section.error.empty() &&
        state->last_error.compare(0, 10, "Telecom218") == 0)
      state->last_error.clear();
    // 219th cut: media / broadcast
    // definition section (media facility
    // definitions, node table with authored
    // program-category definitions, broadcast/production link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const media219::SectionResult219
        media_section =
            media219::render_section219(
                &state->media219,
                &result.media219_probe);
    if (!media_section.error.empty() &&
        state->last_error.empty())
      state->last_error = media_section.error;
    if (media_section.error.empty() &&
        state->last_error.compare(0, 8, "Media219") == 0)
      state->last_error.clear();
    // 220th cut: internet / datacenter
    // definition section (datacenter facility
    // definitions, node table with authored
    // compute-category definitions, data/fabric link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const datacenter220::SectionResult220
        datacenter_section =
            datacenter220::render_section220(
                &state->datacenter220,
                &result.datacenter220_probe);
    if (!datacenter_section.error.empty() &&
        state->last_error.empty())
      state->last_error = datacenter_section.error;
    if (datacenter_section.error.empty() &&
        state->last_error.compare(0, 13, "Datacenter220") == 0)
      state->last_error.clear();
    // 221st cut: ecommerce / warehouse-distribution
    // definition section (ecommerce warehouse facility
    // definitions, node table with authored
    // order-category definitions, parcel/conveyor link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const ecommerce221::SectionResult221
        ecommerce_section =
            ecommerce221::render_section221(
                &state->ecommerce221,
                &result.ecommerce221_probe);
    if (!ecommerce_section.error.empty() &&
        state->last_error.empty())
      state->last_error = ecommerce_section.error;
    if (ecommerce_section.error.empty() &&
        state->last_error.compare(0, 12, "Ecommerce221") == 0)
      state->last_error.clear();
    // 222nd cut: freight / cargo-transfer
    // definition section (freight yard facility
    // definitions, node table with authored
    // waybill-category definitions, freight/shunt link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const freight222::SectionResult222
        freight_section =
            freight222::render_section222(
                &state->freight222,
                &result.freight222_probe);
    if (!freight_section.error.empty() &&
        state->last_error.empty())
      state->last_error = freight_section.error;
    if (freight_section.error.empty() &&
        state->last_error.compare(0, 10, "Freight222") == 0)
      state->last_error.clear();
    // 223rd cut: coldchain / fresh-goods
    // definition section (coldchain facility
    // definitions, node table with authored
    // fresh-category definitions, coldchain/transfer link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const coldchain223::SectionResult223
        coldchain_section =
            coldchain223::render_section223(
                &state->coldchain223,
                &result.coldchain223_probe);
    if (!coldchain_section.error.empty() &&
        state->last_error.empty())
      state->last_error = coldchain_section.error;
    if (coldchain_section.error.empty() &&
        state->last_error.compare(0, 12, "Coldchain223") == 0)
      state->last_error.clear();
    // 224th cut: customs / port
    // definition section (customs facility
    // definitions, node table with authored
    // declaration-category definitions, customs/inspection link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const customs224::SectionResult224
        customs_section =
            customs224::render_section224(
                &state->customs224,
                &result.customs224_probe);
    if (!customs_section.error.empty() &&
        state->last_error.empty())
      state->last_error = customs_section.error;
    if (customs_section.error.empty() &&
        state->last_error.compare(0, 10, "Customs224") == 0)
      state->last_error.clear();
    // 225th cut: quality / testing
    // definition section (quality facility
    // definitions, node table with authored
    // sample-category definitions, quality/testing link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const quality225::SectionResult225
        quality_section =
            quality225::render_section225(
                &state->quality225,
                &result.quality225_probe);
    if (!quality_section.error.empty() &&
        state->last_error.empty())
      state->last_error = quality_section.error;
    if (quality_section.error.empty() &&
        state->last_error.compare(0, 10, "Quality225") == 0)
      state->last_error.clear();
    // 226th cut: meteorology / monitoring
    // definition section (meteorology facility
    // definitions, node table with authored
    // observation-category definitions, meteorology/monitoring link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const meteorology226::SectionResult226
        meteorology_section =
            meteorology226::render_section226(
                &state->meteorology226,
                &result.meteorology226_probe);
    if (!meteorology_section.error.empty() &&
        state->last_error.empty())
      state->last_error = meteorology_section.error;
    if (meteorology_section.error.empty() &&
        state->last_error.compare(0, 14, "Meteorology226") == 0)
      state->last_error.clear();
    // 227th cut: seismic / geological
    // definition section (seismic/geological facility
    // definitions, node table with authored
    // monitoring-category definitions, seismic/geological link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const seismic227::SectionResult227
        seismic_section =
            seismic227::render_section227(
                &state->seismic227,
                &result.seismic227_probe);
    if (!seismic_section.error.empty() &&
        state->last_error.empty())
      state->last_error = seismic_section.error;
    if (seismic_section.error.empty() &&
        state->last_error.compare(0, 10, "Seismic227") == 0)
      state->last_error.clear();
    // 228th cut: hydrology / flood-control
    // definition section (hydrology/flood-control facility
    // definitions, node table with authored
    // hydrology-category definitions, hydrology/flood-control link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const hydrology228::SectionResult228
        hydrology_section =
            hydrology228::render_section228(
                &state->hydrology228,
                &result.hydrology228_probe);
    if (!hydrology_section.error.empty() &&
        state->last_error.empty())
      state->last_error = hydrology_section.error;
    if (hydrology_section.error.empty() &&
        state->last_error.compare(0, 12, "Hydrology228") == 0)
      state->last_error.clear();
    // 229th cut: forestry / forest-fire
    // definition section (forestry/forest-fire facility
    // definitions, node table with authored
    // forestry-category definitions, forestry/forest-fire link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const forestry229::SectionResult229
        forestry_section =
            forestry229::render_section229(
                &state->forestry229,
                &result.forestry229_probe);
    if (!forestry_section.error.empty() &&
        state->last_error.empty())
      state->last_error = forestry_section.error;
    if (forestry_section.error.empty() &&
        state->last_error.compare(0, 11, "Forestry229") == 0)
      state->last_error.clear();
    // 230th cut: ocean / fishery-administration
    // definition section (ocean/fishery-administration facility
    // definitions, node table with authored
    // sea-category definitions, ocean/fishery-administration link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const ocean230::SectionResult230
        ocean_section =
            ocean230::render_section230(
                &state->ocean230,
                &result.ocean230_probe);
    if (!ocean_section.error.empty() &&
        state->last_error.empty())
      state->last_error = ocean_section.error;
    if (ocean_section.error.empty() &&
        state->last_error.compare(0, 8, "Ocean230") == 0)
      state->last_error.clear();
    // 231st cut: natural-resource / mining-administration
    // definition section (natural-resource/mining-administration facility
    // definitions, node table with authored
    // mineral-category definitions, natural-resource/mining-administration link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const miningadmin231::SectionResult231
        miningadmin_section =
            miningadmin231::render_section231(
                &state->miningadmin231,
                &result.miningadmin231_probe);
    if (!miningadmin_section.error.empty() &&
        state->last_error.empty())
      state->last_error = miningadmin_section.error;
    if (miningadmin_section.error.empty() &&
        state->last_error.compare(0, 14, "MiningAdmin231") == 0)
      state->last_error.clear();
    // 232nd cut: eco-inspection / emission-supervision
    // definition section (eco-inspection/emission-supervision facility
    // definitions, node table with authored
    // emission-category definitions, eco-inspection/emission-supervision link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const ecoadmin232::SectionResult232
        ecoadmin_section =
            ecoadmin232::render_section232(
                &state->ecoadmin232,
                &result.ecoadmin232_probe);
    if (!ecoadmin_section.error.empty() &&
        state->last_error.empty())
      state->last_error = ecoadmin_section.error;
    if (ecoadmin_section.error.empty() &&
        state->last_error.compare(0, 11, "EcoAdmin232") == 0)
      state->last_error.clear();
    // 233rd cut: emergency-management / rescue
    // definition section (emergency-management/rescue facility
    // definitions, node table with authored
    // rescue-category definitions, emergency-management/rescue link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const emergency233::SectionResult233
        emergency_section =
            emergency233::render_section233(
                &state->emergency233,
                &result.emergency233_probe);
    if (!emergency_section.error.empty() &&
        state->last_error.empty())
      state->last_error = emergency_section.error;
    if (emergency_section.error.empty() &&
        state->last_error.compare(0, 12, "Emergency233") == 0)
      state->last_error.clear();
    // 234th cut: workplace-safety / safety-supervision
    // definition section (workplace-safety/safety-supervision facility
    // definitions, node table with authored
    // hazard-category definitions, workplace-safety/safety-supervision link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const safety234::SectionResult234
        safety_section =
            safety234::render_section234(
                &state->safety234,
                &result.safety234_probe);
    if (!safety_section.error.empty() &&
        state->last_error.empty())
      state->last_error = safety_section.error;
    if (safety_section.error.empty() &&
        state->last_error.compare(0, 9, "Safety234") == 0)
      state->last_error.clear();
    // 235th cut: market-regulation / market-supervision
    // definition section (market-regulation/market-supervision facility
    // definitions, node table with authored
    // license-category definitions, market-regulation/market-supervision link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const market235::SectionResult235
        market_section =
            market235::render_section235(
                &state->market235,
                &result.market235_probe);
    if (!market_section.error.empty() &&
        state->last_error.empty())
      state->last_error = market_section.error;
    if (market_section.error.empty() &&
        state->last_error.compare(0, 9, "Market235") == 0)
      state->last_error.clear();
    // 236th cut: traffic-enforcement / traffic-police
    // definition section (traffic-enforcement/traffic-police facility
    // definitions, node table with authored
    // violation-category definitions, traffic-enforcement/traffic-police link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const traffic236::SectionResult236
        traffic_section =
            traffic236::render_section236(
                &state->traffic236,
                &result.traffic236_probe);
    if (!traffic_section.error.empty() &&
        state->last_error.empty())
      state->last_error = traffic_section.error;
    if (traffic_section.error.empty() &&
        state->last_error.compare(0, 10, "Traffic236") == 0)
      state->last_error.clear();
    // 237th cut: urban-enforcement / city-appearance
    // definition section (urban-enforcement/city-appearance facility
    // definitions, node table with authored
    // case-category definitions, urban-enforcement/city-appearance link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const urban237::SectionResult237
        urban_section =
            urban237::render_section237(
                &state->urban237,
                &result.urban237_probe);
    if (!urban_section.error.empty() &&
        state->last_error.empty())
      state->last_error = urban_section.error;
    if (urban_section.error.empty() &&
        state->last_error.compare(0, 8, "Urban237") == 0)
      state->last_error.clear();
    // 238th cut: public-health / disease-control
    // definition section (public-health/disease-control facility
    // definitions, node table with authored
    // case-category definitions, public-health/disease-control link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const health238::SectionResult238
        health_section =
            health238::render_section238(
                &state->health238,
                &result.health238_probe);
    if (!health_section.error.empty() &&
        state->last_error.empty())
      state->last_error = health_section.error;
    if (health_section.error.empty() &&
        state->last_error.compare(0, 9, "Health238") == 0)
      state->last_error.clear();
    // 239th cut: education supervision /
    // teaching-research definition section
    // (education-supervision/teaching-research
    // facility definitions, node table with
    // authored supervision-category definitions,
    // education-supervision/teaching-research link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const education_admin239::SectionResult239
        education_admin_section =
            education_admin239::render_section239(
                &state->education_admin239,
                &result.education_admin239_probe);
    if (!education_admin_section.error.empty() &&
        state->last_error.empty())
      state->last_error = education_admin_section.error;
    if (education_admin_section.error.empty() &&
        state->last_error.compare(0, 17,
                                  "EducationAdmin239") == 0)
      state->last_error.clear();
    // 240th cut: civil affairs / relief
    // definition section
    // (civil-affairs/relief
    // facility definitions, node table with
    // authored relief-category definitions,
    // civil-affairs/relief link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const civil_affairs240::SectionResult240
        civil_affairs_section =
            civil_affairs240::render_section240(
                &state->civil_affairs240,
                &result.civil_affairs240_probe);
    if (!civil_affairs_section.error.empty() &&
        state->last_error.empty())
      state->last_error = civil_affairs_section.error;
    if (civil_affairs_section.error.empty() &&
        state->last_error.compare(0, 15,
                                  "CivilAffairs240") == 0)
      state->last_error.clear();
    // 241st cut: human resources / employment
    // definition section
    // (human-resources/employment
    // facility definitions, node table with
    // authored employment-category definitions,
    // human-resources/employment link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const human_resources241::SectionResult241
        human_resources_section =
            human_resources241::render_section241(
                &state->human_resources241,
                &result.human_resources241_probe);
    if (!human_resources_section.error.empty() &&
        state->last_error.empty())
      state->last_error = human_resources_section.error;
    if (human_resources_section.error.empty() &&
        state->last_error.compare(0, 17,
                                  "HumanResources241") == 0)
      state->last_error.clear();
    // 242nd cut: medical insurance / settlement
    // definition section
    // (medical-insurance/settlement
    // facility definitions, node table with
    // authored insurance-category definitions,
    // medical-insurance/settlement link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const medical_insurance242::SectionResult242
        medical_insurance_section =
            medical_insurance242::render_section242(
                &state->medical_insurance242,
                &result.medical_insurance242_probe);
    if (!medical_insurance_section.error.empty() &&
        state->last_error.empty())
      state->last_error = medical_insurance_section.error;
    if (medical_insurance_section.error.empty() &&
        state->last_error.compare(0, 19,
                                  "MedicalInsurance242") == 0)
      state->last_error.clear();
    // 243rd cut: housing construction / urban
    // construction definition section
    // (housing-construction/urban-construction
    // facility definitions, node table with
    // authored construction-category definitions,
    // housing-construction/urban-construction link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const housing_construction243::SectionResult243
        housing_construction_section =
            housing_construction243::render_section243(
                &state->housing_construction243,
                &result.housing_construction243_probe);
    if (!housing_construction_section.error.empty() &&
        state->last_error.empty())
      state->last_error = housing_construction_section.error;
    if (housing_construction_section.error.empty() &&
        state->last_error.compare(0, 22,
                                  "HousingConstruction243") == 0)
      state->last_error.clear();
    // 244th cut: natural resources planning /
    // territorial planning definition section
    // (natural-resources-planning/territorial-planning
    // facility definitions, node table with
    // authored planning-category definitions,
    // natural-resources-planning/territorial-planning link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const natural_resources_planning244::SectionResult244
        natural_resources_planning_section =
            natural_resources_planning244::render_section244(
                &state->natural_resources_planning244,
                &result.natural_resources_planning244_probe);
    if (!natural_resources_planning_section.error.empty() &&
        state->last_error.empty())
      state->last_error = natural_resources_planning_section.error;
    if (natural_resources_planning_section.error.empty() &&
        state->last_error.compare(0, 27,
                                  "NaturalResourcesPlanning244") == 0)
      state->last_error.clear();
    // 245th cut: transport operations / transport
    // management definition section
    // (transport-operations/transport-management
    // facility definitions, node table with
    // authored transport-category definitions,
    // transport-operations/transport-management link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const transport_operations245::SectionResult245
        transport_operations_section =
            transport_operations245::render_section245(
                &state->transport_operations245,
                &result.transport_operations245_probe);
    if (!transport_operations_section.error.empty() &&
        state->last_error.empty())
      state->last_error = transport_operations_section.error;
    if (transport_operations_section.error.empty() &&
        state->last_error.compare(0, 22,
                                  "TransportOperations245") == 0)
      state->last_error.clear();
    // 246th cut: water affairs / hydrology
    // definition section
    // (water-affairs/hydrology
    // facility definitions, node table with
    // authored water-category definitions,
    // water-affairs/hydrology link
    // table, named diagnostics) inside this
    // Ecology / Foliage panel; not registered,
    // registry stays 68.
    const water246::SectionResult246
        water_section =
            water246::render_section246(
                &state->water246,
                &result.water246_probe);
    if (!water_section.error.empty() &&
        state->last_error.empty())
      state->last_error = water_section.error;
    if (water_section.error.empty() &&
        state->last_error.compare(0, 8,
                                  "Water246") == 0)
      state->last_error.clear();
    // 247th cut: agriculture rural affairs /
    // agricultural technology definition section
    // (agriculture-rural/agritech facility
    // definitions, node table with authored
    // agriculture-category definitions,
    // agriculture-rural/agritech link table,
    // named diagnostics) inside this Ecology /
    // Foliage panel; not registered, registry
    // stays 68.
    const agriculture_rural247::SectionResult247
        agriculture_rural_section =
            agriculture_rural247::render_section247(
                &state->agriculture_rural247,
                &result.agriculture_rural247_probe);
    if (!agriculture_rural_section.error.empty() &&
        state->last_error.empty())
      state->last_error = agriculture_rural_section.error;
    if (agriculture_rural_section.error.empty() &&
        state->last_error.compare(0, 19,
                                  "AgricultureRural247") == 0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        ecology65::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Building (building) ---------------------------
struct BuildingState {
  std::string selected_id;  // empty = none
  int next_id = 1;
  std::string last_error;
  // 164th cut: building definition section state
  // (building definitions, part table, structural
  // integrity data layer), drawn below the
  // building65 component rows / selected component
  // editor / report / footprint map. No new panel
  // exists in the registry.
  building164::State164 building164 =
      building164::make_default_state164();
  // 168th cut: power / resource network section
  // state (grid definitions, bus table with
  // generation / load / storage dispatch, line
  // table, connectivity data layer), drawn below
  // the building164 section. No new panel exists
  // in the registry.
  power168::State168 power168 =
      power168::make_default_state168();
};

struct BuildingResult {
  DrawResult draw;  // rows_shown = components drawn
  std::size_t components_shown = 0;
  std::size_t foundations_shown = 0;
  std::size_t bill_entries_shown = 0;
  bool built = false;  // nothing is placed here
  std::string validation_error;
  // 164th cut: building definition section probe,
  // filled by draw_building (section of that
  // panel, registry stays 68).
  building164::Probe164 building164_probe;
  // 168th cut: power / resource network section
  // probe, filled by draw_building (section of
  // that panel, registry stays 68).
  power168::Probe168 power168_probe;
};

inline BuildingResult draw_building(
    const char* window_title, BuildingState* state,
    building65::BuildingPanel* panel) {
  BuildingResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels79NullRefused:building";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Building");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu components, snap grid %.3g m; built=false, "
        "real building placement NOT_VERIFIED)",
        panel->components.size(),
        static_cast<double>(panel->snap_grid_m));
    result.validation_error =
        building65::validate_panel(*panel);
    result.built = panel->built;
    detail::error_line(result.validation_error);

    {
      float snap = panel->snap_grid_m;
      if (detail::slider_float("Snap grid (m)", &snap,
                               building65::kMinSnapGridM,
                               building65::kMaxSnapGridM,
                               "%.3g"))
        state->last_error =
            building65::set_snap_grid(panel, snap);
    }

    if (panel->components.empty())
      ImGui::TextDisabled(
          "No components in this panel (empty document; "
          "add a foundation below, none is invented)");
    for (const building65::Component& component :
         panel->components) {
      ImGui::PushID(component.id.c_str());
      float world_x = 0.0f, world_y = 0.0f, world_z = 0.0f;
      building65::world_position_m(*panel, component, &world_x,
                                   &world_y, &world_z);
      char label[384];
      std::snprintf(
          label, sizeof(label),
          "%s [%s/%s] cell (%d, %d, %d) size %dx%dx%d "
          "rot %d support %s",
          component.id.c_str(),
          building65::component_kind_name(component.kind),
          building65::material_name(component.material),
          component.cell_x, component.cell_y, component.cell_z,
          component.size_x, component.size_y, component.size_z,
          component.rotation_deg,
          component.support_id.empty()
              ? "(ground)"
              : component.support_id.c_str());
      if (ImGui::Selectable(label,
                            state->selected_id == component.id))
        state->selected_id = component.id;
      ImGui::TextDisabled(
          "  footprint %dx%d cells, volume %lld cells, "
          "top cell %d, world (%.3g, %.3g, %.3g) m",
          building65::footprint_x(component),
          building65::footprint_z(component),
          static_cast<long long>(
              building65::volume_cells(component)),
          building65::top_cell(component),
          static_cast<double>(world_x),
          static_cast<double>(world_y),
          static_cast<double>(world_z));
      if (component.kind ==
          building65::ComponentKind::Foundation)
        ++result.foundations_shown;
      ++result.components_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    // Add searches free cells through the transactional
    // API itself: a refused candidate (overlap etc.)
    // leaves the panel untouched, so probing is safe
    // and the last refusal stays named if none fits.
    if (ImGui::SmallButton("Add Foundation")) {
      building65::Component component;
      component.id = detail::unique_id(
          "foundation", &state->next_id,
          [&](const std::string& id) {
            return panel->find_component(id) != nullptr;
          });
      component.kind = building65::ComponentKind::Foundation;
      component.material = building65::Material::Stone;
      component.size_x = 4;
      component.size_y = 1;
      component.size_z = 4;
      std::string error;
      for (int slot = 0; slot < 16; ++slot) {
        component.cell_x = slot * 5;
        component.cell_z = 0;
        error = building65::add_component(panel, component);
        if (error.empty()) break;
      }
      state->last_error = error;
      if (error.empty()) state->selected_id = component.id;
    }
    const building65::Component* selected =
        panel->find_component(state->selected_id);
    if (selected != nullptr &&
        selected->kind ==
            building65::ComponentKind::Foundation) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Add Wall On Selected")) {
        building65::Component component;
        component.id = detail::unique_id(
            "wall", &state->next_id,
            [&](const std::string& id) {
              return panel->find_component(id) != nullptr;
            });
        component.kind = building65::ComponentKind::Wall;
        component.material = building65::Material::Wood;
        component.size_x = std::max(1, selected->size_x);
        component.size_y = 3;
        component.size_z = 1;
        component.cell_y = building65::top_cell(*selected);
        component.support_id = selected->id;
        std::string error;
        for (int dz = 0; dz < selected->size_z; ++dz) {
          component.cell_x = selected->cell_x;
          component.cell_z = selected->cell_z + dz;
          error = building65::add_component(panel, component);
          if (error.empty()) break;
        }
        state->last_error = error;
        if (error.empty()) state->selected_id = component.id;
        selected = panel->find_component(state->selected_id);
      }
    }
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Selected")) {
        state->last_error = building65::remove_component(
            panel, state->selected_id);
        if (state->last_error.empty())
          state->selected_id.clear();
        selected = panel->find_component(state->selected_id);
      }
    }

    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected: %s [%s/%s]", selected->id.c_str(),
                  building65::component_kind_name(
                      selected->kind),
                  building65::material_name(selected->material));
      building65::Component edit = *selected;
      bool edited = false;
      int material = static_cast<int>(edit.material);
      const char* materials[] = {"wood",  "stone", "brick",
                                 "concrete", "steel", "glass",
                                 "thatch"};
      ImGui::SetNextItemWidth(150.0f);
      if (ImGui::Combo("Material", &material, materials, 7)) {
        edit.material =
            static_cast<building65::Material>(material);
        edited = true;
      }
      ImGui::SameLine();
      int rotation_index = edit.rotation_deg / 90;
      const char* rotations[] = {"0", "90", "180", "270"};
      ImGui::SetNextItemWidth(110.0f);
      if (ImGui::Combo("Rotation (deg)", &rotation_index,
                       rotations, 4)) {
        edit.rotation_deg = rotation_index * 90;
        edited = true;
      }
      int cell_x = edit.cell_x;
      if (detail::slider_int("Cell X", &cell_x, -64, 64)) {
        edit.cell_x = cell_x;
        edited = true;
      }
      ImGui::SameLine();
      int cell_z = edit.cell_z;
      if (detail::slider_int("Cell Z", &cell_z, -64, 64)) {
        edit.cell_z = cell_z;
        edited = true;
      }
      int size_x = edit.size_x;
      if (detail::slider_int("Size X (cells)", &size_x, 1,
                             16)) {
        edit.size_x = size_x;
        edited = true;
      }
      ImGui::SameLine();
      int size_y = edit.size_y;
      if (detail::slider_int("Size Y (cells)", &size_y, 1,
                             16)) {
        edit.size_y = size_y;
        edited = true;
      }
      int size_z = edit.size_z;
      if (detail::slider_int("Size Z (cells)", &size_z, 1,
                             16)) {
        edit.size_z = size_z;
        edited = true;
      }
      ImGui::SameLine();
      ImGui::TextDisabled(
          "cell Y %d (support %s; height moves only with "
          "its support)",
          edit.cell_y,
          edit.support_id.empty() ? "ground"
                                  : edit.support_id.c_str());
      if (edited)
        state->last_error =
            building65::update_component(panel, edit);
    }

    // Report: foundations, height, slenderness, bill.
    const building65::BuildingReport report =
        building65::report_building(*panel);
    if (!report.ok()) {
      detail::error_line(report.error);
    } else if (!panel->components.empty()) {
      ImGui::TextDisabled(
          "Report: %zu foundations (footprint %lld cells), "
          "height %.3g m (top cell %d), slenderness %.2f%s; "
          "built=false (arithmetic only)",
          report.foundation_count,
          static_cast<long long>(
              report.foundation_footprint_cells),
          report.height_m, report.max_top_cell,
          static_cast<double>(report.slenderness),
          report.slenderness_warning ? " slenderness-warning"
                                     : "");
      for (const building65::MaterialBillEntry& entry :
           report.material_bill) {
        ImGui::TextDisabled(
            "  bill %s: %zu components, %lld cells, %.3g m3",
            building65::material_name(entry.material),
            entry.component_count,
            static_cast<long long>(entry.volume_cells),
            entry.volume_m3);
        ++result.bill_entries_shown;
      }
    }

    // Top-down footprint map (authored cells only).
    if (!panel->components.empty()) {
      std::int32_t min_x = panel->components.front().cell_x;
      std::int32_t max_x = min_x;
      std::int32_t min_z = panel->components.front().cell_z;
      std::int32_t max_z = min_z;
      for (const building65::Component& component :
           panel->components) {
        min_x = std::min(min_x, component.cell_x);
        max_x = std::max(
            max_x, component.cell_x +
                       building65::footprint_x(component));
        min_z = std::min(min_z, component.cell_z);
        max_z = std::max(
            max_z, component.cell_z +
                       building65::footprint_z(component));
      }
      const float span_x =
          static_cast<float>(std::max(1, max_x - min_x));
      const float span_z =
          static_cast<float>(std::max(1, max_z - min_z));
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 420.0f);
      const float height = 180.0f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      for (const building65::Component& component :
           panel->components) {
        const ImVec2 lo(
            origin.x + static_cast<float>(component.cell_x -
                                          min_x) /
                           span_x * width,
            origin.y + static_cast<float>(component.cell_z -
                                          min_z) /
                           span_z * height);
        const ImVec2 hi(
            origin.x + static_cast<float>(
                           component.cell_x +
                           building65::footprint_x(component) -
                           min_x) /
                           span_x * width,
            origin.y + static_cast<float>(
                           component.cell_z +
                           building65::footprint_z(component) -
                           min_z) /
                           span_z * height);
        const ImU32 fill =
            component.kind ==
                    building65::ComponentKind::Foundation
                ? IM_COL32(110, 115, 125, 200)
                : component.kind ==
                          building65::ComponentKind::Roof
                      ? IM_COL32(180, 90, 70, 200)
                      : IM_COL32(170, 135, 90, 200);
        draw->AddRectFilled(lo, hi, fill);
        draw->AddRect(lo, hi,
                      component.id == state->selected_id
                          ? IM_COL32(255, 210, 90, 255)
                          : IM_COL32(220, 225, 235, 255));
        draw->AddText(ImVec2(lo.x + 3.0f, lo.y + 2.0f),
                      IM_COL32(20, 22, 28, 255),
                      component.id.c_str());
      }
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Footprint map top-down (cells x %d..%d, z "
          "%d..%d; yellow = selected)",
          min_x, max_x, min_z, max_z);
    }
    // 164th cut: building definition section
    // (building definitions, part table, structural
    // integrity, named diagnostics) inside this
    // Building panel below the building65 component
    // rows / selected component editor / report /
    // footprint map; not registered, registry
    // stays 68.
    const building164::SectionResult164 building_section =
        building164::render_section164(
            &state->building164,
            &result.building164_probe);
    if (!building_section.error.empty() &&
        state->last_error.empty())
      state->last_error = building_section.error;
    if (building_section.error.empty() &&
        state->last_error.compare(0, 11, "Building164") == 0)
      state->last_error.clear();
    // 168th cut: power / resource network section
    // (grid definitions, bus / line tables, named
    // diagnostics) inside this Building panel below
    // the building164 section; not registered,
    // registry stays 68.
    const power168::SectionResult168 power_section =
        power168::render_section168(&state->power168,
                                    &result.power168_probe);
    if (!power_section.error.empty() &&
        state->last_error.empty())
      state->last_error = power_section.error;
    if (power_section.error.empty() &&
        state->last_error.compare(0, 8, "Power168") == 0)
      state->last_error.clear();

    if (ImGui::SmallButton("Build"))
      state->last_error = building65::build(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        building65::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Replay / Photo Mode (replay) ------------------
struct ReplayState {
  // Draft photo settings the sliders edit. Each edit
  // tries set_photo; a refusal keeps the draft (panel
  // untouched) so cross-field transitions such as a
  // scene-light change (EV band moves) stay reachable
  // field by field, as in weather78.
  replay65::PhotoSettings draft;
  bool draft_initialized = false;
  bool draft_dirty = false;
  std::string selected_bookmark;  // empty = none
  float preview_time = 0.0f;
  int next_id = 1;
  std::string last_error;
};

struct ReplayResult {
  DrawResult draw;  // rows_shown = bookmarks drawn
  std::size_t bookmarks_shown = 0;
  bool executed = false;  // nothing plays here
  bool captured = false;  // nothing is captured here
  bool draft_valid = true;
  std::uint64_t preview_frame = 0;
  std::string validation_error;
};

// Try to commit the photo draft through set_photo. On
// refusal the named error is kept and the panel is
// untouched; the draft stays dirty for the next edit.
inline std::string apply_photo_draft(
    ReplayState* state, replay65::ReplayPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels79NullRefused:replay_apply";
  const std::string error =
      replay65::set_photo(panel, state->draft);
  state->last_error = error;
  if (error.empty()) state->draft_dirty = false;
  return error;
}

inline ReplayResult draw_replay(
    const char* window_title, ReplayState* state,
    replay65::ReplayPanel* panel) {
  ReplayResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels79NullRefused:replay";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    if (!state->draft_initialized ||
        (!state->draft_dirty &&
         !(state->draft == panel->photo))) {
      state->draft = panel->photo;
      state->draft_initialized = true;
      state->draft_dirty = false;
    }
    ImGui::TextUnformatted("Replay / Photo Mode");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(duration %.3g s, %zu bookmarks; data-layer "
        "defaults until edited, executed=false "
        "captured=false, real replay/capture "
        "NOT_VERIFIED)",
        panel->replay.duration_seconds,
        panel->bookmarks.size());
    result.validation_error = replay65::validate_panel(*panel);
    result.executed = panel->executed;
    result.captured = panel->captured;
    detail::error_line(result.validation_error);

    // Replay settings through set_replay (transactional;
    // bounds keep trim/bookmarks inside duration).
    ImGui::TextUnformatted("Replay");
    {
      replay65::ReplaySettings edit = panel->replay;
      bool edited = false;
      double latest_bookmark = 0.0;
      for (const replay65::Bookmark& bookmark :
           panel->bookmarks)
        latest_bookmark =
            std::max(latest_bookmark, bookmark.time_seconds);
      const double duration_lo =
          std::max(edit.trim_end_seconds, latest_bookmark);
      edited |= detail::slider_double(
          "Duration (s)", &edit.duration_seconds,
          std::max(0.1, duration_lo), 3600.0, "%.3g");
      ImGui::SameLine();
      int tick_rate = static_cast<int>(edit.tick_rate_hz);
      if (detail::slider_int(
              "Tick rate (Hz)", &tick_rate,
              static_cast<int>(replay65::kMinTickRateHz),
              static_cast<int>(replay65::kMaxTickRateHz))) {
        edit.tick_rate_hz = static_cast<std::uint32_t>(tick_rate);
        edited = true;
      }
      edited |= detail::slider_double(
          "Trim start (s)", &edit.trim_start_seconds, 0.0,
          std::max(0.0, edit.trim_end_seconds - 0.1), "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_double(
          "Trim end (s)", &edit.trim_end_seconds,
          edit.trim_start_seconds + 0.1, edit.duration_seconds,
          "%.3g");
      const float speed_lo =
          edit.tick_rate_hz >=
                  replay65::kSlowMotionMinTickRateHz
              ? replay65::kMinPlaybackSpeed
              : 0.5f;
      edited |= detail::slider_float(
          "Playback speed", &edit.playback_speed, speed_lo,
          replay65::kMaxPlaybackSpeed, "%.3g");
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Loop", &edit.loop);
      if (edited)
        state->last_error = replay65::set_replay(panel, edit);
    }

    // Timeline bar: trim region, bookmark ticks,
    // playhead at the preview time.
    state->preview_time = std::clamp(
        state->preview_time,
        static_cast<float>(panel->replay.trim_start_seconds),
        static_cast<float>(panel->replay.trim_end_seconds));
    {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 560.0f);
      const float height = ImGui::GetFrameHeight() * 1.6f;
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const double duration =
          std::max(0.1, panel->replay.duration_seconds);
      const auto x_at = [&](double time) {
        return origin.x + width * static_cast<float>(
            std::clamp(time / duration, 0.0, 1.0));
      };
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      draw->AddRectFilled(
          ImVec2(x_at(panel->replay.trim_start_seconds),
                 origin.y),
          ImVec2(x_at(panel->replay.trim_end_seconds),
                 origin.y + height),
          IM_COL32(45, 70, 95, 255));
      for (const replay65::Bookmark& bookmark :
           panel->bookmarks) {
        const float x = x_at(bookmark.time_seconds);
        draw->AddLine(
            ImVec2(x, origin.y), ImVec2(x, origin.y + height),
            bookmark.id == state->selected_bookmark
                ? IM_COL32(255, 210, 90, 255)
                : IM_COL32(150, 220, 150, 255),
            2.0f);
        draw->AddText(ImVec2(x + 3.0f, origin.y + 2.0f),
                      IM_COL32(200, 215, 200, 255),
                      bookmark.id.c_str());
      }
      const float playhead = x_at(state->preview_time);
      draw->AddLine(ImVec2(playhead, origin.y),
                    ImVec2(playhead, origin.y + height),
                    IM_COL32(240, 120, 110, 255), 2.0f);
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Timeline 0..%.3g s (blue = trim %.3g..%.3g s, "
          "green = bookmarks, red = preview playhead)",
          panel->replay.duration_seconds,
          panel->replay.trim_start_seconds,
          panel->replay.trim_end_seconds);
    }
    ImGui::SetNextItemWidth(260.0f);
    ImGui::SliderFloat(
        "Preview time (s)", &state->preview_time,
        static_cast<float>(panel->replay.trim_start_seconds),
        static_cast<float>(panel->replay.trim_end_seconds),
        "%.3g");
    const replay65::TimelinePreview preview =
        replay65::preview_at(*panel, state->preview_time);
    if (!preview.ok()) {
      detail::error_line(preview.error);
    } else {
      result.preview_frame = preview.frame_index;
      ImGui::TextDisabled(
          "preview t=%.3g s: frame %llu/%llu, trim "
          "progress %.1f%%, wall %.3g s from trim start, "
          "nearest bookmark %s (%.3g s away); "
          "executed=false captured=false (preview only)",
          preview.time_seconds,
          static_cast<unsigned long long>(
              preview.frame_index),
          static_cast<unsigned long long>(
              preview.total_frames),
          preview.trim_progress * 100.0,
          preview.wall_seconds_from_trim_start,
          preview.nearest_bookmark_id.empty()
              ? "(none)"
              : preview.nearest_bookmark_id.c_str(),
          preview.nearest_bookmark_distance_seconds);
    }

    ImGui::TextUnformatted("Bookmarks");
    if (panel->bookmarks.empty())
      ImGui::TextDisabled(
          "No bookmarks in this panel (empty list; none "
          "is invented)");
    for (const replay65::Bookmark& bookmark :
         panel->bookmarks) {
      ImGui::PushID(bookmark.id.c_str());
      char label[256];
      std::snprintf(label, sizeof(label), "%s at %.3g s \"%s\"",
                    bookmark.id.c_str(), bookmark.time_seconds,
                    bookmark.label.c_str());
      if (ImGui::Selectable(
              label, state->selected_bookmark == bookmark.id))
        state->selected_bookmark = bookmark.id;
      ++result.bookmarks_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Bookmark At Preview")) {
      replay65::Bookmark bookmark;
      bookmark.id = detail::unique_id(
          "bookmark", &state->next_id,
          [&](const std::string& id) {
            return panel->find_bookmark(id) != nullptr;
          });
      bookmark.time_seconds = state->preview_time;
      bookmark.label = "Bookmark " + bookmark.id;
      state->last_error =
          replay65::add_bookmark(panel, bookmark);
      if (state->last_error.empty())
        state->selected_bookmark = bookmark.id;
    }
    const replay65::Bookmark* selected_bookmark =
        panel->find_bookmark(state->selected_bookmark);
    if (selected_bookmark != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Bookmark")) {
        state->last_error = replay65::remove_bookmark(
            panel, state->selected_bookmark);
        if (state->last_error.empty())
          state->selected_bookmark.clear();
        selected_bookmark =
            panel->find_bookmark(state->selected_bookmark);
      }
    }
    if (selected_bookmark != nullptr) {
      replay65::Bookmark edit = *selected_bookmark;
      if (detail::slider_double(
              "Bookmark time (s)", &edit.time_seconds, 0.0,
              panel->replay.duration_seconds, "%.3g"))
        state->last_error =
            replay65::update_bookmark(panel, edit);
    }

    // Photo settings through the draft.
    ImGui::Separator();
    ImGui::TextUnformatted("Photo mode (draft edits)");
    replay65::PhotoSettings& draft = state->draft;
    bool edited = false;
    int scene_light = static_cast<int>(draft.scene_light);
    const char* lights[] = {"daylight", "dusk", "night",
                            "indoor"};
    ImGui::SetNextItemWidth(140.0f);
    if (ImGui::Combo("Scene light", &scene_light, lights, 4)) {
      draft.scene_light =
          static_cast<replay65::SceneLight>(scene_light);
      edited = true;
    }
    ImGui::SameLine();
    ImGui::TextDisabled(
        "authored EV %.2f (%s)%s",
        static_cast<double>(
            replay65::exposure_value(panel->photo)),
        replay65::scene_light_name(panel->photo.scene_light),
        state->draft_dirty ? " (draft not yet valid)" : "");
    edited |= detail::slider_float(
        "Exposure compensation (EV)", &draft.exposure_ev,
        replay65::kMinExposureEv, replay65::kMaxExposureEv,
        "%.2f");
    ImGui::SameLine();
    edited |= detail::slider_float(
        "Aperture (f/)", &draft.aperture_f,
        replay65::kMinApertureF, replay65::kMaxApertureF,
        "%.3g");
    ImGui::SetNextItemWidth(180.0f);
    if (ImGui::InputDouble("Shutter (s)", &draft.shutter_seconds,
                           0.0, 0.0, "%.6g"))
      edited = true;
    ImGui::SameLine();
    int iso = static_cast<int>(draft.iso);
    if (detail::slider_int(
            "ISO", &iso,
            static_cast<int>(replay65::kMinIso),
            static_cast<int>(replay65::kMaxIso))) {
      draft.iso = static_cast<std::uint32_t>(iso);
      edited = true;
    }
    edited |= detail::slider_float(
        "Focal length (mm)", &draft.focal_length_mm,
        replay65::kMinFocalLengthMm,
        replay65::kMaxFocalLengthMm, "%.3g");
    ImGui::SameLine();
    edited |= detail::slider_float(
        "Focus distance (m)", &draft.focus_distance_m,
        replay65::min_focus_distance_m(draft), 100.0f, "%.3g");
    int grid = static_cast<int>(draft.grid);
    const char* grids[] = {"none", "rule_of_thirds",
                           "golden_ratio", "center",
                           "diagonal"};
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::Combo("Composition grid", &grid, grids, 5)) {
      draft.grid =
          static_cast<replay65::CompositionGrid>(grid);
      // Grid/opacity contradiction resolved in the same
      // edit so the pair cannot deadlock.
      if (draft.grid == replay65::CompositionGrid::None)
        draft.grid_opacity = 0.0f;
      else if (draft.grid_opacity <= 0.0f)
        draft.grid_opacity = 0.5f;
      edited = true;
    }
    ImGui::SameLine();
    if (draft.grid != replay65::CompositionGrid::None)
      edited |= detail::slider_float(
          "Grid opacity", &draft.grid_opacity, 0.01f, 1.0f,
          "%.2f");
    int aspect = static_cast<int>(draft.aspect);
    const char* aspects[] = {"1:1", "4:3", "3:2", "16:9",
                             "9:16"};
    ImGui::SetNextItemWidth(110.0f);
    if (ImGui::Combo("Aspect ratio", &aspect, aspects, 5)) {
      draft.aspect =
          static_cast<replay65::AspectRatio>(aspect);
      // Resolution follows the aspect in the same edit
      // (authored pair, disclosed below).
      const std::uint32_t resolutions[5][2] = {
          {3000, 3000}, {4000, 3000}, {4500, 3000},
          {3840, 2160}, {2160, 3840}};
      draft.resolution_width_px = resolutions[aspect][0];
      draft.resolution_height_px = resolutions[aspect][1];
      edited = true;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("resolution %ux%u px (draft)",
                        draft.resolution_width_px,
                        draft.resolution_height_px);
    if (edited) {
      state->draft_dirty = true;
      (void)apply_photo_draft(state, panel);
    }
    result.draft_valid =
        replay65::validate_photo(state->draft).empty();
    if (state->draft_dirty) {
      ImGui::TextColored(
          ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
          "Draft not applied (panel unchanged): %s",
          replay65::validate_photo(state->draft).c_str());
      ImGui::SameLine();
      if (ImGui::SmallButton("Reset Draft")) {
        state->draft = panel->photo;
        state->draft_dirty = false;
        state->last_error.clear();
      }
    }

    // EV band bar + composition grid preview, from the
    // authored photo settings.
    {
      float ev_lo = 0.0f, ev_hi = 0.0f;
      replay65::ev_band(panel->photo.scene_light, &ev_lo,
                        &ev_hi);
      const float ev =
          replay65::exposure_value(panel->photo);
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 420.0f);
      const float height = ImGui::GetFrameHeight();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float scale_lo = -5.0f, scale_hi = 20.0f;
      const auto x_at = [&](float value) {
        return origin.x + width * std::clamp(
            (value - scale_lo) / (scale_hi - scale_lo), 0.0f,
            1.0f);
      };
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      draw->AddRectFilled(
          ImVec2(x_at(ev_lo), origin.y),
          ImVec2(x_at(ev_hi), origin.y + height),
          IM_COL32(60, 110, 70, 255));
      draw->AddLine(ImVec2(x_at(ev), origin.y),
                    ImVec2(x_at(ev), origin.y + height),
                    IM_COL32(255, 210, 90, 255), 2.0f);
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Exposure value %.2f in %s band %.3g..%.3g "
          "(yellow = authored EV)",
          static_cast<double>(ev),
          replay65::scene_light_name(panel->photo.scene_light),
          static_cast<double>(ev_lo),
          static_cast<double>(ev_hi));
    }
    if (panel->photo.grid != replay65::CompositionGrid::None) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      const float width =
          std::min(ImGui::GetContentRegionAvail().x, 320.0f);
      const double ratio =
          replay65::aspect_ratio_value(panel->photo.aspect);
      const float height = static_cast<float>(
          std::clamp(width / std::max(0.1, ratio), 60.0, 320.0));
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(26, 28, 34, 255));
      const int alpha = static_cast<int>(
          std::clamp(panel->photo.grid_opacity, 0.0f, 1.0f) *
          255.0f);
      const ImU32 line = IM_COL32(220, 225, 235, alpha);
      switch (panel->photo.grid) {
        case replay65::CompositionGrid::RuleOfThirds:
          for (int i = 1; i <= 2; ++i) {
            draw->AddLine(
                ImVec2(origin.x + width * i / 3.0f, origin.y),
                ImVec2(origin.x + width * i / 3.0f,
                       origin.y + height),
                line);
            draw->AddLine(
                ImVec2(origin.x, origin.y + height * i / 3.0f),
                ImVec2(origin.x + width,
                       origin.y + height * i / 3.0f),
                line);
          }
          break;
        case replay65::CompositionGrid::GoldenRatio: {
          const float a = 0.382f, b = 0.618f;
          for (float f : {a, b}) {
            draw->AddLine(ImVec2(origin.x + width * f, origin.y),
                          ImVec2(origin.x + width * f,
                                 origin.y + height),
                          line);
            draw->AddLine(
                ImVec2(origin.x, origin.y + height * f),
                ImVec2(origin.x + width, origin.y + height * f),
                line);
          }
          break;
        }
        case replay65::CompositionGrid::Center:
          draw->AddLine(
              ImVec2(origin.x + width * 0.5f, origin.y),
              ImVec2(origin.x + width * 0.5f,
                     origin.y + height),
              line);
          draw->AddLine(
              ImVec2(origin.x, origin.y + height * 0.5f),
              ImVec2(origin.x + width,
                     origin.y + height * 0.5f),
              line);
          break;
        case replay65::CompositionGrid::Diagonal:
          draw->AddLine(origin,
                        ImVec2(origin.x + width,
                               origin.y + height),
                        line);
          draw->AddLine(ImVec2(origin.x + width, origin.y),
                        ImVec2(origin.x, origin.y + height),
                        line);
          break;
        case replay65::CompositionGrid::None:
          break;
      }
      draw->AddRect(
          origin, ImVec2(origin.x + width, origin.y + height),
          IM_COL32(90, 95, 110, 255));
      ImGui::Dummy(ImVec2(width, height));
      ImGui::TextDisabled(
          "Composition grid %s at %s (opacity %.2f; "
          "preview only, nothing captured)",
          replay65::composition_grid_name(panel->photo.grid),
          replay65::aspect_ratio_name(panel->photo.aspect),
          static_cast<double>(panel->photo.grid_opacity));
    } else {
      ImGui::TextDisabled(
          "Composition grid none (no overlay preview)");
    }
    if (ImGui::SmallButton("Play"))
      state->last_error = replay65::play(*panel);
    ImGui::SameLine();
    if (ImGui::SmallButton("Capture"))
      state->last_error = replay65::capture(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        replay65::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels79
