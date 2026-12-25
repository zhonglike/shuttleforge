// Generated-terrain Vulkan mesh/shader-generation tests
// (2026-12-25). Indexed downsampled mesh with material
// weight attributes, terrain/sky/water GLSL generation
// with declared descriptor bindings + IO locations for
// SPIR-V reflection reconcile, and the Vulkan
// view-projection conventions. Pipeline execution on the
// llvmpipe SOFTWARE device is exercised by
// tools/vulkan_terrain_render.cpp, not here; real GPU
// NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdint>
#include <string>

#include "weftforge/render/terrain_vulkan.h"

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
bool contains(const std::string& hay, const std::string& needle) {
  return hay.find(needle) != std::string::npos;
}
}  // namespace

TEST_CASE("terrain vulkan mesh grid indices and weights",
          "[terrain_vulkan]") {
  const world::TerrainWorld w = small_world();
  TerrainVkMesh mesh;
  REQUIRE(build_terrain_vulkan_mesh(w, 96, mesh));
  REQUIRE(mesh.vertices.size() == 96u * 96u);
  REQUIRE(mesh.indices.size() == 95u * 95u * 6u);
  REQUIRE(mesh.vertex_spacing_m ==
          Catch::Approx(w.config.world_size_m / 95.0f));
  for (std::uint32_t idx : mesh.indices)
    REQUIRE(idx < mesh.vertices.size());
  // Corner vertex sits on the region origin; weights are a
  // partition of unity (bilinear of normalized data).
  const TerrainVkVertex& c0 = mesh.vertices.front();
  REQUIRE(c0.pos[0] == Catch::Approx(w.config.origin_x));
  REQUIRE(c0.pos[2] == Catch::Approx(w.config.origin_z));
  REQUIRE(c0.uv[0] == 0.0f);
  REQUIRE(c0.uv[1] == 0.0f);
  for (const TerrainVkVertex& v : mesh.vertices) {
    const float sum =
        v.mat0[0] + v.mat0[1] + v.mat0[2] + v.mat0[3] + v.mat1[0];
    REQUIRE(sum == Catch::Approx(1.0f).margin(0.02f));
    const float nlen = std::sqrt(v.normal[0] * v.normal[0] +
                                 v.normal[1] * v.normal[1] +
                                 v.normal[2] * v.normal[2]);
    REQUIRE(nlen == Catch::Approx(1.0f).margin(1e-4f));
    REQUIRE(v.normal[1] > 0.0f);
    REQUIRE(v.mat1[1] ==
            Catch::Approx(v.pos[1] - w.config.sea_level_m));
    REQUIRE(v.tint[3] == 1.0f);
  }
  // Deterministic rebuild.
  TerrainVkMesh again;
  REQUIRE(build_terrain_vulkan_mesh(w, 96, again));
  REQUIRE(again.indices == mesh.indices);
  REQUIRE(again.vertices[1234].pos[1] ==
          mesh.vertices[1234].pos[1]);
  // Invalid resolution rejected, output cleared.
  REQUIRE_FALSE(build_terrain_vulkan_mesh(w, 1, mesh));
  REQUIRE(mesh.vertices.empty());
}

TEST_CASE("terrain vulkan shader generation interface",
          "[terrain_vulkan]") {
  const TerrainVkShaders s = generate_terrain_vulkan_shaders();
  // Descriptor placement: draw set 0, frame set 1, no
  // cross-stage conflict (the probe's set0/set0 lesson).
  REQUIRE(validate_descriptor_compatibility(
              s.terrain_vert.bindings, s.terrain_frag.bindings)
              .empty());
  REQUIRE(validate_descriptor_compatibility(
              s.water_vert.bindings, s.water_frag.bindings)
              .empty());
  REQUIRE(contains(s.terrain_vert.glsl,
                   "layout(set = 0, binding = 0) uniform "
                   "WfTerrainDraw"));
  REQUIRE(contains(s.terrain_frag.glsl,
                   "layout(set = 1, binding = 0) uniform "
                   "WfTerrainFrame"));
  // Attribute locations match TerrainVkVertex layout.
  REQUIRE(contains(s.terrain_vert.glsl,
                   "layout(location = 3) in vec4 a_mat0;"));
  REQUIRE(contains(s.terrain_vert.glsl,
                   "layout(location = 5) in vec4 a_tint;"));
  REQUIRE(sizeof(TerrainVkVertex) == 80);
  // Fragment carries the five-layer blend + declared
  // no-shadow simplification.
  REQUIRE(contains(s.terrain_frag.glsl, "kAlbedo[5]"));
  REQUIRE(contains(s.terrain_frag.glsl, "visibility = 1"));
  REQUIRE(contains(s.water_frag.glsl, "alpha"));
  REQUIRE(contains(s.sky_vert.glsl, "gl_VertexIndex"));
  // Every stage declares locations for reflection reconcile;
  // sky vertex has no descriptors.
  REQUIRE(s.sky_vert.bindings.empty());
  REQUIRE(s.terrain_vert.locations.size() == 12);
  REQUIRE(s.terrain_frag.locations.size() == 7);
  // Generation is deterministic.
  const TerrainVkShaders s2 = generate_terrain_vulkan_shaders();
  REQUIRE(s2.terrain_frag.glsl == s.terrain_frag.glsl);
  REQUIRE(s2.sky_frag.glsl == s.sky_frag.glsl);
}

TEST_CASE("terrain vulkan view projection conventions",
          "[terrain_vulkan]") {
  const TerrainRenderConfig cfg;
  const float aspect = 640.0f / 360.0f;
  const TerrainVkMat4 vp =
      make_terrain_view_proj(cfg.camera, aspect, 5.0f, 8000.0f);
  float w = 0.0f;
  // Look target projects to NDC center, depth in (0,1).
  const Vec3 center = terrain_vk_project(vp, cfg.camera.look, w);
  REQUIRE(w > 0.0f);
  REQUIRE(center.x == Catch::Approx(0.0f).margin(1e-4f));
  REQUIRE(center.y == Catch::Approx(0.0f).margin(1e-4f));
  REQUIRE(center.z > 0.0f);
  REQUIRE(center.z < 1.0f);
  // A point above the look target has negative NDC y
  // (Vulkan framebuffer y down).
  const Vec3 above = terrain_vk_project(
      vp, cfg.camera.look + Vec3{0, 100, 0}, w);
  REQUIRE(above.y < center.y);
  // Nearer point along the view axis has smaller depth.
  const Vec3 fwd = (cfg.camera.look - cfg.camera.pos).normalized();
  const Vec3 near_pt =
      terrain_vk_project(vp, cfg.camera.pos + fwd * 100.0f, w);
  const Vec3 far_pt =
      terrain_vk_project(vp, cfg.camera.pos + fwd * 3000.0f, w);
  REQUIRE(near_pt.z < far_pt.z);
  REQUIRE(near_pt.z > 0.0f);
  REQUIRE(far_pt.z < 1.0f);
  // Frame uniforms mirror the environment.
  const SoftEnvironment env = terrain_render_environment(cfg);
  const TerrainVkFrameUniforms u =
      make_terrain_frame_uniforms(cfg.camera, env, aspect, 0.0f);
  REQUIRE(u.sun_dir_elev[3] ==
          Catch::Approx(env.sun_elevation_deg));
  REQUIRE(u.fog_params[0] == Catch::Approx(cfg.fog_start_m));
  REQUIRE(u.fog_params[2] ==
          Catch::Approx(std::pow(2.0f, env.exposure_ev)));
  REQUIRE(u.cam_right_aspect[3] == Catch::Approx(aspect));
}
