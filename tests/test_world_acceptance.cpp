// WF-M4-009 integrated world-runtime acceptance: one continuous
// scenario over a deterministic multi-chunk world — multi-center
// streaming, cross-chunk movement, near/mid/far visibility, runtime
// rate changes with pause, save/reopen equality, unload/reload
// determinism, ESC menu operation through the layered presenter,
// Observatory budgets, and the Shipping audit on the acceptance
// build. Mirrors the verdict #4 WF-M4-009 checklist.

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <set>

#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

#include "catch_amalgamated.hpp"
#include "weftforge/core/job_system.h"
#include "weftforge/render/far_horizon.h"
#include "weftforge/runtime/game_ui.h"
#include "weftforge/runtime/layered_presenter.h"
#include "weftforge/world/observatory.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_instance.h"
#include "weftforge/world/world_save.h"

using namespace wf::world;
using namespace wf::runtime;

namespace {

std::filesystem::path temp_dir(const std::string& name) {
  // WORLD-B-A01: per-process directory. A fixed path let
  // concurrent test processes (parallel verification agents)
  // remove/rewrite each other's saves mid-scenario, which
  // flaked save/load object counts and assertion totals.
  auto dir = std::filesystem::temp_directory_path() /
             ("wf_acceptance_" + name + "_" +
              std::to_string(static_cast<long long>(::getpid())));
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
  std::filesystem::create_directories(dir);
  return dir;
}

struct AcceptanceWorld {
  std::unique_ptr<wf::rhi::Device> device;
  wf::JobSystem jobs{4};
  ProceduralChunkSource source{777};
  std::unique_ptr<WorldPartition> partition;
  std::unique_ptr<WorldInstance> instance;
  wf::far_horizon::FarHorizonSystem far_horizon;
  LayeredPresenter presenter;
  GameUi ui;
  WorldPosition player{250.0, 0.0, 250.0};
  std::set<ChunkCoord> spawned;

  AcceptanceWorld() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
    REQUIRE(presenter.init(*device, wf::rhi::Format::R8G8B8A8_UNORM).ok());
    jobs.start();
    PartitionConfig config;
    config.max_loaded_chunks = 2048;
    config.max_bytes = 512u << 20;
    partition = std::make_unique<WorldPartition>(jobs, source, config);
    instance = WorldInstance::create("acceptance", 777);
  }

  void settle() {
    // WORLD-B-A01: drive to streaming quiescence (bounded rounds,
    // accumulated outcomes asserted once). A single update round
    // can leave chunks in Loading/Unloading under host load;
    // saving in that state drops objects whose chunks are in
    // transient states, which made this scenario flaky and the
    // full-suite assertion count run-dependent.
    bool waits_idle = true;
    bool quiescent = false;
    for (int round = 0; round < 120; ++round) {
      partition->update();
      waits_idle = jobs.wait_idle(30.0) && waits_idle;
      partition->poll_completions();
      if (partition->stats().loading == 0) {
        quiescent = true;
        break;
      }
    }
    REQUIRE(waits_idle);
    REQUIRE(quiescent);
  }

  void set_centers() {
    LoadCenter player_center;
    player_center.id = 1;
    player_center.kind = LoadCenterKind::Player;
    player_center.position = player;
    player_center.radius_m = 6000.0;
    player_center.priority = 90;
    LoadCenter teammate;
    teammate.id = 2;
    teammate.kind = LoadCenterKind::Teammate;
    teammate.position = WorldPosition{250.0, 0.0, 4250.0};
    teammate.radius_m = 3000.0;
    teammate.priority = 60;
    partition->set_load_centers({player_center, teammate});
    partition->update();
    settle();
  }

  void spawn_resident() {
    for (const ChunkCoord& coord : partition->loaded_chunks()) {
      if (spawned.count(coord) != 0) continue;
      auto content = partition->chunk_content(coord);
      if (!content) continue;
      for (const GeneratedObject& object : content->objects) {
        auto id = instance->create_object(object.position);
        REQUIRE(id.ok());
        REQUIRE(instance->set_state(id.value(), "kind", object.kind).ok());
      }
      spawned.insert(coord);
    }
  }

  wf::Camera camera_at(double height, double look_x, double look_z) {
    instance->floating_origin().set_focus(player);
    const wf::Vec3 cam = instance->floating_origin().to_render(
        WorldPosition{player.x, height, player.z});
    const wf::Vec3 target =
        instance->floating_origin().to_render(WorldPosition{look_x, 20.0, look_z});
    const wf::Vec3 offset = cam - target;
    wf::Camera camera;
    camera.target = target;
    camera.distance = std::max(offset.length(), 1.0f);
    camera.pitch = std::asin(std::clamp(offset.y / camera.distance, -1.0f, 1.0f));
    camera.yaw = std::atan2(offset.x, offset.z);
    camera.fov_y = 0.7853981f;
    camera.near_plane = 1.0f;
    camera.far_plane = 40000.0f;
    return camera;
  }

  std::size_t accent_pixels(const wf::RenderedImage& image) {
    std::size_t count = 0;
    for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4) {
      if (std::abs(static_cast<int>(image.rgba[i]) - 64) < 24 &&
          std::abs(static_cast<int>(image.rgba[i + 1]) - 191) < 24 &&
          std::abs(static_cast<int>(image.rgba[i + 2]) - 255) < 24) {
        ++count;
      }
    }
    return count;
  }
};

}  // namespace

TEST_CASE("M4 integrated acceptance scenario", "[integration][acceptance]") {
  AcceptanceWorld world;
  const auto dir = temp_dir("scenario");
  const std::string save_dir = (dir / "save1").string();
  world.ui.set_settings_path((dir / "settings.json").string());
  GameUiCallbacks callbacks;
  callbacks.on_save = [&]() -> wf::Status {
    auto saved = save_world(*world.instance, save_dir, world.partition->loaded_chunks());
    if (!saved.ok()) return saved.error();
    return wf::ok_status();
  };
  callbacks.on_load = [&]() -> wf::Status {
    auto loaded = load_world(save_dir);
    if (!loaded.ok()) return loaded.error();
    world.instance = std::move(loaded.value());
    return wf::ok_status();
  };
  world.ui.set_callbacks(callbacks);
  // Dirty-chunk persistence on unload, exactly as the game wires it:
  // without this, objects in chunks unloaded before a save would
  // not be in the save manifest.
  world.partition->set_dirty_hooks(
      [&world](ChunkCoord coord) { return world.instance->chunk_dirty(coord); },
      [&world, save_dir](ChunkCoord coord) -> wf::Status {
        auto saved = save_chunk(*world.instance, save_dir, coord);
        if (!saved.ok()) return saved.error();
        world.instance->clear_dirty(coord);
        return wf::ok_status();
      });

  // 1) Multi-center streaming over adjacent 500 m chunks.
  world.set_centers();
  world.spawn_resident();
  const PartitionStats initial = world.partition->stats();
  REQUIRE(initial.loaded > 100);
  REQUIRE(initial.failed == 0);
  REQUIRE(world.instance->object_count() > 1000);
  REQUIRE(initial.centers.size() == 2);
  REQUIRE(initial.centers[0].demanded_chunks > 0);
  REQUIRE(initial.centers[1].demanded_chunks > 0);

  // 2) Near/mid/far visible in one frame through the layered presenter.
  wf::Camera camera = world.camera_at(300.0, 6000.0, 6000.0);
  wf::Scene& scene = world.far_horizon.sync(*world.device, *world.partition,
                                            world.instance->floating_origin(), camera, 640, 360);
  auto frame = world.presenter.render_offscreen(
      *world.device, scene, camera, 640, 360,
      [&](UiRenderer& renderer) { world.ui.draw(renderer, 640, 360); });
  REQUIRE(frame.ok());
  const auto& fh = world.far_horizon.stats();
  INFO("tiers L0=" << fh.tier_chunks[0] << " L1=" << fh.tier_chunks[1]
                   << " L2=" << fh.tier_chunks[2] << " L3=" << fh.tier_chunks[3]);
  REQUIRE(fh.tier_chunks[0] + fh.tier_chunks[1] > 0);  // near/mid
  REQUIRE(fh.tier_chunks[3] > 0);                      // far HLOD
  REQUIRE(fh.total_triangles > 0);
  REQUIRE(world.device->validation_error_count() == 0);

  // 3) Continuous cross-chunk movement (300 m steps across 500 m
  // boundaries); the player's chunk stays resident, loads and
  // unloads both occur, nothing fails.
  const std::uint64_t loads_before = world.partition->stats().total_loads;
  for (int step = 0; step < 10; ++step) {
    world.player.x += 300.0;
    world.set_centers();
    world.spawn_resident();
    const ChunkCoord player_chunk = chunk_of(world.player);
    REQUIRE(world.partition->state(player_chunk) == ChunkState::Loaded);
    REQUIRE(world.partition->stats().failed == 0);
  }
  const PartitionStats moved = world.partition->stats();
  REQUIRE(moved.total_loads > loads_before);
  REQUIRE(moved.total_unloads > 0);

  // 4) Runtime rate changes: default 12x, fast-forward via settings,
  // ESC pause freezes Game but not Real, resume continues.
  TimeSystem& time = world.instance->time();
  REQUIRE(time.game_rate() == Catch::Approx(12.0));
  const double game_t0 = time.game_seconds();
  time.advance(5.0);  // 5 real seconds = 60 game seconds at 12x
  REQUIRE(time.game_seconds() - game_t0 == Catch::Approx(60.0).margin(0.01));

  UiInputFrame confirm;
  confirm.confirm = true;
  world.ui.update(confirm, time, 640, 360);  // Start Game
  REQUIRE(world.ui.screen() == Screen::Playing);
  UiInputFrame esc;
  esc.pause_toggle = true;
  esc.cancel = true;
  world.ui.update(esc, time, 640, 360);
  REQUIRE(world.ui.screen() == Screen::Pause);
  const double paused_game = time.game_seconds();
  const double paused_real = time.seconds(ClockDomain::Real);
  time.advance(2.0);
  REQUIRE(time.game_seconds() == Catch::Approx(paused_game));
  REQUIRE(time.seconds(ClockDomain::Real) == Catch::Approx(paused_real + 2.0));

  UiInputFrame down;
  down.down = true;
  world.ui.update(down, time, 640, 360);
  world.ui.update(down, time, 640, 360);
  world.ui.update(down, time, 640, 360);  // Settings
  world.ui.update(confirm, time, 640, 360);
  REQUIRE(world.ui.screen() == Screen::Settings);
  UiInputFrame right;
  right.right = true;
  world.ui.update(right, time, 640, 360);  // 12x -> 60x
  REQUIRE(world.ui.settings().game_speed == 60.0);
  UiInputFrame cancel;
  cancel.cancel = true;
  world.ui.update(cancel, time, 640, 360);  // back to Pause (still paused)
  world.ui.update(confirm, time, 640, 360);  // Continue
  REQUIRE(world.ui.screen() == Screen::Playing);
  const double fast_t0 = time.game_seconds();
  time.advance(2.0);  // ramp 0.5 s then 60x
  REQUIRE(time.game_seconds() - fast_t0 > 60.0);

  // 5) Save through the ESC menu, move far away (unloads), reopen:
  // identity, positions, time and ID counter must match exactly.
  world.ui.update(esc, time, 640, 360);
  world.ui.update(down, time, 640, 360);  // Save Game
  world.ui.update(confirm, time, 640, 360);
  REQUIRE(world.ui.message() == "Game saved.");
  const std::size_t saved_objects = world.instance->object_count();
  const double saved_game_seconds = time.game_seconds();
  const std::uint64_t saved_counter = world.instance->next_id_counter();
  std::vector<WorldObjectId> saved_ids;
  for (const WorldObject* object : world.instance->all_objects()) {
    saved_ids.push_back(object->id);
  }

  world.player.x += 20000.0;  // far away: saved region unloads
  world.set_centers();
  REQUIRE(world.partition->stats().total_unloads > moved.total_unloads);

  world.ui.update(down, time, 640, 360);  // Load Game (selection was Save)
  world.ui.update(confirm, time, 640, 360);
  INFO("load message: " << world.ui.message());
  REQUIRE(world.ui.message() == "Game loaded.");
  REQUIRE(world.instance->object_count() == saved_objects);
  REQUIRE(world.instance->next_id_counter() == saved_counter);
  REQUIRE(world.instance->time().game_seconds() == Catch::Approx(saved_game_seconds).margin(0.01));
  std::vector<WorldObjectId> loaded_ids;
  for (const WorldObject* object : world.instance->all_objects()) {
    loaded_ids.push_back(object->id);
  }
  REQUIRE(loaded_ids == saved_ids);

  // 6) Unload/reload determinism: a chunk's regenerated content is
  // identical after leaving and returning.
  world.player = WorldPosition{250.0, 0.0, 250.0};
  world.set_centers();
  const ChunkCoord home{0, 0};
  auto first = world.partition->chunk_content(home);
  REQUIRE(first.has_value());
  const std::uint64_t home_loads = world.partition->load_count(home);
  world.player.x += 20000.0;
  world.set_centers();
  REQUIRE(world.partition->state(home) != ChunkState::Loaded);
  world.player = WorldPosition{250.0, 0.0, 250.0};
  world.set_centers();
  REQUIRE(world.partition->state(home) == ChunkState::Loaded);
  REQUIRE(world.partition->load_count(home) > home_loads);
  auto second = world.partition->chunk_content(home);
  REQUIRE(second.has_value());
  REQUIRE(second->height_grid == first->height_grid);
  REQUIRE(second->objects.size() == first->objects.size());

  // 7) ESC menu over the live world: UI pixels in the composite,
  // none in the world-only capture. (UI is still on the Pause screen
  // from the load; resume first, then reopen with ESC.)
  world.ui.update(esc, world.instance->time(), 640, 360);
  REQUIRE(world.ui.screen() == Screen::Playing);
  world.ui.update(esc, world.instance->time(), 640, 360);
  REQUIRE(world.ui.screen() == Screen::Pause);
  camera = world.camera_at(300.0, 6000.0, 6000.0);
  wf::Scene& scene2 = world.far_horizon.sync(*world.device, *world.partition,
                                             world.instance->floating_origin(), camera, 640, 360);
  auto composite = world.presenter.render_offscreen(
      *world.device, scene2, camera, 640, 360,
      [&](UiRenderer& renderer) { world.ui.draw(renderer, 640, 360); });
  REQUIRE(composite.ok());
  auto world_only = world.presenter.capture_world_only(*world.device);
  REQUIRE(world_only.ok());
  REQUIRE(world.accent_pixels(composite.value()) > 100);
  REQUIRE(world.accent_pixels(world_only.value()) == 0);
  REQUIRE(world.device->validation_error_count() == 0);

  // 8) Observatory: statistics present, budgets hold except possibly
  // the lavapipe frame-time budget.
  Observatory observatory;
  GpuStatsView gpu;
  gpu.live_allocations = world.device->live_allocation_count();
  gpu.validation_errors = world.device->validation_error_count();
  LodStatsView lod;
  for (int i = 0; i < 4; ++i) {
    lod.tier_chunks[i] = fh.tier_chunks[i];
    lod.tier_triangles[i] = fh.tier_triangles[i];
  }
  lod.total_triangles = fh.total_triangles;
  lod.draw_calls = fh.draw_calls;
  const ObservatorySnapshot snapshot =
      observatory.sample(*world.partition, world.jobs, *world.instance, FrameTiming{}, gpu, lod);
  REQUIRE(snapshot.partition.loaded > 0);
  REQUIRE(snapshot.partition.load_wait_samples > 0);
  REQUIRE(snapshot.object_count == world.instance->object_count());
  // Structural budgets (chunks/bytes/triangles/draws/queue) must
  // hold; timing budgets are lavapipe/VM-load sensitive and are
  // reported, not gated, in this functional acceptance.
  for (const BudgetViolation& violation : Observatory::evaluate_budgets(snapshot, WorldBudgets{})) {
    INFO("budget violation: " << violation.metric << " value=" << violation.value
                              << " budget=" << violation.budget);
    REQUIRE((violation.metric == "frame_cpu_ms" || violation.metric == "load_wait_p95_ms"));
  }

  world.presenter.shutdown(*world.device);
  world.far_horizon.shutdown(*world.device);
  world.jobs.stop();
  std::filesystem::remove_all(dir);
}

TEST_CASE("shipping audit passes on the acceptance build", "[integration][acceptance]") {
  const auto dir = temp_dir("shipping");
  const std::string package_dir = (dir / "package").string();
  const std::string command = "python3 " + std::string(WF_SOURCE_DIR) +
                              "/tools/package_shipping.py --binary " + WF_GAME_BINARY +
                              " --out " + package_dir + " --license " +
                              std::string(WF_SOURCE_DIR) + "/LICENSE";
  const int rc = std::system(command.c_str());
  REQUIRE(rc == 0);
  REQUIRE(std::filesystem::exists(std::filesystem::path(package_dir) / "manifest.json"));
  REQUIRE(std::filesystem::exists(std::filesystem::path(package_dir) / "weftforge_game"));
  const std::string audit = "python3 " + std::string(WF_SOURCE_DIR) +
                            "/tools/shipping_audit.py --package " + package_dir;
  REQUIRE(std::system(audit.c_str()) == 0);
  std::filesystem::remove_all(dir);
}
