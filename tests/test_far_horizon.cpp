#include "catch_amalgamated.hpp"

#include <cmath>
#include <map>

#include "weftforge/render/far_horizon.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"

using namespace wf::far_horizon;
using wf::world::ChunkContent;
using wf::world::ChunkCoord;
using wf::world::GeneratedObject;
using wf::world::WorldPartition;
using wf::world::WorldPosition;

namespace {

// Synthetic chunk with a smooth hill heightfield and one object of
// each kind, so LOD behavior is deterministic and inspectable.
ChunkContent synthetic_chunk(ChunkCoord coord) {
  ChunkContent content;
  content.coord = coord;
  const WorldPosition origin = wf::world::chunk_origin(coord);
  for (int gz = 0; gz < wf::world::kHeightGridSize; ++gz) {
    for (int gx = 0; gx < wf::world::kHeightGridSize; ++gx) {
      const double wx = origin.x + gx * 31.25;
      const double wz = origin.z + gz * 31.25;
      const float h = static_cast<float>(20.0 + 10.0 * std::sin(wx / 180.0) *
                                                     std::cos(wz / 220.0) +
                                         4.0 * std::sin((wx + wz) / 90.0));
      content.height_grid.push_back(h);
    }
  }
  const char* kinds[] = {"tree", "rock", "structure", "prop"};
  for (int i = 0; i < 4; ++i) {
    GeneratedObject object;
    object.position = WorldPosition{origin.x + 100.0 + i * 80.0, 0.0, origin.z + 200.0};
    object.kind = kinds[i];
    object.state["kind"] = kinds[i];
    object.state["variant"] = "1";
    content.objects.push_back(object);
  }
  content.byte_size = 4096;
  return content;
}

std::uint32_t expected_terrain_triangles(LodTier tier) {
  const int step = 1 << static_cast<int>(tier);
  const int points = 16 / step + 1;
  const std::uint32_t grid = static_cast<std::uint32_t>((points - 1) * (points - 1) * 2);
  const std::uint32_t skirt = static_cast<std::uint32_t>(4 * (points - 1) * 2);
  return grid + skirt;
}

float vertex_height_at(const FarMeshData& mesh, float x, float z) {
  for (const wf::Vertex& v : mesh.vertices) {
    if (std::abs(v.position[0] - x) < 0.01f && std::abs(v.position[2] - z) < 0.01f) {
      return v.position[1];
    }
  }
  return -1.0e9f;
}

class SyntheticSource final : public wf::world::IChunkContentSource {
 public:
  wf::Result<ChunkContent> load(ChunkCoord coord) override { return synthetic_chunk(coord); }
  std::vector<ChunkCoord> dependencies(ChunkCoord) const override { return {}; }
};

void settle(wf::JobSystem& jobs, WorldPartition& partition) {
  // WORLD-B-A01: accumulate loop outcomes, assert once.
  bool waits_idle = true;
  bool quiescent = false;
  for (int round = 0; round < 40; ++round) {
    waits_idle = jobs.wait_idle(60.0) && waits_idle;
    partition.poll_completions();
    if (partition.stats().loading == 0) {
      quiescent = true;
      break;
    }
  }
  REQUIRE(waits_idle);
  REQUIRE(quiescent);
}

struct RenderFixture {
  std::unique_ptr<wf::rhi::Device> device;
  wf::Renderer renderer;
  RenderFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
    REQUIRE(renderer.init(*device, wf::rhi::Format::R8G8B8A8_SRGB).ok());
  }
  ~RenderFixture() { renderer.shutdown(*device); }
};

double coverage_ratio(const wf::RenderedImage& image) {
  const std::uint8_t* clear = image.pixel(1, 1);
  std::size_t covered = 0;
  const std::size_t total = static_cast<std::size_t>(image.width) * image.height;
  for (std::size_t i = 0; i < total; ++i) {
    const std::uint8_t* p = &image.rgba[i * 4];
    const int diff = std::abs(static_cast<int>(p[0]) - clear[0]) +
                     std::abs(static_cast<int>(p[1]) - clear[1]) +
                     std::abs(static_cast<int>(p[2]) - clear[2]);
    if (diff > 24) ++covered;
  }
  return static_cast<double>(covered) / static_cast<double>(total);
}

wf::Camera camera_looking(const wf::Vec3& cam, const wf::Vec3& target) {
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

}  // namespace

TEST_CASE("screen-space importance drives tier selection with hysteresis",
          "[unit][world][far_horizon]") {
  FarHorizonConfig config;
  const double near_px = screen_space_importance(300.0, 0.785f, 1080);
  const double mid_px = screen_space_importance(2500.0, 0.785f, 1080);
  const double far_px = screen_space_importance(20000.0, 0.785f, 1080);
  REQUIRE(near_px > mid_px);
  REQUIRE(mid_px > far_px);
  REQUIRE(choose_tier(near_px, std::nullopt, config).tier == LodTier::L0);
  REQUIRE(choose_tier(far_px, std::nullopt, config).tier == LodTier::L3);

  // Hysteresis: importance just below the L1/L2 boundary keeps L1
  // when the previous tier was L1, and stays L2 when previous was L2.
  const double boundary = config.l1_min_importance_px;
  REQUIRE(choose_tier(boundary * 0.95, LodTier::L1, config).tier == LodTier::L1);
  REQUIRE(choose_tier(boundary * 0.95, LodTier::L2, config).tier == LodTier::L2);
  REQUIRE(choose_tier(boundary * 0.80, LodTier::L1, config).tier == LodTier::L2);

  // Morph: at the boundary the finer tier starts on the coarser
  // surface (morph 0) and reaches its exact surface across the band.
  REQUIRE(choose_tier(boundary, std::nullopt, config).morph == Catch::Approx(0.0).margin(0.01));
  REQUIRE(choose_tier(boundary * 1.30, std::nullopt, config).morph ==
          Catch::Approx(1.0).margin(0.01));
}

TEST_CASE("LOD terrain meshes come from real chunk heights with exact counts",
          "[unit][world][far_horizon]") {
  FarHorizonConfig config;
  const ChunkContent content = synthetic_chunk(ChunkCoord{0, 0});
  std::uint32_t previous = UINT32_MAX;
  for (LodTier tier : {LodTier::L0, LodTier::L1, LodTier::L2, LodTier::L3}) {
    const FarMeshData mesh = build_terrain_mesh(content, tier, 1.0, config);
    REQUIRE(mesh.triangle_count() == expected_terrain_triangles(tier));
    REQUIRE(mesh.triangle_count() < previous);
    previous = mesh.triangle_count();
    // Vertex heights equal the chunk's own height samples at morph 1.
    const int step = 1 << static_cast<int>(tier);
    const float expected = sample_height(content, step * 31.25, step * 31.25);
    REQUIRE(vertex_height_at(mesh, static_cast<float>(step * 31.25),
                             static_cast<float>(step * 31.25)) ==
            Catch::Approx(expected).margin(0.001));
  }
}

TEST_CASE("geomorph endpoints match coarse and fine surfaces", "[unit][world][far_horizon]") {
  FarHorizonConfig config;
  const ChunkContent content = synthetic_chunk(ChunkCoord{2, -1});
  const FarMeshData coarse_surface = build_terrain_mesh(content, LodTier::L2, 0.0, config);
  const FarMeshData fine_surface = build_terrain_mesh(content, LodTier::L2, 1.0, config);
  // At shared lattice points (multiples of the coarse step), morph 0
  // and morph 1 agree exactly: switching resolution cannot pop.
  for (float x : {0.0f, 250.0f, 500.0f}) {
    for (float z : {0.0f, 250.0f, 500.0f}) {
      REQUIRE(vertex_height_at(coarse_surface, x, z) ==
              Catch::Approx(vertex_height_at(fine_surface, x, z)).margin(0.001));
    }
  }
  // Between lattice points morph 0 follows the coarse bilinear surface.
  const float coarse_mid = vertex_height_at(coarse_surface, 125.0f, 125.0f);
  REQUIRE(coarse_mid ==
          Catch::Approx(sample_height_coarse(content, 125.0, 125.0, 8)).margin(0.001));
  const float fine_mid = vertex_height_at(fine_surface, 125.0f, 125.0f);
  REQUIRE(fine_mid == Catch::Approx(sample_height(content, 125.0, 125.0)).margin(0.001));
}

TEST_CASE("adjacent chunks share border heights at the same tier",
          "[unit][world][far_horizon]") {
  FarHorizonConfig config;
  const FarMeshData west = build_terrain_mesh(synthetic_chunk(ChunkCoord{0, 0}), LodTier::L1, 1.0,
                                              config);
  const FarMeshData east = build_terrain_mesh(synthetic_chunk(ChunkCoord{1, 0}), LodTier::L1, 1.0,
                                              config);
  for (float z : {0.0f, 125.0f, 250.0f, 375.0f, 500.0f}) {
    REQUIRE(vertex_height_at(west, 500.0f, z) ==
            Catch::Approx(vertex_height_at(east, 0.0f, z)).margin(0.001));
  }
}

TEST_CASE("far tiers cull small object kinds", "[unit][world][far_horizon]") {
  const ChunkContent content = synthetic_chunk(ChunkCoord{0, 0});
  const auto l0 = build_object_meshes(content, LodTier::L0);
  REQUIRE(l0.count("tree") == 1);
  REQUIRE(l0.count("rock") == 1);
  REQUIRE(l0.count("structure") == 1);
  REQUIRE(l0.count("prop") == 1);
  const auto l1 = build_object_meshes(content, LodTier::L1);
  REQUIRE(l1.count("tree") == 1);
  REQUIRE(l1.count("structure") == 1);
  REQUIRE(l1.count("rock") == 0);
  REQUIRE(l1.count("prop") == 0);
  const auto l3 = build_object_meshes(content, LodTier::L3);
  REQUIRE(l3.size() == 1);
  REQUIRE(l3.count("structure") == 1);
  REQUIRE(l3.at("structure").triangle_count() == 12);  // one proxy box
}

TEST_CASE("frustum and occlusion culling reject invisible chunks",
          "[unit][world][far_horizon]") {
  const wf::Camera camera = camera_looking(wf::Vec3{250, 100, 250}, wf::Vec3{250, 20, 2000});
  const wf::Mat4 vp = camera.projection_matrix(16.0f / 9.0f) * camera.view_matrix();
  const Frustum frustum = frustum_from_view_projection(vp);
  REQUIRE(aabb_visible(frustum, wf::Vec3{0, 0, 1000}, wf::Vec3{500, 50, 1500}));
  REQUIRE_FALSE(aabb_visible(frustum, wf::Vec3{0, 0, -3000}, wf::Vec3{500, 50, -2500}));

  // Heightfield occlusion: a near ridge profile (high elevation
  // angles across the center columns) occludes a lower far profile
  // in the same columns, but not a far profile in other columns or
  // one rising above the ridge.
  ScreenOccluder occluder;
  occluder.clear();
  std::vector<OcclusionPoint> ridge;
  for (float x = -0.4f; x <= 0.4f; x += 0.05f) {
    ridge.push_back(OcclusionPoint{x, 0.10f, 800.0f});
  }
  occluder.add_occluder(ridge);
  std::vector<OcclusionPoint> behind;
  for (float x = -0.2f; x <= 0.2f; x += 0.05f) {
    behind.push_back(OcclusionPoint{x, 0.02f, 1800.0f});
  }
  REQUIRE(occluder.is_occluded(behind));
  std::vector<OcclusionPoint> taller;
  for (float x = -0.2f; x <= 0.2f; x += 0.05f) {
    taller.push_back(OcclusionPoint{x, 0.20f, 1800.0f});
  }
  REQUIRE_FALSE(occluder.is_occluded(taller));
  std::vector<OcclusionPoint> offset;
  for (float x = 0.6f; x <= 0.9f; x += 0.05f) {
    offset.push_back(OcclusionPoint{x, 0.02f, 1800.0f});
  }
  REQUIRE_FALSE(occluder.is_occluded(offset));
  // project_aabb still rejects behind-camera boxes.
  float min_x, min_y, max_x, max_y;
  REQUIRE(project_aabb(vp, wf::Vec3{0, 0, 1000}, wf::Vec3{500, 80, 1500}, min_x, min_y, max_x,
                       max_y));
}

TEST_CASE("far horizon renders streamed chunks with tier statistics",
          "[integration][world][far_horizon]") {
  RenderFixture fixture;
  wf::JobSystem jobs(2);
  jobs.start();
  SyntheticSource source;
  wf::world::PartitionConfig config;
  config.max_loaded_chunks = 512;
  WorldPartition partition(jobs, source, config);
  wf::world::LoadCenter center;
  center.id = 1;
  center.position = WorldPosition{250, 0, 250};
  center.radius_m = 6000.0;
  center.priority = 80;
  partition.set_load_centers({center});
  partition.update();
  settle(jobs, partition);
  REQUIRE(partition.stats().loaded > 50);

  wf::world::FloatingOrigin origin;
  origin.snap_to(WorldPosition{250, 0, 250});
  FarHorizonSystem system;
  const wf::Camera camera = camera_looking(wf::Vec3{250, 350, 250}, wf::Vec3{3000, 20, 3000});
  wf::Scene& scene = system.sync(*fixture.device, partition, origin, camera, 480, 270);
  const FarHorizonStats& stats = system.stats();
  REQUIRE(stats.visible_chunks > 0);
  REQUIRE(stats.total_triangles > 0);
  REQUIRE(stats.draw_calls >= stats.visible_chunks);
  std::size_t tier_sum = 0;
  std::uint64_t triangle_sum = 0;
  for (int i = 0; i < 4; ++i) {
    tier_sum += stats.tier_chunks[i];
    triangle_sum += stats.tier_triangles[i];
  }
  REQUIRE(tier_sum == stats.visible_chunks);
  REQUIRE(triangle_sum == stats.total_triangles);
  // Near and far tiers coexist in one view.
  REQUIRE(stats.tier_chunks[0] + stats.tier_chunks[1] > 0);
  REQUIRE(stats.tier_chunks[2] + stats.tier_chunks[3] > 0);

  auto image = fixture.renderer.render_offscreen(*fixture.device, scene, camera, 480, 270);
  REQUIRE(image.ok());
  REQUIRE(coverage_ratio(image.value()) > 0.05);
  REQUIRE(fixture.device->validation_error_count() == 0);
  system.shutdown(*fixture.device);
  jobs.stop();
}

TEST_CASE("horizon model culls chunks beyond the visual horizon",
          "[integration][world][far_horizon]") {
  struct ShortHorizon final : IHorizonModel {
    double horizon_distance_m(double) const override { return 2500.0; }
    double curvature_drop_m(double distance) const override {
      return distance * distance / 12742000.0;  // earth-like drop
    }
  };
  RenderFixture fixture;
  wf::JobSystem jobs(2);
  jobs.start();
  SyntheticSource source;
  wf::world::PartitionConfig config;
  config.max_loaded_chunks = 512;
  WorldPartition partition(jobs, source, config);
  wf::world::LoadCenter center;
  center.id = 1;
  center.position = WorldPosition{250, 0, 250};
  center.radius_m = 6000.0;
  partition.set_load_centers({center});
  partition.update();
  settle(jobs, partition);

  FarHorizonConfig far_config;
  far_config.horizon = std::make_shared<ShortHorizon>();
  FarHorizonSystem system(far_config);
  wf::world::FloatingOrigin origin;
  origin.snap_to(WorldPosition{250, 0, 250});
  const wf::Camera camera = camera_looking(wf::Vec3{250, 200, 250}, wf::Vec3{4000, 20, 4000});
  system.sync(*fixture.device, partition, origin, camera, 480, 270);
  REQUIRE(system.stats().culled_horizon > 0);
  REQUIRE(system.stats().visible_chunks > 0);
  system.shutdown(*fixture.device);
  jobs.stop();
}

TEST_CASE("transition sequence keeps terrain coverage without holes",
          "[integration][world][far_horizon]") {
  RenderFixture fixture;
  wf::JobSystem jobs(2);
  jobs.start();
  SyntheticSource source;
  wf::world::PartitionConfig config;
  config.max_loaded_chunks = 512;
  WorldPartition partition(jobs, source, config);
  wf::world::LoadCenter center;
  center.id = 1;
  center.position = WorldPosition{250, 0, 250};
  center.radius_m = 6000.0;
  partition.set_load_centers({center});
  partition.update();
  settle(jobs, partition);

  FarHorizonSystem system;
  wf::world::FloatingOrigin origin;
  origin.snap_to(WorldPosition{250, 0, 250});
  std::uint64_t previous_triangles = UINT64_MAX;
  for (int step = 0; step < 5; ++step) {
    const float x = 250.0f + step * 600.0f;
    const wf::Camera camera = camera_looking(wf::Vec3{x, 220, 250}, wf::Vec3{x + 1600, 30, 1600});
    wf::Scene& scene = system.sync(*fixture.device, partition, origin, camera, 480, 270);
    auto image = fixture.renderer.render_offscreen(*fixture.device, scene, camera, 480, 270);
    REQUIRE(image.ok());
    const double coverage = coverage_ratio(image.value());
    INFO("step=" << step << " coverage=" << coverage);
    REQUIRE(coverage > 0.05);  // terrain never vanishes mid-transition
    REQUIRE(system.stats().total_triangles <= previous_triangles + 20000);
    previous_triangles = system.stats().total_triangles;
  }
  REQUIRE(fixture.device->validation_error_count() == 0);
  system.shutdown(*fixture.device);
  jobs.stop();
}
