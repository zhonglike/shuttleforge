// Debug Minimap tests (WF-EDITOR-001 Phase A): view-transform
// math (M-03), real-state snapshot fidelity (M-01), center marks
// from real partition data, editor panel rendering pixels, and
// UI/world layer isolation (minimap pixels never reach the
// viewport world image).

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/editor/editor_app.h"
#include "weftforge/editor/minimap.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/world/partition.h"

using namespace wf::editor;
using namespace wf::world;
using wf::JobSystem;

namespace {

class FailCoordSource final : public IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    if (coord == ChunkCoord{2, 0}) {
      return wf::make_error(wf::ErrorCode::Unavailable, "permanent failure");
    }
    return inner_.load(coord);
  }

 private:
  ProceduralChunkSource inner_{11};
};

class SlowCoordSource final : public IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override {
    if (coord == ChunkCoord{3, 0}) {
      entered_ = true;
      std::unique_lock<std::mutex> lock(mutex_);
      cv_.wait(lock, [this] { return released_; });
    }
    return inner_.load(coord);
  }
  bool entered() const { return entered_.load(); }
  void release() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      released_ = true;
    }
    cv_.notify_all();
  }

 private:
  ProceduralChunkSource inner_{11};
  std::atomic<bool> entered_{false};
  std::mutex mutex_;
  std::condition_variable cv_;
  bool released_ = false;
};

struct PartitionFixture {
  JobSystem jobs{2};
  std::unique_ptr<IChunkContentSource> source;
  std::unique_ptr<WorldPartition> partition;

  explicit PartitionFixture(std::unique_ptr<IChunkContentSource> src) {
    source = std::move(src);
    jobs.start();
    PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    partition = std::make_unique<WorldPartition>(jobs, *source, config);
    LoadCenter player;
    player.id = 1;
    player.kind = LoadCenterKind::Player;
    player.position = WorldPosition{250.0, 0.0, 250.0};
    player.radius_m = 1200.0;
    partition->upsert_load_center(player);
    LoadCenter camera;
    camera.id = 2;
    camera.kind = LoadCenterKind::Camera;
    camera.position = WorldPosition{2250.0, 0.0, 750.0};
    camera.radius_m = 800.0;
    partition->upsert_load_center(camera);
  }

  void settle() {
    // WORLD-B-A01: accumulate loop outcomes and assert once, so
    // assertion counts do not depend on streaming round counts.
    bool waits_idle = true;
    bool settled = false;
    for (int round = 0; round < 60; ++round) {
      partition->update();
      waits_idle = jobs.wait_idle(30.0) && waits_idle;
      partition->poll_completions();
      if (partition->stats().loading == 0) {
        settled = true;
        break;
      }
    }
    REQUIRE(waits_idle);
    REQUIRE(settled);
  }
};

MinimapView test_view() {
  MinimapView view;
  view.center_x = 250.0;
  view.center_z = 250.0;
  view.pixels_per_meter = 0.05;
  view.width_px = 800.0f;
  view.height_px = 600.0f;
  return view;
}

}  // namespace

TEST_CASE("minimap M-03 view transform round-trips and aligns to chunks",
          "[unit][minimap]") {
  MinimapView view = test_view();
  const WorldPosition samples[] = {
      {250.0, 0.0, 250.0}, {0.0, 0.0, 0.0}, {-1.0, 0.0, -1.0},
      {12345.6, 0.0, -9876.5}, {-500.0, 0.0, 499.9}, {20250.0, 0.0, -10250.0},
  };
  for (const WorldPosition& pos : samples) {
    float px, py;
    view.world_to_map(pos, px, py);
    const WorldPosition back = view.map_to_world(px, py);
    REQUIRE(std::abs(back.x - pos.x) < 1e-3);
    REQUIRE(std::abs(back.z - pos.z) < 1e-3);
  }

  // Chunk cell corners map back to the exact chunk rectangle
  // (M4 partition alignment, floor semantics for negatives).
  for (const ChunkCoord coord :
       {ChunkCoord{0, 0}, ChunkCoord{-1, -1}, ChunkCoord{3, -2}, ChunkCoord{-7, 5}}) {
    float x0, y0, x1, y1;
    view.chunk_rect_px(coord, x0, y0, x1, y1);
    const WorldPosition tl = view.map_to_world(x0, y0);
    const WorldPosition br = view.map_to_world(x1, y1);
    const WorldPosition origin = chunk_origin(coord);
    REQUIRE(std::abs(tl.x - origin.x) < 1e-3);
    REQUIRE(std::abs(tl.z - origin.z) < 1e-3);
    REQUIRE(std::abs(br.x - (origin.x + kChunkSizeMeters)) < 1e-3);
    REQUIRE(std::abs(br.z - (origin.z + kChunkSizeMeters)) < 1e-3);
    // Cell size is exactly 500 m worth of pixels.
    REQUIRE(std::abs((x1 - x0) - 500.0f * 0.05f) < 1e-3f);
  }

  // Zoom keeps the anchored world point under the cursor pixel.
  const WorldPosition anchor_before = view.map_to_world(123.0f, 456.0f);
  view.zoom_at(123.0f, 456.0f, 2.5f);
  const WorldPosition anchor_after = view.map_to_world(123.0f, 456.0f);
  REQUIRE(std::abs(anchor_after.x - anchor_before.x) < 1e-3);
  REQUIRE(std::abs(anchor_after.z - anchor_before.z) < 1e-3);
  REQUIRE(view.pixels_per_meter == Catch::Approx(0.125));

  // Pan moves content with the cursor: a fixed world point shifts
  // by exactly the pan delta in pixels.
  float px0, py0, px1, py1;
  view.world_to_map(WorldPosition{250.0, 0.0, 250.0}, px0, py0);
  view.pan_pixels(30.0f, -12.0f);
  view.world_to_map(WorldPosition{250.0, 0.0, 250.0}, px1, py1);
  REQUIRE(px1 - px0 == Catch::Approx(30.0f));
  REQUIRE(py1 - py0 == Catch::Approx(-12.0f));

  // Scale clamps.
  view.zoom_at(0.0f, 0.0f, 1e9f);
  REQUIRE(view.pixels_per_meter <= 4.0);
  view.zoom_at(0.0f, 0.0f, 1e-9f);
  REQUIRE(view.pixels_per_meter >= 1e-4);
}

TEST_CASE("minimap visible range covers the canvas exactly", "[unit][minimap]") {
  MinimapView view = test_view();
  ChunkCoord min_coord, max_coord;
  view.visible_chunk_range(min_coord, max_coord);
  // Canvas 800x600 at 0.05 px/m spans 16000x12000 m around (250,250).
  REQUIRE(min_coord == ChunkCoord{-16, -12});
  REQUIRE(max_coord == ChunkCoord{16, 12});
  const auto chunks = view.visible_chunks();
  REQUIRE(chunks.size() == 33u * 25u);
  // Row-major order, no duplicates.
  REQUIRE(chunks.front() == ChunkCoord{-16, -12});
  REQUIRE(chunks.back() == ChunkCoord{16, 12});
}

TEST_CASE("minimap state colors and names are distinct per state",
          "[unit][minimap]") {
  const ChunkState states[] = {ChunkState::Loaded, ChunkState::Loading,
                               ChunkState::Unloaded, ChunkState::Unloading,
                               ChunkState::Failed};
  for (int i = 0; i < 5; ++i) {
    for (int j = i + 1; j < 5; ++j) {
      REQUIRE_FALSE(chunk_state_color(states[i]) == chunk_state_color(states[j]));
      REQUIRE(std::string(chunk_state_name(states[i])) !=
              std::string(chunk_state_name(states[j])));
    }
  }
}

TEST_CASE("minimap M-01 snapshot mirrors real partition state exactly",
          "[unit][minimap]") {
  PartitionFixture fx(std::make_unique<FailCoordSource>());
  fx.settle();
  REQUIRE(fx.partition->state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  REQUIRE(fx.partition->state(ChunkCoord{2, 0}) == ChunkState::Failed);
  REQUIRE(fx.partition->state(ChunkCoord{40, 40}) == ChunkState::Unloaded);

  const MinimapView view = test_view();
  const MinimapSnapshot snapshot = build_minimap_snapshot(*fx.partition, view);
  REQUIRE(snapshot.cells.size() == view.visible_chunks().size());
  std::size_t counted = 0;
  for (const MinimapCell& cell : snapshot.cells) {
    // The snapshot state is the partition's real state, verbatim.
    REQUIRE(cell.state == fx.partition->state(cell.coord));
    ++counted;
  }
  REQUIRE(counted == snapshot.cells.size());
  REQUIRE(snapshot.count_loaded + snapshot.count_loading +
              snapshot.count_unloaded + snapshot.count_unloading +
              snapshot.count_failed ==
          snapshot.cells.size());
  REQUIRE(snapshot.count_failed >= 1);
  REQUIRE(snapshot.count_loaded >= 1);
  REQUIRE(snapshot.count_unloaded >= 1);

  // Center marks mirror load_centers() and per-center stats.
  REQUIRE(snapshot.centers.size() == 2);
  const PartitionStats stats = fx.partition->stats();
  for (const MinimapCenterMark& mark : snapshot.centers) {
    bool found = false;
    for (const LoadCenter& center : fx.partition->load_centers()) {
      if (center.id == mark.id) {
        found = true;
        REQUIRE(mark.position == center.position);
        REQUIRE(mark.radius_m == center.radius_m);
        REQUIRE(mark.kind == center.kind);
      }
    }
    REQUIRE(found);
    for (const CenterStats& cs : stats.centers) {
      if (cs.center_id == mark.id) {
        REQUIRE(mark.demanded_chunks == cs.demanded_chunks);
        REQUIRE(mark.loaded_chunks == cs.loaded_chunks);
      }
    }
  }
}

TEST_CASE("minimap snapshot shows Loading while a load is in flight",
          "[unit][minimap]") {
  auto slow = std::make_unique<SlowCoordSource>();
  SlowCoordSource* slow_ptr = slow.get();
  PartitionFixture fx(std::move(slow));
  fx.partition->update();
  // Wait until the slow load is actually running. Time-bounded
  // (not spin-count): on a loaded 2-vCPU host the worker thread
  // may not start within a fixed iteration budget (Windows
  // round-2 flake). The short sleep also yields CPU to the
  // worker instead of starving it with back-to-back updates.
  const auto entered_deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(30);
  while (!slow_ptr->entered() &&
         std::chrono::steady_clock::now() < entered_deadline) {
    fx.partition->update();
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  REQUIRE(slow_ptr->entered());
  REQUIRE(fx.partition->state(ChunkCoord{3, 0}) == ChunkState::Loading);
  const MinimapSnapshot snapshot = build_minimap_snapshot(*fx.partition, test_view());
  bool saw_loading = false;
  for (const MinimapCell& cell : snapshot.cells) {
    if (cell.coord == ChunkCoord{3, 0}) {
      REQUIRE(cell.state == ChunkState::Loading);
      saw_loading = true;
    }
  }
  REQUIRE(saw_loading);
  slow_ptr->release();
  fx.settle();
  REQUIRE(fx.partition->state(ChunkCoord{3, 0}) == ChunkState::Loaded);
}

TEST_CASE("minimap actor marks follow real actor state across instances",
          "[unit][minimap]") {
  PartitionFixture pfx(std::make_unique<FailCoordSource>());
  pfx.settle();
  auto instance = WorldInstance::create("marks-a", 101);
  auto player = instance->create_object(WorldPosition{250.0, 0.0, 250.0});
  auto other = instance->create_object(WorldPosition{750.0, 0.0, 750.0});
  REQUIRE(player.ok());
  REQUIRE(other.ok());
  auto instance_b = WorldInstance::create("marks-b", 202);
  auto foreign = instance_b->create_object(WorldPosition{1250.0, 0.0, 250.0});
  REQUIRE(foreign.ok());

  const MinimapView view = test_view();
  const MinimapSnapshot plain = build_minimap_snapshot(*pfx.partition, view);
  const std::vector<MinimapActorRef> refs = {
      MinimapActorRef{instance.get(), player.value(), true, false},
      MinimapActorRef{instance.get(), other.value(), false, true},
      MinimapActorRef{instance_b.get(), foreign.value(), false, false},
  };
  const MinimapSnapshot marked = build_minimap_snapshot(*pfx.partition, view, refs);
  REQUIRE(marked.actors.size() == 3);
  REQUIRE(marked.actors[0].player);
  REQUIRE_FALSE(marked.actors[0].selected);
  REQUIRE(marked.actors[0].position == WorldPosition{250.0, 0.0, 250.0});
  REQUIRE(marked.actors[0].instance_name == "marks-a");
  REQUIRE(marked.actors[1].selected);
  REQUIRE(marked.actors[2].instance_name == "marks-b");
  REQUIRE(marked.actors[2].instance_salt != marked.actors[0].instance_salt);
  // Marker layer is independent: cells and counts are untouched.
  REQUIRE(marked.cells.size() == plain.cells.size());
  REQUIRE(marked.count_loaded == plain.count_loaded);
  REQUIRE(marked.count_failed == plain.count_failed);
  for (std::size_t i = 0; i < marked.cells.size(); ++i) {
    REQUIRE(marked.cells[i].coord == plain.cells[i].coord);
    REQUIRE(marked.cells[i].state == plain.cells[i].state);
  }

  // Marks follow real movement; selection switch moves the flag;
  // same actor as player+selected merges into one mark.
  REQUIRE(instance->set_position(player.value(), WorldPosition{260.0, 0.0, 240.0})
              .ok());
  const std::vector<MinimapActorRef> refs2 = {
      MinimapActorRef{instance.get(), player.value(), true, true},
  };
  const MinimapSnapshot moved = build_minimap_snapshot(*pfx.partition, view, refs2);
  REQUIRE(moved.actors.size() == 1);
  REQUIRE(moved.actors[0].player);
  REQUIRE(moved.actors[0].selected);
  REQUIRE(moved.actors[0].position == WorldPosition{260.0, 0.0, 240.0});

  // Destroyed actor: no mark (panel reports it missing instead).
  instance->destroy_object(player.value());
  const MinimapSnapshot gone = build_minimap_snapshot(*pfx.partition, view, refs2);
  REQUIRE(gone.actors.empty());

  // Marker colors differ from every chunk-state color.
  const ChunkState states[] = {ChunkState::Unloaded, ChunkState::Loading,
                               ChunkState::Loaded, ChunkState::Unloading,
                               ChunkState::Failed};
  for (const ChunkState state : states) {
    REQUIRE_FALSE(chunk_state_color(state) == minimap_player_color());
    REQUIRE_FALSE(chunk_state_color(state) == minimap_selected_color());
  }
  REQUIRE_FALSE(minimap_player_color() == minimap_selected_color());
}

namespace {

struct EditorMinimapFixture {
  std::unique_ptr<wf::rhi::Device> device;
  std::unique_ptr<wf::Window> window;
  wf::rhi::SwapchainHandle swapchain = wf::rhi::kInvalidHandle;
  EditorApp app;
  wf::InputState input;
  std::uint32_t width = 1280;
  std::uint32_t height = 720;

  EditorMinimapFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
    wf::WindowDesc window_desc;
    window_desc.width = width;
    window_desc.height = height;
    auto win = wf::create_window(window_desc);
    REQUIRE(win.ok());
    window = std::move(win.value());
    auto sc = device->create_swapchain(*window, width, height);
    REQUIRE(sc.ok());
    swapchain = sc.value();
    REQUIRE(app.init(*device, device->swapchain_format(swapchain)).ok());
  }

  ~EditorMinimapFixture() {
    app.shutdown(*device);
    device->destroy_swapchain(swapchain);
  }

  void frame() {
    window->poll_events();
    input.begin_frame();
    const std::vector<wf::WindowEvent> events = window->drain_events();
    for (const wf::WindowEvent& event : events) input.apply(event);
    REQUIRE(app.frame(*device, events, input, width, height, 1.0f, 1.0f / 60.0f)
                .ok());
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i) frame();
  }

  wf::RenderedImage screenshot() {
    auto image = app.screenshot(*device, width, height);
    REQUIRE(image.ok());
    return std::move(image.value());
  }
};

bool pixel_matches(const wf::RenderedImage& image, float px, float py,
                   const MinimapColor& color, int tolerance = 24) {
  const auto x = static_cast<std::uint32_t>(px);
  const auto y = static_cast<std::uint32_t>(py);
  if (x >= image.width || y >= image.height) return false;
  const std::uint8_t* p = image.pixel(x, y);
  auto channel = [&](float c, std::uint8_t v) {
    return std::abs(static_cast<int>(v) - static_cast<int>(c * 255.0f)) <= tolerance;
  };
  return channel(color.r, p[0]) && channel(color.g, p[1]) && channel(color.b, p[2]);
}

}  // namespace

TEST_CASE("minimap panel renders real states and stays out of the viewport",
          "[integration][minimap]") {
  PartitionFixture pfx(std::make_unique<FailCoordSource>());
  pfx.settle();

  EditorMinimapFixture fx;
  fx.app.attach_minimap_partition(pfx.partition.get());
  fx.app.set_minimap_visible(true);
  fx.app.minimap_view().set_center(WorldPosition{250.0, 0.0, 250.0});
  fx.app.minimap_view().pixels_per_meter = 0.05;
  fx.frames(3);
  REQUIRE(fx.app.probe().minimap_visible);
  REQUIRE(fx.app.probe().minimap_canvas.valid);
  REQUIRE(fx.app.probe().viewport.valid);

  const wf::RenderedImage shown = fx.screenshot();
  const UiRect canvas = fx.app.probe().minimap_canvas;
  const MinimapView& view = fx.app.minimap_view();

  // Loaded chunk (0,0) center pixel is the Loaded color; Failed
  // chunk (2,0) center pixel is the Failed color. Colors pass
  // through the UI renderer's sRGB path, so compare by dominant
  // channel with generous tolerance.
  auto chunk_center_pixel = [&](ChunkCoord coord, const MinimapColor& expected) {
    float x0, y0, x1, y1;
    view.chunk_rect_px(coord, x0, y0, x1, y1);
    // Sample at the cell's quarter point: cell centers coincide
    // with load-center markers (the player center sits at chunk
    // (0,0)'s center) and radius circles.
    const float px = canvas.x + x0 + (x1 - x0) * 0.25f;
    const float py = canvas.y + y0 + (y1 - y0) * 0.25f;
    const auto ix = static_cast<std::uint32_t>(px);
    const auto iy = static_cast<std::uint32_t>(py);
    REQUIRE(ix < shown.width);
    REQUIRE(iy < shown.height);
    const std::uint8_t* p = shown.pixel(ix, iy);
    auto dominant = [&](int channel) {
      return p[channel] > p[(channel + 1) % 3] && p[channel] > p[(channel + 2) % 3] &&
             p[channel] > 90;
    };
    if (expected.g > expected.r && expected.g > expected.b) {
      const bool dom_g = dominant(1); REQUIRE(dom_g);
    } else if (expected.r > expected.g && expected.r > expected.b) {
      const bool dom_r = dominant(0); REQUIRE(dom_r);
    }
    (void)&pixel_matches;
  };
  chunk_center_pixel(ChunkCoord{0, 0}, chunk_state_color(ChunkState::Loaded));
  chunk_center_pixel(ChunkCoord{2, 0}, chunk_state_color(ChunkState::Failed));

  // Layer isolation: the minimap lives only in the editor UI
  // layer. (1) Viewport (world-layer) pixels outside the minimap
  // window are identical with the minimap shown or hidden.
  // (2) No minimap state color appears anywhere outside the
  // minimap window in the shown frame.
  const UiRect viewport = fx.app.probe().viewport;
  const UiRect mm_window = fx.app.probe().minimap_window;
  REQUIRE(mm_window.valid);
  fx.app.set_minimap_visible(false);
  fx.frames(2);
  const wf::RenderedImage hidden = fx.screenshot();
  const auto vx0 = static_cast<std::uint32_t>(viewport.x);
  const auto vy0 = static_cast<std::uint32_t>(viewport.y);
  const auto vx1 = static_cast<std::uint32_t>(viewport.x + viewport.width);
  const auto vy1 = static_cast<std::uint32_t>(viewport.y + viewport.height);
  std::size_t differing = 0;
  std::size_t compared = 0;
  for (std::uint32_t y = vy0; y < vy1 && y < shown.height; ++y) {
    for (std::uint32_t x = vx0; x < vx1 && x < shown.width; ++x) {
      if (mm_window.contains(static_cast<float>(x), static_cast<float>(y))) continue;
      ++compared;
      const std::uint8_t* a = shown.pixel(x, y);
      const std::uint8_t* b = hidden.pixel(x, y);
      if (a[0] != b[0] || a[1] != b[1] || a[2] != b[2]) ++differing;
    }
  }
  REQUIRE(compared > 10000);
  REQUIRE(differing == 0);

  auto is_state_color = [](const std::uint8_t* p) {
    // Failed red / Loaded green dominant signatures used by the
    // minimap (post-sRGB they stay strongly dominant).
    const bool red = p[0] > 150 && p[0] > p[1] + 60 && p[0] > p[2] + 60;
    const bool green = p[1] > 150 && p[1] > p[0] + 40 && p[1] > p[2] + 30;
    return red || green;
  };
  std::size_t leaked = 0;
  std::size_t inside = 0;
  for (std::uint32_t y = 0; y < shown.height; ++y) {
    for (std::uint32_t x = 0; x < shown.width; ++x) {
      if (!is_state_color(shown.pixel(x, y))) continue;
      if (mm_window.contains(static_cast<float>(x), static_cast<float>(y))) {
        ++inside;
      } else {
        ++leaked;
      }
    }
  }
  REQUIRE(inside > 100);
  REQUIRE(leaked == 0);
  REQUIRE(fx.device->validation_error_count() == 0);
}

TEST_CASE("minimap panel renders player and selected markers that track actors",
          "[integration][minimap]") {
  PartitionFixture pfx(std::make_unique<FailCoordSource>());
  pfx.settle();
  auto instance = WorldInstance::create("panel-marks", 7);
  auto player = instance->create_object(WorldPosition{250.0, 0.0, 250.0});
  auto selected = instance->create_object(WorldPosition{750.0, 0.0, 750.0});
  REQUIRE(player.ok());
  REQUIRE(selected.ok());

  EditorMinimapFixture fx;
  fx.app.attach_minimap_partition(pfx.partition.get());
  fx.app.attach_minimap_instance(instance.get());
  fx.app.set_minimap_player_actor(player.value());
  fx.app.set_minimap_selected_actor(selected.value());
  fx.app.set_minimap_visible(true);
  fx.app.minimap_view().set_center(WorldPosition{250.0, 0.0, 250.0});
  fx.app.minimap_view().pixels_per_meter = 0.05;
  fx.frames(3);
  REQUIRE(fx.app.minimap_snapshot().actors.size() == 2);

  const UiRect canvas = fx.app.probe().minimap_canvas;
  const MinimapView& view = fx.app.minimap_view();
  auto has_signature_near = [&](const wf::RenderedImage& image,
                                const WorldPosition& pos, int kind) {
    float mx, my;
    view.world_to_map(pos, mx, my);
    const int cx = static_cast<int>(canvas.x + mx);
    const int cy = static_cast<int>(canvas.y + my);
    for (int dy = -12; dy <= 12; ++dy) {
      for (int dx = -12; dx <= 12; ++dx) {
        const int x = cx + dx;
        const int y = cy + dy;
        if (x < 0 || y < 0 || x >= static_cast<int>(image.width) ||
            y >= static_cast<int>(image.height)) {
          continue;
        }
        const std::uint8_t* p =
            image.pixel(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
        // Cyan player diamond: g and b high, r low.
        const bool cyan = p[1] > 150 && p[2] > 150 && p[0] < 100;
        // Magenta selected ring: r and b high, g low.
        const bool magenta = p[0] > 150 && p[2] > 150 && p[1] < 120;
        if (kind == 0 && cyan) return true;
        if (kind == 1 && magenta) return true;
      }
    }
    return false;
  };

  const wf::RenderedImage shown = fx.screenshot();
  REQUIRE(has_signature_near(shown, WorldPosition{250.0, 0.0, 250.0}, 0));
  REQUIRE(has_signature_near(shown, WorldPosition{750.0, 0.0, 750.0}, 1));

  // Markers track real actor movement; the old spot loses its
  // signature and the state layer underneath is unchanged.
  REQUIRE(instance->set_position(player.value(), WorldPosition{1250.0, 0.0, 250.0})
              .ok());
  fx.frames(2);
  const wf::RenderedImage moved = fx.screenshot();
  REQUIRE(has_signature_near(moved, WorldPosition{1250.0, 0.0, 250.0}, 0));
  REQUIRE_FALSE(has_signature_near(moved, WorldPosition{250.0, 0.0, 250.0}, 0));
  REQUIRE(fx.device->validation_error_count() == 0);
}
