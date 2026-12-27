// One-hundred-sixty-third cut B group: editor
// vehicle definition upgrade data layer
// (editor_vehicle163.h), mounted as a section of
// the existing Vehicle panel (panels79
// draw_vehicle over vehicle64, below the
// vehicle64 rows / selected-vehicle sliders /
// wheel plot; no new panel exists in the
// registry and the upgraded definitions sit
// beside the vehicle64 vehicles they extend).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - vehicle definitions (id, name, category
//     wheeled/tracked/boat/aircraft, powertrain
//     petrol/diesel/electric/hybrid, power /
//     torque / top speed / acceleration / mass /
//     fuel and energy consumption and capacity
//     parameters with stated legal domains,
//     category and powertrain agreement,
//     power-to-mass cap) and seat tables (driver
//     / passenger / gunner / commander / loader
//     roles, occupant capacity, named entry and
//     exit points, exactly one driver seat) as
//     pure functions withheld by name;
//   - named diagnostics (duplicate vehicle id,
//     empty name, parameter out of range,
//     category conflict, power-to-mass over
//     limit, duplicate seat id, seat capacity
//     invalid, seat conflict, missing entry /
//     exit point, no driver seat, multiple
//     driver seats, authored capacity) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Vehicle panel frames (the real
//     draw_vehicle with the vehicle163 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime vehicle simulation
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui
// IO + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor163.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance163-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_vehicle163.h"
#include "weftforge/editor/editor_vehicle64.h"
#include "weftforge/editor/ui_context.h"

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

namespace vh = wf::editor::vehicle163;
namespace v64 = wf::editor::vehicle64;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const vh::Diagnostic163* diag_of(
    const std::vector<vh::Diagnostic163>& diagnostics,
    vh::DiagnosticKind163 kind, const char* subject) {
  for (const vh::Diagnostic163& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean two-vehicle state: petrol car and
// electric van, each with a driver seat.
vh::State163 clean_state() {
  vh::State163 state;
  vh::Vehicle163 car = vh::make_vehicle163(
      "city_car", "City car", vh::Category163::Wheeled,
      vh::Powertrain163::Petrol, 110000, 200000, 180000,
      3500, 1200000, 6500, 0, 50000, 0);
  car.seats.push_back(vh::make_seat163(
      "driver", vh::SeatRole163::Driver, 1,
      "left_front_door", "left_front_door"));
  car.seats.push_back(vh::make_seat163(
      "rear_bench", vh::SeatRole163::Passenger, 3,
      "left_rear_door", "right_rear_door"));
  state.vehicles.push_back(car);
  vh::Vehicle163 van = vh::make_vehicle163(
      "electric_van", "Electric van",
      vh::Category163::Wheeled, vh::Powertrain163::Electric,
      150000, 300000, 160000, 4000, 2000000, 0, 18000, 0,
      60000);
  van.seats.push_back(vh::make_seat163(
      "driver", vh::SeatRole163::Driver, 1,
      "left_front_door", "left_front_door"));
  van.seats.push_back(vh::make_seat163(
      "cab_bench", vh::SeatRole163::Passenger, 2,
      "right_front_door", "right_front_door"));
  state.vehicles.push_back(van);
  return state;
}

void test_verdict_and_demo() {
  check(!vh::kRealWindowVerified && !vh::kRealClickVerified &&
            !vh::kGpuVerified && !vh::kRegisteredAsPanel &&
            vh::kEmbeddedInVehiclePanel &&
            vh::kEditorAppMounted &&
            !vh::kRuntimeVehicleDone &&
            !vh::kPersistenceDone &&
            vh::kAuthoredVehicleOnly &&
            vh::kAppPanelCount163 == 68 &&
            vh::kI18nEntryCount163 == 114 &&
            vh::kCjkMergeCount163 == 359 &&
            !vh::kA3Authorized && !vh::kBeyondUeClaimed,
        "caliber flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(vh::claim_runtime_vehicle163(),
                 "RuntimeVehicleNotDone") &&
            contains(vh::claim_persistence163(),
                     "PersistenceNotDone") &&
            contains(vh::claim_real_window163(),
                     "RealWindowNotVerified"),
        "honest-gap claims named");

  const vh::State163 demo = vh::make_demo_state163();
  check(vh::validate_state163(demo).empty(),
        "demo structurally valid");
  const vh::Summary163 summary = vh::summary163(demo);
  check(summary.vehicle_count == 10 &&
            summary.distinct_vehicle_count == 9 &&
            summary.seat_count == 25 &&
            summary.occupant_capacity == 50,
        "demo counts");
  check(summary.total_power_milli_kw == 1590000 &&
            summary.mean_top_speed_milli_kmh == 123333 &&
            summary.withheld_vehicle_count == 6,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.vehicle_diag_count == 4 &&
            summary.seat_diag_count == 1 &&
            summary.capacity_count == 1 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<vh::Diagnostic163> diagnostics =
      vh::diagnostics163(demo);
  check(diag_of(diagnostics,
                vh::DiagnosticKind163::ParameterOutOfRange,
                "broken_truck") != nullptr &&
            diag_of(diagnostics,
                    vh::DiagnosticKind163::NoDriverSeat,
                    "driverless_buggy") != nullptr &&
            diag_of(diagnostics,
                    vh::DiagnosticKind163::CategoryConflict,
                    "confused_ev") != nullptr &&
            diag_of(diagnostics,
                    vh::DiagnosticKind163::CapacityExceeded,
                    "crowded_bus") != nullptr &&
            diag_of(diagnostics,
                    vh::DiagnosticKind163::SeatConflict,
                    "armored_car") != nullptr &&
            diag_of(diagnostics,
                    vh::DiagnosticKind163::DuplicateVehicleId,
                    "city_car") != nullptr,
        "demo six named diagnostics");
  check(contains(vh::describe163(demo), "registry=68") &&
            contains(vh::describe163(demo),
                     "runtime_vehicle=NOT_DONE") &&
            contains(vh::describe163(demo),
                     "persistence=NOT_DONE") &&
            contains(vh::describe163(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing.
  vh::State163 healed = demo;
  for (std::size_t expected = 5; expected > 0; --expected) {
    std::string line;
    check(vh::heal_first163(&healed, &line).empty() &&
              contains(line, "disclosed"),
          "heal step disclosed");
    check(vh::diagnostic_count163(healed) == expected,
          "heal strictly reduces");
  }
  std::string line;
  check(vh::heal_first163(&healed, &line).empty(),
        "final heal");
  const vh::Summary163 healed_summary =
      vh::summary163(healed);
  check(healed_summary.diagnostic_count == 0 &&
            healed_summary.status == "ok" &&
            healed_summary.vehicle_count == 9 &&
            healed_summary.seat_count == 26 &&
            healed_summary.occupant_capacity == 50 &&
            healed_summary.total_power_milli_kw == 1590100 &&
            healed_summary.mean_top_speed_milli_kmh ==
                123333 &&
            healed_summary.withheld_vehicle_count == 0,
        "healed summary ok");
  check(healed.find_vehicle("broken_truck") != nullptr &&
            healed.find_vehicle("broken_truck")
                    ->power_milli_kw == 100 &&
            healed.find_vehicle("driverless_buggy") !=
                nullptr &&
            vh::driver_seat_count163(
                *healed.find_vehicle("driverless_buggy")) ==
                1 &&
            healed.find_vehicle("confused_ev") != nullptr &&
            healed.find_vehicle("confused_ev")
                    ->fuel_consumption_milli_l_per_100km ==
                0 &&
            healed.max_seats_per_vehicle == 5 &&
            healed.find_vehicle("armored_car") != nullptr &&
            healed.find_vehicle("armored_car")
                    ->find_seat("driver")
                    ->capacity == 1,
        "healed placeholder values");
  check(contains(vh::heal_first163(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_pure_functions() {
  const vh::State163 demo = vh::make_demo_state163();
  const vh::VehicleEvaluation163 van =
      vh::evaluate_vehicle163(demo, "electric_van");
  check(van.known && !van.withheld &&
            van.category == vh::Category163::Wheeled &&
            van.powertrain == vh::Powertrain163::Electric &&
            van.power_to_mass_milli_kw_per_tonne == 75000 &&
            van.fuel_range_milli_km == 0 &&
            van.electric_range_milli_km == 333333 &&
            van.total_range_milli_km == 333333 &&
            van.seat_count == 2 &&
            van.occupant_capacity == 3 &&
            van.driver_seats == 1,
        "clean electric evaluation");
  const vh::VehicleEvaluation163 apc =
      vh::evaluate_vehicle163(demo, "tracked_apc");
  check(!apc.withheld &&
            apc.power_to_mass_milli_kw_per_tonne == 22222 &&
            apc.fuel_range_milli_km == 1333333 &&
            apc.seat_count == 4 &&
            apc.occupant_capacity == 9,
        "tracked evaluation");
  const vh::VehicleEvaluation163 boat =
      vh::evaluate_vehicle163(demo, "patrol_boat");
  check(!boat.withheld &&
            boat.power_to_mass_milli_kw_per_tonne == 60000 &&
            boat.fuel_range_milli_km == 666666 &&
            boat.occupant_capacity == 6,
        "boat evaluation");
  check(contains(vh::evaluate_vehicle163(demo, "broken_truck")
                     .status,
                 "ParameterOutOfRange") &&
            contains(vh::evaluate_vehicle163(
                         demo, "driverless_buggy")
                         .status,
                     "NoDriverSeat") &&
            contains(
                vh::evaluate_vehicle163(demo, "confused_ev")
                    .status,
                "CategoryConflict") &&
            contains(
                vh::evaluate_vehicle163(demo, "crowded_bus")
                    .status,
                "CapacityExceeded") &&
            contains(
                vh::evaluate_vehicle163(demo, "armored_car")
                    .status,
                "SeatConflict") &&
            contains(vh::evaluate_vehicle163(demo, "city_car")
                         .status,
                     "DuplicateVehicleId") &&
            contains(vh::evaluate_vehicle163(demo, "missing")
                         .status,
                     "UnknownVehicle"),
        "evaluation withheld by name");

  // Hybrid range sums both energy sources; a
  // clean petrol car range is capacity over
  // consumption.
  vh::State163 state = clean_state();
  const vh::VehicleEvaluation163 car =
      vh::evaluate_vehicle163(state, "city_car");
  check(!car.withheld &&
            car.power_to_mass_milli_kw_per_tonne == 91666 &&
            car.fuel_range_milli_km == 769230 &&
            car.occupant_capacity == 4,
        "petrol car evaluation");
  check(vh::set_vehicle_params163(
            &state, "city_car", vh::Category163::Wheeled,
            vh::Powertrain163::Hybrid, 130000, 220000, 190000,
            4000, 1400000, 4000, 8000, 40000, 10000)
            .empty(),
        "hybrid params atomic");
  const vh::VehicleEvaluation163 hybrid =
      vh::evaluate_vehicle163(state, "city_car");
  check(!hybrid.withheld &&
            hybrid.fuel_range_milli_km == 1000000 &&
            hybrid.electric_range_milli_km == 125000 &&
            hybrid.total_range_milli_km == 1125000,
        "hybrid total range sums sources");
  check(vh::top_speed_cap_milli_kmh163(
            vh::Category163::Tracked) == 120000 &&
            vh::accel_cap_milli_mps2163(
                vh::Category163::Boat) == 3000 &&
            vh::seat_role_single163(
                vh::SeatRole163::Gunner) &&
            !vh::seat_role_single163(
                vh::SeatRole163::Passenger),
        "category caps and seat roles");
}

void test_diagnostic_kinds() {
  const auto expect_heal = [](vh::State163 state,
                              vh::DiagnosticKind163 kind,
                              const char* subject,
                              const char* what) {
    const std::vector<vh::Diagnostic163> diagnostics =
        vh::diagnostics163(state);
    check(diag_of(diagnostics, kind, subject) != nullptr,
          what);
    const std::size_t before = diagnostics.size();
    std::string line;
    check(vh::heal_first163(&state, &line).empty() &&
              vh::diagnostic_count163(state) < before,
          what);
    return state;
  };

  {
    vh::State163 state = clean_state();
    check(vh::diagnostic_count163(state) == 0,
          "clean state no diagnostics");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].name = "  ";
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::EmptyVehicleName,
        "city_car", "empty vehicle name");
    check(healed.vehicles[0].name == "city_car",
          "empty name placeholder is id");
    check(!vh::evaluate_vehicle163(state, "city_car")
               .withheld,
          "empty name does not withhold");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].accel_milli_mps2 = 25000;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::ParameterOutOfRange,
        "city_car", "accel out of range");
    check(healed.vehicles[0].accel_milli_mps2 == 20000,
          "accel clamped to legal bound");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].mass_milli_kg = 0;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::ParameterOutOfRange,
        "city_car", "zero mass out of range");
    check(healed.vehicles[0].mass_milli_kg == 10000 &&
              vh::diagnostic_count163(healed) == 0,
          "mass clamp authors power at ratio cap");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].category = vh::Category163::Tracked;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::CategoryConflict,
        "city_car", "tracked top speed conflict");
    check(healed.vehicles[0].top_speed_milli_kmh == 120000 &&
              healed.vehicles[0].accel_milli_mps2 == 3500,
          "category heal caps top speed only");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].powertrain =
        vh::Powertrain163::Diesel;
    state.vehicles[0].battery_capacity_milli_kwh = 20000;
    state.vehicles[0]
        .energy_consumption_milli_kwh_per_100km = 9000;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::CategoryConflict,
        "city_car", "diesel battery conflict");
    check(healed.vehicles[0].battery_capacity_milli_kwh ==
                  0 &&
              healed.vehicles[0]
                      .energy_consumption_milli_kwh_per_100km ==
                  0 &&
              vh::diagnostic_count163(healed) == 0,
          "powertrain heal fixes every broken rule");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].power_milli_kw = 3000000;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::PowerToMassOverLimit,
        "city_car", "power-to-mass over limit");
    check(healed.vehicles[0].power_milli_kw == 1800000 &&
              vh::power_to_mass_milli163(
                  healed.vehicles[0]) == 1500000,
          "power authored at ratio cap");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats.push_back(
        state.vehicles[0].seats[1]);
    expect_heal(state, vh::DiagnosticKind163::DuplicateSeatId,
                "city_car", "duplicate seat id");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats[1].capacity = 0;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::SeatCapacityInvalid,
        "city_car", "seat capacity zero");
    check(healed.vehicles[0].seats[1].capacity == 1,
          "seat capacity clamped to one");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats[0].capacity = 100;
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::SeatCapacityInvalid,
        "city_car", "driver capacity over domain");
    check(healed.vehicles[0].seats[0].capacity == 1 &&
              vh::diagnostic_count163(healed) == 0,
          "crew capacity heals straight to one");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats.push_back(vh::make_seat163(
        "gunner", vh::SeatRole163::Gunner, 2, "turret_hatch",
        "turret_hatch"));
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::SeatConflict,
        "city_car", "gunner capacity conflict");
    check(healed.vehicles[0].find_seat("gunner")->capacity ==
              1,
          "gunner capacity healed to one");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats[0].entry_point.clear();
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::MissingEntryPoint,
        "city_car", "missing entry point");
    check(healed.vehicles[0].seats[0].entry_point ==
              "driver_entry",
          "entry placeholder named from seat");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats[1].exit_point = " ";
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::MissingExitPoint,
        "city_car", "missing exit point");
    check(healed.vehicles[0].seats[1].exit_point ==
              "rear_bench_exit",
          "exit placeholder named from seat");
  }
  {
    vh::State163 state = clean_state();
    state.vehicles[0].seats.push_back(vh::make_seat163(
        "co_driver", vh::SeatRole163::Driver, 1,
        "right_front_door", "right_front_door"));
    const vh::State163 healed = expect_heal(
        state, vh::DiagnosticKind163::MultipleDriverSeats,
        "city_car", "multiple driver seats");
    check(healed.vehicles[0].find_seat("co_driver")->role ==
                  vh::SeatRole163::Passenger &&
              vh::driver_seat_count163(healed.vehicles[0]) ==
                  1,
          "extra driver demoted to passenger");
  }
  {
    vh::State163 state = clean_state();
    state.capacity = 1;
    expect_heal(state, vh::DiagnosticKind163::CapacityExceeded,
                "vehicles", "vehicle capacity exceeded");
  }
  {
    vh::State163 state = clean_state();
    state.max_seats_per_vehicle = 1;
    expect_heal(state, vh::DiagnosticKind163::CapacityExceeded,
                "city_car", "seat capacity exceeded");
  }
  {
    vh::State163 state = clean_state();
    state.max_occupants_per_vehicle = 2;
    expect_heal(state, vh::DiagnosticKind163::CapacityExceeded,
                "city_car", "occupant capacity exceeded");
  }
}

void test_edits_and_refusals() {
  vh::State163 state = clean_state();
  const std::string before = vh::serialize163(state);

  check(contains(vh::add_vehicle163(&state, state.vehicles[0]),
                 "EditCreatesDiagnostic") &&
            vh::serialize163(state) == before,
        "add duplicate vehicle refused byte-identical");
  vh::Vehicle163 bad = vh::make_vehicle163(
      "bad_power", "Bad power", vh::Category163::Wheeled,
      vh::Powertrain163::Petrol, 0, 200000, 180000, 3500,
      1200000, 6500, 0, 50000, 0);
  bad.seats.push_back(vh::make_seat163(
      "driver", vh::SeatRole163::Driver, 1, "left_door",
      "left_door"));
  check(contains(vh::add_vehicle163(&state, bad),
                 "ParameterOutOfRange") &&
            vh::serialize163(state) == before,
        "add out-of-range vehicle refused by name");
  bad.power_milli_kw = 110000;
  bad.powertrain = vh::Powertrain163::Electric;
  check(contains(vh::add_vehicle163(&state, bad),
                 "CategoryConflict") &&
            vh::serialize163(state) == before,
        "add category-conflict vehicle refused by name");
  bad.powertrain = vh::Powertrain163::Petrol;
  bad.seats.clear();
  check(contains(vh::add_vehicle163(&state, bad),
                 "NoDriverSeat") &&
            vh::serialize163(state) == before,
        "add driverless vehicle refused by name");
  bad.seats.push_back(vh::make_seat163(
      "driver", vh::SeatRole163::Driver, 1, "left_door",
      "left_door"));
  check(vh::add_vehicle163(&state, bad).empty() &&
            state.vehicles.size() == 3,
        "add clean vehicle");
  check(vh::remove_vehicle163(&state, "bad_power").empty(),
        "remove vehicle");
  check(contains(vh::remove_vehicle163(&state, "missing"),
                 "VehicleUnknown"),
        "remove unknown vehicle refused by name");

  // Atomic parameter authoring petrol -> electric.
  check(vh::set_vehicle_params163(
            &state, "city_car", vh::Category163::Wheeled,
            vh::Powertrain163::Electric, 150000, 300000,
            170000, 4500, 1600000, 0, 16000, 0, 50000)
            .empty() &&
            state.find_vehicle("city_car")->powertrain ==
                vh::Powertrain163::Electric,
        "set params atomic powertrain change");
  const std::string electric_before = vh::serialize163(state);
  check(contains(vh::set_vehicle_params163(
                     &state, "city_car",
                     vh::Category163::Wheeled,
                     vh::Powertrain163::Electric, 150000,
                     300000, 170000, 4500, 1600000, 5000,
                     16000, 0, 50000),
                 "CategoryConflict") &&
            vh::serialize163(state) == electric_before,
        "set params conflict refused identical");
  check(contains(vh::set_vehicle_params163(
                     &state, "city_car",
                     vh::Category163::Tracked,
                     vh::Powertrain163::Electric, 150000,
                     300000, 170000, 4500, 1600000, 0, 16000,
                     0, 50000),
                 "CategoryConflict"),
        "set tracked top speed refused");
  check(vh::set_vehicle_params163(
            &state, "city_car", vh::Category163::Wheeled,
            vh::Powertrain163::Petrol, 110000, 200000, 180000,
            3500, 1200000, 6500, 0, 50000, 0)
            .empty(),
        "set params back to petrol");

  check(vh::rename_vehicle_id163(&state, "city_car",
                                 "city_hatch")
            .empty() &&
            state.find_vehicle("city_hatch") != nullptr,
        "rename vehicle");
  const std::string renamed_before = vh::serialize163(state);
  check(contains(vh::rename_vehicle_id163(
                     &state, "electric_van", "city_hatch"),
                 "EditCreatesDiagnostic") &&
            vh::serialize163(state) == renamed_before,
        "rename to existing id refused identical");
  check(contains(vh::set_vehicle_name163(&state, "missing",
                                         "Name"),
                 "VehicleUnknown"),
        "set unknown vehicle name refused");

  // Seat edits.
  check(vh::add_seat163(
            &state, "city_hatch",
            vh::make_seat163("gunner", vh::SeatRole163::Gunner,
                             1, "turret_hatch",
                             "turret_hatch"))
            .empty() &&
            state.find_vehicle("city_hatch")->seats.size() ==
                3,
        "add gunner seat");
  const std::string seat_before = vh::serialize163(state);
  check(contains(vh::add_seat163(
                     &state, "city_hatch",
                     vh::make_seat163(
                         "gunner", vh::SeatRole163::Gunner, 1,
                         "turret_hatch", "turret_hatch")),
                 "DuplicateSeatId") &&
            vh::serialize163(state) == seat_before,
        "add duplicate seat refused identical");
  check(contains(vh::add_seat163(
                     &state, "city_hatch",
                     vh::make_seat163(
                         "co_driver", vh::SeatRole163::Driver,
                         1, "right_door", "right_door")),
                 "MultipleDriverSeats"),
        "add second driver refused");
  check(contains(vh::add_seat163(
                     &state, "city_hatch",
                     vh::make_seat163(
                         "bench", vh::SeatRole163::Passenger,
                         2, "", "rear_door")),
                 "MissingEntryPoint"),
        "add seat without entry refused");
  check(contains(vh::remove_seat163(&state, "city_hatch",
                                    "driver"),
                 "NoDriverSeat") &&
            vh::serialize163(state) == seat_before,
        "remove driver seat refused identical");
  check(contains(vh::remove_seat163(&state, "city_hatch",
                                    "missing"),
                 "SeatUnknown"),
        "remove unknown seat refused by name");
  check(contains(vh::set_seat163(
                     &state, "city_hatch",
                     vh::make_seat163(
                         "driver", vh::SeatRole163::Driver, 2,
                         "left_front_door",
                         "left_front_door")),
                 "SeatConflict"),
        "set driver capacity two refused");
  check(vh::set_seat163(
            &state, "city_hatch",
            vh::make_seat163("rear_bench",
                             vh::SeatRole163::Passenger, 2,
                             "left_rear_door",
                             "left_rear_door"))
            .empty(),
        "set seat atomic");
  check(contains(vh::rename_seat_id163(&state, "city_hatch",
                                       "gunner", "driver"),
                 "DuplicateSeatId"),
        "rename seat to existing refused");
  check(vh::swap_seats163(&state, "city_hatch", 0, 2)
                .empty() &&
            state.find_vehicle("city_hatch")->seats[0].id ==
                "gunner",
        "swap seats");
  check(contains(vh::swap_seats163(&state, "city_hatch", 0,
                                   9),
                 "SeatUnknown"),
        "swap unknown seat refused by name");

  // Limits that would create diagnostics refuse.
  const std::string limits_before = vh::serialize163(state);
  check(contains(vh::set_limits163(&state, 64, 1, 64),
                 "CapacityExceeded") &&
            vh::serialize163(state) == limits_before,
        "tighten seat bound refused identical");
  check(contains(vh::set_capacity163(&state, 1),
                 "CapacityExceeded"),
        "shrink capacity refused");
  check(vh::set_limits163(&state, 32, 8, 32).empty(),
        "set limits clean");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  vh::State163 demo = vh::make_demo_state163();
  vh::Vehicle163 extra = vh::make_vehicle163(
      "extra_car", "Extra car", vh::Category163::Wheeled,
      vh::Powertrain163::Petrol, 90000, 160000, 170000,
      3200, 1100000, 6000, 0, 45000, 0);
  extra.seats.push_back(vh::make_seat163(
      "driver", vh::SeatRole163::Driver, 1, "left_door",
      "left_door"));
  check(vh::add_vehicle163(&demo, extra).empty() &&
            vh::diagnostic_count163(demo) == 6,
        "unrelated edit beside diagnostics");
  check(vh::heal_first163(&demo, nullptr).empty() &&
            vh::diagnostic_count163(demo) == 5,
        "heal beside unrelated edit");

  check(vh::load_demo163(&state).empty() &&
            vh::diagnostic_count163(state) == 6,
        "load demo");
  check(vh::clear163(&state).empty() &&
            state.vehicles.empty(),
        "clear definitions");

  check(contains(vh::add_vehicle163(nullptr, extra),
                 "NullTarget") &&
            contains(vh::heal_first163(nullptr, nullptr),
                     "NullTarget") &&
            contains(vh::load_demo163(nullptr), "NullTarget") &&
            contains(vh::deserialize163("", nullptr),
                     "NullTarget"),
        "null targets refused by name");
}

std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}

void test_serialization() {
  const vh::State163 demo = vh::make_demo_state163();
  const std::string text = vh::serialize163(demo);
  vh::State163 round;
  check(vh::deserialize163(text, &round).empty() &&
            vh::serialize163(round) == text &&
            vh::diagnostic_count163(round) == 6,
        "demo round-trip exact with diagnostics");
  vh::State163 healed = demo;
  for (int step = 0; step < 6; ++step)
    (void)vh::heal_first163(&healed, nullptr);
  const std::string healed_text = vh::serialize163(healed);
  vh::State163 healed_round;
  check(vh::deserialize163(healed_text, &healed_round)
                .empty() &&
            vh::serialize163(healed_round) == healed_text &&
            vh::diagnostic_count163(healed_round) == 0,
        "healed round-trip exact");
  const vh::State163 clean = clean_state();
  vh::State163 clean_round;
  check(vh::deserialize163(vh::serialize163(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip equal");

  const auto malformed = [](const std::string& bad,
                            const char* needle,
                            const char* what) {
    vh::State163 target = clean_state();
    const std::string before = vh::serialize163(target);
    check(contains(vh::deserialize163(bad, &target), needle) &&
              vh::serialize163(target) == before,
          what);
  };
  malformed(replaced(text, "weftforge-vehicle163 1",
                     "weftforge-vehicle163 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1",
                     "authored_only=0"),
            "AuthoredOnlyRequired", "authored-only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "vehicles count=10",
                     "vehicles count=999"),
            "Malformed:vehicles_count_range",
            "vehicle count range refused");
  malformed(replaced(text, "category=wheeled",
                     "category=hover"),
            "Malformed:vehicle_category",
            "bad category refused");
  malformed(replaced(text, "powertrain=petrol",
                     "powertrain=steam"),
            "Malformed:vehicle_powertrain",
            "bad powertrain refused");
  malformed(replaced(text, "role=driver", "role=captain"),
            "Malformed:seat_role", "bad seat role refused");
  malformed(replaced(text, "power_milli_kw=110000",
                     "power_milli_kw=+110000"),
            "Malformed:vehicle_power",
            "signed number refused");
  malformed(replaced(text, "power_milli_kw=110000",
                     "power_milli_kw=0110000"),
            "Malformed:vehicle_power",
            "leading-zero number refused");
  malformed(replaced(text, "name=City%20car",
                     "name=City%2fcar"),
            "Malformed:vehicle_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=City%20car",
                     "name=City car"),
            "Malformed:vehicle_shape",
            "unescaped space refused");
  malformed(replaced(text, "vehicle id=city_car",
                     "vehicle id=city/car"),
            "VehicleIdInvalid", "invalid vehicle id refused");
  malformed(replaced(text, "seat id=driver",
                     "seat id=driver/seat"),
            "SeatIdInvalid", "invalid seat id refused");
  malformed(replaced(text, "entry_point=left_front_door",
                     "entry_point=left%2Ffront"),
            "SeatEntryPointInvalid",
            "invalid entry point refused");
  malformed(replaced(text, "seats=3", "seats=99"),
            "Malformed:vehicle_seats_count",
            "seat count range refused");
  malformed(replaced(text, "end\n", ""),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
}
// Headless frame evidence: the real draw_vehicle
// with the vehicle163 section inside,
// CPU-rasterized. EditorApp::frame needs an RHI
// device, so this is the real panel window, not a
// captured whole EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


v64::VehiclePanel sample_panel() {
  v64::VehiclePanel panel;
  check(v64::add_vehicle(
            &panel, p79::default_vehicle(
                        "car", v64::VehicleType::Wheeled))
            .empty(),
        "frame vehicle64 add car");
  check(v64::add_vehicle(
            &panel, p79::default_vehicle(
                        "tank", v64::VehicleType::Tracked))
            .empty(),
        "frame vehicle64 add tank");
  check(v64::validate_panel(panel).empty() &&
            !panel.simulated,
        "frame vehicle64 panel validates, not simulated");
  return panel;
}

struct Frame163 {
  p79::VehicleState state;
  v64::VehiclePanel panel;
  p79::VehicleResult result;
};

void render_frame163(Frame163& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_vehicle(
      "Vehicle###vehicle", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "vehicle panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 2600;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame163 frame;
  frame.panel = sample_panel();
  frame.state.selected_id = "car";
  vh::State163& vehicle = frame.state.vehicle163;
  check(vh::load_demo163(&vehicle).empty(),
        "frame load authored demo");
  vehicle.last_status =
      "loaded authored demo (10 vehicle rows, 9 distinct, "
      "25 seats, 50 occupants, 6 named diagnostics; "
      "authored data only, nothing is simulated)";
  vehicle.last_error =
      "Vehicle163ParameterOutOfRange:entity=vehicle:"
      "subject=broken_truck:field=power_milli_kw:"
      "power_milli_kw=0:range=100..100000000";
  render_frame163(frame, ui, width, height);
  const vh::Probe163& probe = frame.result.vehicle163_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.draw.rows_shown == 2 &&
            !frame.result.simulated &&
            frame.result.validation_error.empty() &&
            probe.vehicle_count == 10 &&
            probe.seat_count == 25 &&
            probe.occupant_capacity == 50 &&
            probe.total_power_milli_kw == 1590000 &&
            probe.mean_top_speed_milli_kmh == 123333 &&
            probe.diagnostic_count == 6 &&
            probe.vehicle_rows.size() == 10 &&
            probe.seat_rows.size() == 28 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "vehicle163 section inside vehicle panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_vehicle=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("vehicle163_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en vehicle panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(vh::heal_first163(&vehicle, nullptr).empty(),
          "frame heal step");
  vehicle.last_error.clear();
  vehicle.last_status =
      "all diagnostics healed (power clamped to legal "
      "bound, placeholder driver seat added, electric "
      "fuel consumption zeroed, authored seat bound "
      "raised, driver capacity set to one, duplicate "
      "vehicle dropped; runtime vehicle NOT_DONE)";
  render_frame163(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.vehicle_count == 9 &&
            probe.seat_count == 26 &&
            probe.occupant_capacity == 50 &&
            probe.total_power_milli_kw == 1590100 &&
            probe.mean_top_speed_milli_kmh == 123333 &&
            probe.summary.status == "ok" &&
            probe.vehicle_rows[1].vehicle_id ==
                "electric_van" &&
            probe.vehicle_rows[1].category == "wheeled" &&
            probe.vehicle_rows[1].status == "ok" &&
            probe.seat_rows[0].vehicle_id == "city_car" &&
            probe.seat_rows[0].seat_id == "driver" &&
            probe.seat_rows[0].role == "driver",
        "healed vehicle163 stands in frame, rows read");
  (void)capture("vehicle163_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::VehicleResult null_result = p79::draw_vehicle(
      "Vehicle###vehicle", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "vehicle panel null state refused by name");
  vh::SectionResult163 null_section =
      vh::render_section163(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "vehicle163 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance163-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor163 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
