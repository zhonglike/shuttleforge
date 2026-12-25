// Generated-terrain software-render integration tests
// (2026-12-25). Downsampled heightfield mesh + material
// weight blend + river ribbons + vegetation cones +
// Fresnel water post pass over the CPU rasterizer.
// Simplified shading only: NOT formal assets, NOT the
// GPU image, real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <array>
#include <cmath>
#include <cstdint>

#include "weftforge/render/terrain_software_render.h"

using namespace wf;
using namespace wf::render;

namespace {
world::TerrainWorld small_world() {
  world::TerrainGenConfig cfg = terrain_render_world_config();
  cfg.nx = 64;
  cfg.nz = 64;
  cfg.hydraulic_droplets = 2000;
  cfg.thermal_iterations = 60;
  auto w = world::generate_terrain(cfg);
  REQUIRE(w.has_value());
  return *w;
}
std::array<float, world::kSurfaceMaterialCount> mat_only(
    world::SurfaceMaterial m) {
  std::array<float, world::kSurfaceMaterialCount> w{};
  w.fill(0.0f);
  w[static_cast<int>(m)] = 1.0f;
  return w;
}
std::array<float, world::kTerrainBiomeCount> biome_only(
    world::TerrainBiome b) {
  std::array<float, world::kTerrainBiomeCount> w{};
  w.fill(0.0f);
  w[static_cast<int>(b)] = 1.0f;
  return w;
}
}  // namespace

TEST_CASE("terrain material weight blend", "[terrain-render]") {
  using world::SurfaceMaterial;
  using world::TerrainBiome;
  const auto grass_biome = biome_only(TerrainBiome::Grassland);
  const PbrParams grass = blend_terrain_pbr(
      mat_only(SurfaceMaterial::Grass), grass_biome, 10.0f);
  const PbrParams snow = blend_terrain_pbr(
      mat_only(SurfaceMaterial::Snow), grass_biome, 120.0f);
  // Pure endpoints: snow far brighter and smoother.
  REQUIRE(snow.basecolor.x > grass.basecolor.x * 4.0f);
  REQUIRE(snow.roughness < grass.roughness);
  REQUIRE(grass.metallic == 0.0f);
  // Half/half mix lands between the endpoints.
  auto half = mat_only(SurfaceMaterial::Grass);
  half[static_cast<int>(SurfaceMaterial::Grass)] = 0.5f;
  half[static_cast<int>(SurfaceMaterial::Snow)] = 0.5f;
  const PbrParams mix = blend_terrain_pbr(half, grass_biome, 60.0f);
  REQUIRE(mix.basecolor.x > grass.basecolor.x);
  REQUIRE(mix.basecolor.x < snow.basecolor.x);
  // Snow display gamma amplifies a small snow weight
  // beyond the linear blend (declared approximation),
  // but zero snow weight stays zero-signal.
  auto quarter = mat_only(SurfaceMaterial::Rock);
  quarter[static_cast<int>(SurfaceMaterial::Rock)] = 0.75f;
  quarter[static_cast<int>(SurfaceMaterial::Snow)] = 0.25f;
  const PbrParams rock = blend_terrain_pbr(
      mat_only(SurfaceMaterial::Rock), grass_biome, 90.0f);
  const PbrParams q = blend_terrain_pbr(quarter, grass_biome, 90.0f);
  const float linear_x =
      0.75f * rock.basecolor.x + 0.25f * snow.basecolor.x;
  REQUIRE(q.basecolor.x > linear_x);
  // Zero weights fall back to soil, never NaN/black.
  std::array<float, world::kSurfaceMaterialCount> zero{};
  zero.fill(0.0f);
  const PbrParams fallback =
      blend_terrain_pbr(zero, grass_biome, 5.0f);
  REQUIRE(fallback.basecolor.x > 0.0f);
  REQUIRE(std::isfinite(fallback.basecolor.y));
  // Unnormalized weights renormalize to the same result.
  auto scaled = mat_only(SurfaceMaterial::Grass);
  scaled[static_cast<int>(SurfaceMaterial::Grass)] = 7.0f;
  const PbrParams scaled_p =
      blend_terrain_pbr(scaled, grass_biome, 10.0f);
  REQUIRE(scaled_p.basecolor.x == Catch::Approx(grass.basecolor.x));
  // Submerged terrain darkens toward deep teal.
  const PbrParams dry = blend_terrain_pbr(
      mat_only(SurfaceMaterial::Sand), grass_biome, 2.0f);
  const PbrParams wet = blend_terrain_pbr(
      mat_only(SurfaceMaterial::Sand),
      biome_only(TerrainBiome::Ocean), -18.0f);
  REQUIRE(wet.basecolor.x < dry.basecolor.x * 0.5f);
  REQUIRE(wet.basecolor.z > wet.basecolor.x);  // blue-green
  // Forest tint darkens grass vs grassland tint.
  const PbrParams forest = blend_terrain_pbr(
      mat_only(SurfaceMaterial::Grass),
      biome_only(TerrainBiome::Forest), 10.0f);
  REQUIRE(forest.basecolor.x < grass.basecolor.x);
}

TEST_CASE("terrain mesh build indices and stats",
          "[terrain-render]") {
  const world::TerrainWorld w = small_world();
  TerrainRenderConfig cfg;
  cfg.verts_per_axis = 32;
  cfg.vegetation_cap = 300;
  TerrainSoftwareScene scene;
  REQUIRE(build_terrain_software_scene(w, cfg, scene));
  REQUIRE(scene.stats.terrain_triangles == 31u * 31u * 2u);
  REQUIRE(scene.stats.river_triangles % 2u == 0u);
  REQUIRE(scene.stats.vegetation_triangles % 6u == 0u);
  REQUIRE(scene.stats.vegetation_instances <= 300u);
  REQUIRE(scene.stats.vegetation_scattered >=
          scene.stats.vegetation_instances);
  // Palette quantization: many materials, far fewer than
  // one per terrain triangle.
  REQUIRE(scene.mats.size() > 10u);
  REQUIRE(scene.mats.size() < scene.stats.terrain_triangles);
  REQUIRE(scene.stats.materials == scene.mats.size());
  std::uint64_t counted = 0;
  for (const SoftTriangle& t : scene.tris) {
    REQUIRE(t.material < scene.mats.size());
    for (int k = 0; k < 3; ++k) {
      REQUIRE(std::isfinite(t.v[k].x));
      REQUIRE(std::isfinite(t.v[k].y));
      REQUIRE(std::isfinite(t.v[k].z));
      const float nl = t.n[k].length();
      REQUIRE(nl > 0.9f);
      REQUIRE(nl < 1.1f);
    }
    ++counted;
  }
  REQUIRE(counted == scene.tris.size());
  // Terrain vertices stay inside the region footprint
  // (first terrain_triangles entries).
  for (std::uint64_t i = 0; i < scene.stats.terrain_triangles;
       ++i) {
    for (int k = 0; k < 3; ++k) {
      REQUIRE(scene.tris[i].v[k].x >= w.config.origin_x - 0.01f);
      REQUIRE(scene.tris[i].v[k].x <=
              w.config.origin_x + w.config.world_size_m + 0.01f);
      REQUIRE(scene.tris[i].v[k].z >= w.config.origin_z - 0.01f);
      REQUIRE(scene.tris[i].v[k].z <=
              w.config.origin_z + w.config.world_size_m + 0.01f);
    }
  }
  // Invalid inputs refuse instead of building garbage.
  TerrainRenderConfig bad = cfg;
  bad.verts_per_axis = 1;
  TerrainSoftwareScene empty_scene;
  REQUIRE_FALSE(build_terrain_software_scene(w, bad, empty_scene));
  const world::TerrainWorld empty_world;
  REQUIRE_FALSE(
      build_terrain_software_scene(empty_world, cfg, empty_scene));
  // River overlay off removes exactly the river triangles.
  TerrainRenderConfig no_river = cfg;
  no_river.river_overlay = false;
  TerrainSoftwareScene scene2;
  REQUIRE(build_terrain_software_scene(w, no_river, scene2));
  REQUIRE(scene2.stats.river_triangles == 0u);
  REQUIRE(scene.tris.size() - scene2.tris.size() ==
          scene.stats.river_triangles);
}

TEST_CASE("terrain camera projection and horizon",
          "[terrain-render]") {
  const TerrainRenderConfig cfg;
  const SoftCamera& cam = cfg.camera;
  Vec2 px;
  float depth = 0.0f;
  // Evidence-world peak (measured layout) is in frame.
  REQUIRE(project_terrain_point(cam, 960, 540,
                                Vec3{-82.0f, 161.0f, -608.0f}, px,
                                depth));
  REQUIRE(px.x > 0.0f);
  REQUIRE(px.x < 960.0f);
  REQUIRE(px.y > 0.0f);
  REQUIRE(px.y < 540.0f);
  REQUIRE(depth > 1000.0f);
  REQUIRE(depth < 3000.0f);
  // Horizon: a far point at camera height along the
  // horizontal forward axis projects above frame center
  // (camera pitches down) but still inside the frame --
  // horizon sits in the upper half, order 10-40% height.
  Vec3 fwd = (cam.look - cam.pos);
  fwd.y = 0.0f;
  fwd = fwd.normalized();
  const Vec3 horizon_pt = cam.pos + fwd * 20000.0f;
  REQUIRE(project_terrain_point(cam, 960, 540, horizon_pt, px,
                                depth));
  REQUIRE(px.y > 0.0f);
  REQUIRE(px.y < 270.0f);
  REQUIRE(std::abs(px.x - 480.0f) < 60.0f);
  // Behind the camera refuses.
  const Vec3 behind = cam.pos - fwd * 100.0f;
  REQUIRE_FALSE(
      project_terrain_point(cam, 960, 540, behind, px, depth));
  // Sea-level point near the SE coast is in frame and
  // below the horizon line.
  Vec2 coast_px;
  REQUIRE(project_terrain_point(cam, 960, 540,
                                Vec3{700.0f, 0.0f, 500.0f},
                                coast_px, depth));
  REQUIRE(coast_px.y > px.y);
}

TEST_CASE("terrain render water pass and determinism",
          "[terrain-render]") {
  const world::TerrainWorld w = small_world();
  TerrainRenderConfig cfg;
  cfg.verts_per_axis = 48;
  cfg.vegetation_cap = 200;
  cfg.shadow_resolution = 512;
  TerrainRenderStats stats;
  const SoftImage wet =
      render_terrain_software(w, cfg, 160, 90, false, &stats);
  REQUIRE(wet.width == 160);
  REQUIRE(wet.height == 90);
  REQUIRE(stats.water_coverage > 0.02f);
  REQUIRE(stats.water_coverage < 0.95f);
  REQUIRE(stats.soft.triangles ==
          stats.terrain_triangles + stats.river_triangles +
              stats.vegetation_triangles + 2u);  // + seabed skirt
  REQUIRE(stats.soft.shadow_valid);
  REQUIRE(stats.soft.shadow_texel_world_m > 0.5f);
  // Water off changes the frame (the pass does work).
  TerrainRenderConfig dry_cfg = cfg;
  dry_cfg.water = false;
  TerrainRenderStats dry_stats;
  const SoftImage dry = render_terrain_software(
      w, dry_cfg, 160, 90, false, &dry_stats);
  REQUIRE(dry_stats.water_pixels == 0u);
  REQUIRE(dry.rgb != wet.rgb);
  // Deterministic double render, byte-identical.
  const SoftImage wet2 =
      render_terrain_software(w, cfg, 160, 90, false, nullptr);
  REQUIRE(wet2.rgb == wet.rgb);
  REQUIRE(wet2.fnv1a() == wet.fnv1a());
  // SSAA path returns the requested size.
  const SoftImage ssaa =
      render_terrain_software(w, cfg, 160, 90, true, nullptr);
  REQUIRE(ssaa.width == 160);
  REQUIRE(ssaa.height == 90);
  // Environment: ridge off, fog rescaled, sun up at 10.2h.
  const SoftEnvironment env = terrain_render_environment(cfg);
  REQUIRE_FALSE(env.distant_ridge);
  REQUIRE(env.fog_end_m > env.fog_start_m);
  REQUIRE(env.sun_elevation_deg > 20.0f);
}
