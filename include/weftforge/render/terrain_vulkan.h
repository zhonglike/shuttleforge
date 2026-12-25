#pragma once

// Shuttleforge generated-terrain Vulkan shader/mesh layer
// (2026-12-25): the terrain_gen data layer rendered through
// real Vulkan pipelines (tools/vulkan_terrain_render.cpp)
// instead of the CPU software rasterizer
// (terrain_software_render.h). This header is the shared,
// testable part: downsampled indexed mesh building with
// material-weight vertex attributes, GLSL generation for
// terrain/sky/water stages, and the Vulkan view-projection
// matrix (Y-flipped, depth 0..1).
//
// Shading deliberately mirrors the CPU reference so the two
// frames can be compared pixel-wise at the same camera:
// same layer albedos/roughness, snow-weight display gamma,
// slope rock boost, biome tint (terrain_biome_tint), GGX
// direct sun + hemisphere ambient + sky reflection approx,
// linear distance fog, ACES approx + exact sRGB piecewise.
// Declared differences from the CPU frame: NO shadow map
// (visibility = 1; CPU uses single-cascade PCF), no
// vegetation cones / river ribbons, water is a blended
// plane (CPU is a depth-tested post pass with shoreline
// foam), no SSAA, per-vertex weights interpolated (CPU
// blends per-triangle centroid into a quantized palette).
//
// Scope honesty: on this VM the only Vulkan device is
// llvmpipe/lavapipe, a CPU SOFTWARE rasterizer. Executing
// these pipelines proves the API path, descriptor layout
// and shader interfaces; it proves nothing about real-GPU
// performance or image quality. Real GPU NOT_VERIFIED,
// carrier 0/4, template 0/7, READY NONE unchanged.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/render/shader_stages.h"
#include "weftforge/render/terrain_software_render.h"

namespace wf::render {

// Interleaved terrain vertex, 20 floats / 80 bytes.
// Attribute locations (must match generated GLSL):
//   0 a_pos vec3, 1 a_normal vec3, 2 a_uv vec2,
//   3 a_mat0 vec4 (grass, soil, rock, sand weights),
//   4 a_mat1 vec4 (snow weight, elev_m, 0, 0),
//   5 a_tint vec4 (biome tint rgb, 1)
struct TerrainVkVertex {
  float pos[3];
  float normal[3];
  float uv[2];
  float mat0[4];
  float mat1[4];
  float tint[4];
};
static_assert(sizeof(TerrainVkVertex) == 80,
              "terrain vertex layout is part of the shader ABI");
static_assert(offsetof(TerrainVkVertex, normal) == 12 &&
                  offsetof(TerrainVkVertex, uv) == 24 &&
                  offsetof(TerrainVkVertex, mat0) == 32 &&
                  offsetof(TerrainVkVertex, mat1) == 48 &&
                  offsetof(TerrainVkVertex, tint) == 64,
              "terrain attribute offsets match GLSL locations");

struct TerrainVkMesh {
  std::vector<TerrainVkVertex> vertices;
  std::vector<std::uint32_t> indices;
  int verts_per_axis = 0;
  float vertex_spacing_m = 0.0f;
};

// Downsampled indexed grid over the terrain region.
// Material/biome weights are bilinear samples of the data
// layer; normals come from the downsampled grid (same
// construction as build_terrain_software_scene, but kept
// as vertices+indices with per-vertex weights instead of
// expanded triangles with centroid palette materials).
// Returns false on an empty world or verts_per_axis < 2.
inline bool build_terrain_vulkan_mesh(
    const world::TerrainWorld& world, int verts_per_axis,
    TerrainVkMesh& out) {
  using namespace terrain_render_detail;
  out = TerrainVkMesh{};
  const int nx = world.nx();
  const int nz = world.nz();
  const int n = verts_per_axis;
  if (nx < 2 || nz < 2 || n < 2 || world.heights.empty())
    return false;
  const float sea = world.config.sea_level_m;
  const float size = world.config.world_size_m;
  const float ox = world.config.origin_x;
  const float oz = world.config.origin_z;
  const float vstep = size / static_cast<float>(n - 1);
  out.verts_per_axis = n;
  out.vertex_spacing_m = vstep;
  out.vertices.resize(static_cast<std::size_t>(n) * n);
  auto sample_h = [&](float fx, float fz) {
    return bilinear(world.heights, nx, nz, fx, fz);
  };
  for (int j = 0; j < n; ++j)
    for (int i = 0; i < n; ++i) {
      const float fx = static_cast<float>(i) * (nx - 1) / (n - 1);
      const float fz = static_cast<float>(j) * (nz - 1) / (n - 1);
      TerrainVkVertex& v =
          out.vertices[static_cast<std::size_t>(j) * n + i];
      const float h = sample_h(fx, fz);
      v.pos[0] = ox + i * vstep;
      v.pos[1] = h;
      v.pos[2] = oz + j * vstep;
      v.uv[0] = static_cast<float>(i) / (n - 1);
      v.uv[1] = static_cast<float>(j) / (n - 1);
      std::array<float, world::kSurfaceMaterialCount> mw{};
      for (int c = 0; c < world::kSurfaceMaterialCount; ++c)
        mw[c] = bilinear_strided(world.material_weights, nx, nz,
                                 world::kSurfaceMaterialCount, c,
                                 fx, fz);
      v.mat0[0] = mw[0];  // Grass
      v.mat0[1] = mw[1];  // Soil
      v.mat0[2] = mw[2];  // Rock
      v.mat0[3] = mw[3];  // Sand
      v.mat1[0] = mw[4];  // Snow
      v.mat1[1] = h - sea;
      v.mat1[2] = 0.0f;
      v.mat1[3] = 0.0f;
      std::array<float, world::kTerrainBiomeCount> bw{};
      for (int c = 0; c < world::kTerrainBiomeCount; ++c)
        bw[c] = bilinear_strided(world.biome_weights, nx, nz,
                                 world::kTerrainBiomeCount, c, fx,
                                 fz);
      const Vec3 tint = terrain_biome_tint(bw);
      v.tint[0] = tint.x;
      v.tint[1] = tint.y;
      v.tint[2] = tint.z;
      v.tint[3] = 1.0f;
    }
  for (int j = 0; j < n; ++j)
    for (int i = 0; i < n; ++i) {
      auto h = [&](int ii, int jj) {
        ii = std::clamp(ii, 0, n - 1);
        jj = std::clamp(jj, 0, n - 1);
        return out.vertices[static_cast<std::size_t>(jj) * n + ii]
            .pos[1];
      };
      const float dhdx = (h(i + 1, j) - h(i - 1, j)) /
                         ((i == 0 || i == n - 1) ? vstep
                                                  : 2.0f * vstep);
      const float dhdz = (h(i, j + 1) - h(i, j - 1)) /
                         ((j == 0 || j == n - 1) ? vstep
                                                  : 2.0f * vstep);
      const Vec3 nrm = Vec3{-dhdx, 1.0f, -dhdz}.normalized();
      TerrainVkVertex& v =
          out.vertices[static_cast<std::size_t>(j) * n + i];
      v.normal[0] = nrm.x;
      v.normal[1] = nrm.y;
      v.normal[2] = nrm.z;
    }
  out.indices.reserve(static_cast<std::size_t>(n - 1) * (n - 1) * 6);
  for (int j = 0; j + 1 < n; ++j)
    for (int i = 0; i + 1 < n; ++i) {
      const auto v00 = static_cast<std::uint32_t>(j * n + i);
      const auto v10 = v00 + 1;
      const auto v01 = static_cast<std::uint32_t>((j + 1) * n + i);
      const auto v11 = v01 + 1;
      // Same winding as the CPU scene quads.
      const std::uint32_t quad[6] = {v00, v01, v10, v10, v01, v11};
      out.indices.insert(out.indices.end(), quad, quad + 6);
    }
  return true;
}

// Column-major 4x4 (GLSL mat4 memory order).
struct TerrainVkMat4 {
  float m[16] = {};
};

// View-projection for SoftCamera basis (fwd/right/up as in
// the CPU renderer) with Vulkan clip conventions: NDC y
// down (projection Y flip), depth 0..1, right-handed view
// space looking down -Z.
inline TerrainVkMat4 make_terrain_view_proj(const SoftCamera& cam,
                                            float aspect,
                                            float near_m,
                                            float far_m) {
  const Vec3 fwd = (cam.look - cam.pos).normalized();
  Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  if (right.length() < 0.5f) right = Vec3{1, 0, 0};
  const Vec3 up = right.cross(fwd).normalized();
  // View matrix rows: right, up, -fwd with translation.
  float view[16] = {};
  view[0] = right.x; view[4] = right.y; view[8] = right.z;
  view[12] = -right.dot(cam.pos);
  view[1] = up.x; view[5] = up.y; view[9] = up.z;
  view[13] = -up.dot(cam.pos);
  view[2] = -fwd.x; view[6] = -fwd.y; view[10] = -fwd.z;
  view[14] = fwd.dot(cam.pos);
  view[15] = 1.0f;
  const float f =
      1.0f / std::tan(cam.fov_deg * 3.14159265f / 360.0f);
  float proj[16] = {};
  proj[0] = f / aspect;
  proj[5] = -f;  // Vulkan framebuffer Y flip
  proj[10] = far_m / (near_m - far_m);
  proj[11] = -1.0f;
  proj[14] = near_m * far_m / (near_m - far_m);
  TerrainVkMat4 out;
  for (int c = 0; c < 4; ++c)
    for (int r = 0; r < 4; ++r) {
      float s = 0.0f;
      for (int k = 0; k < 4; ++k)
        s += proj[k * 4 + r] * view[c * 4 + k];
      out.m[c * 4 + r] = s;
    }
  return out;
}

// Transform a world point; returns clip w via w_out and
// NDC xyz (Vulkan conventions) as the return value.
inline Vec3 terrain_vk_project(const TerrainVkMat4& vp,
                               const Vec3& p, float& w_out) {
  const float x = vp.m[0] * p.x + vp.m[4] * p.y + vp.m[8] * p.z +
                  vp.m[12];
  const float y = vp.m[1] * p.x + vp.m[5] * p.y + vp.m[9] * p.z +
                  vp.m[13];
  const float z = vp.m[2] * p.x + vp.m[6] * p.y + vp.m[10] * p.z +
                  vp.m[14];
  const float w = vp.m[3] * p.x + vp.m[7] * p.y + vp.m[11] * p.z +
                  vp.m[15];
  w_out = w;
  if (w == 0.0f) return {0, 0, 0};
  return {x / w, y / w, z / w};
}

// std140 uniform blocks shared by the generated stages.
// Draw (set 0 binding 0, vertex): view_proj only.
// Frame (set 1 binding 0, fragment): sun/camera/env.
struct TerrainVkDrawUniforms {
  float view_proj[16];
};
struct TerrainVkFrameUniforms {
  float sun_dir_elev[4];   // xyz toward sun, w elevation deg
  float camera_pos[4];     // xyz, w unused
  float sky_color[4];      // linear rgb
  float fog_color[4];      // linear rgb
  float fog_params[4];     // start m, end m, exposure, sea m
  float cam_fwd_tan[4];    // fwd xyz, tan(fov/2)
  float cam_right_aspect[4];  // right xyz, aspect
  float cam_up[4];         // up xyz
};
static_assert(sizeof(TerrainVkDrawUniforms) == 64 &&
                  sizeof(TerrainVkFrameUniforms) == 128,
              "uniform block sizes match GLSL std140");

inline TerrainVkFrameUniforms make_terrain_frame_uniforms(
    const SoftCamera& cam, const SoftEnvironment& env,
    float aspect, float sea_level_m) {
  TerrainVkFrameUniforms u{};
  u.sun_dir_elev[0] = env.sun_direction.x;
  u.sun_dir_elev[1] = env.sun_direction.y;
  u.sun_dir_elev[2] = env.sun_direction.z;
  u.sun_dir_elev[3] = env.sun_elevation_deg;
  u.camera_pos[0] = cam.pos.x;
  u.camera_pos[1] = cam.pos.y;
  u.camera_pos[2] = cam.pos.z;
  u.sky_color[0] = env.sky_color.x;
  u.sky_color[1] = env.sky_color.y;
  u.sky_color[2] = env.sky_color.z;
  u.fog_color[0] = env.fog_color.x;
  u.fog_color[1] = env.fog_color.y;
  u.fog_color[2] = env.fog_color.z;
  u.fog_params[0] = env.fog_start_m;
  u.fog_params[1] = env.fog_end_m;
  u.fog_params[2] = std::pow(2.0f, env.exposure_ev);
  u.fog_params[3] = sea_level_m;
  const Vec3 fwd = (cam.look - cam.pos).normalized();
  Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  if (right.length() < 0.5f) right = Vec3{1, 0, 0};
  const Vec3 up = right.cross(fwd).normalized();
  u.cam_fwd_tan[0] = fwd.x;
  u.cam_fwd_tan[1] = fwd.y;
  u.cam_fwd_tan[2] = fwd.z;
  u.cam_fwd_tan[3] =
      std::tan(cam.fov_deg * 3.14159265f / 360.0f);
  u.cam_right_aspect[0] = right.x;
  u.cam_right_aspect[1] = right.y;
  u.cam_right_aspect[2] = right.z;
  u.cam_right_aspect[3] = aspect;
  u.cam_up[0] = up.x;
  u.cam_up[1] = up.y;
  u.cam_up[2] = up.z;
  return u;
}

struct TerrainVkStage {
  std::string glsl;
  std::vector<DescriptorBindingDecl> bindings;
  std::vector<ExpectedLocation> locations;
};

struct TerrainVkShaders {
  TerrainVkStage terrain_vert;
  TerrainVkStage terrain_frag;
  TerrainVkStage sky_vert;
  TerrainVkStage sky_frag;
  TerrainVkStage water_vert;
  TerrainVkStage water_frag;
};

namespace terrain_vk_detail {

inline const char* draw_block_glsl() {
  return "layout(set = 0, binding = 0) uniform WfTerrainDraw {\n"
         "  mat4 view_proj;\n"
         "};\n";
}
inline const char* frame_block_glsl() {
  return "layout(set = 1, binding = 0) uniform WfTerrainFrame {\n"
         "  vec4 sun_dir_elev;\n"
         "  vec4 camera_pos;\n"
         "  vec4 sky_color;\n"
         "  vec4 fog_color;\n"
         "  vec4 fog_params;\n"
         "  vec4 cam_fwd_tan;\n"
         "  vec4 cam_right_aspect;\n"
         "  vec4 cam_up;\n"
         "};\n";
}
// Shared fragment helpers mirroring software_render.h
// (sky_radiance without the distant ridge, ACES approx,
// exact sRGB piecewise, linear fog factor).
inline const char* frag_common_glsl() {
  return R"GLSL(
vec3 wf_sky_radiance(vec3 dir) {
  float t = clamp(dir.y * 2.2 + 0.12, 0.0, 1.0);
  vec3 zenith = sky_color.rgb * vec3(0.30, 0.42, 1.05) * 1.15;
  vec3 horizon = fog_color.rgb * 0.92;
  vec3 flat_dir = normalize(vec3(dir.x, 0.0, dir.z) + vec3(1e-6));
  vec3 flat_sun = normalize(vec3(sun_dir_elev.x, 0.0,
                                 sun_dir_elev.z) + vec3(1e-6));
  float az = max(dot(flat_dir, flat_sun), 0.0);
  horizon += vec3(0.85, 0.32, 0.10) * (az * az * az * 0.55);
  vec3 col = mix(horizon, zenith, pow(t, 0.65));
  float sd = dot(dir, sun_dir_elev.xyz);
  if (sun_dir_elev.w > -0.5) {
    col += vec3(1.0, 0.42, 0.16) *
           (pow(max(sd, 0.0), 600.0) * 2.2 +
            pow(max(sd, 0.0), 24.0) * 0.35);
    if (sd > 0.9998) col += vec3(6.0, 2.6, 1.1);
  }
  return col;
}
float wf_aces(float x) {
  x = max(x, 0.0);
  return clamp((x * (2.51 * x + 0.03)) /
                   (x * (2.43 * x + 0.59) + 0.14),
               0.0, 1.0);
}
float wf_linear_to_srgb(float x) {
  x = clamp(x, 0.0, 1.0);
  return x <= 0.0031308 ? x * 12.92
                        : 1.055 * pow(x, 1.0 / 2.4) - 0.055;
}
vec3 wf_tonemap(vec3 linear_hdr) {
  vec3 c = linear_hdr * fog_params.z;  // exposure
  return vec3(wf_linear_to_srgb(wf_aces(c.r)),
              wf_linear_to_srgb(wf_aces(c.g)),
              wf_linear_to_srgb(wf_aces(c.b)));
}
float wf_fog_factor(float dist_m) {
  if (!(dist_m > fog_params.x)) return 0.0;
  if (dist_m >= fog_params.y) return 1.0;
  return (dist_m - fog_params.x) / (fog_params.y - fog_params.x);
}
)GLSL";
}

}  // namespace terrain_vk_detail

inline TerrainVkShaders generate_terrain_vulkan_shaders() {
  using namespace terrain_vk_detail;
  TerrainVkShaders s;

  s.terrain_vert.glsl =
      "#version 450\n" + std::string(draw_block_glsl()) + R"GLSL(
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_normal;
layout(location = 2) in vec2 a_uv;
layout(location = 3) in vec4 a_mat0;
layout(location = 4) in vec4 a_mat1;
layout(location = 5) in vec4 a_tint;
layout(location = 0) out vec3 v_world_pos;
layout(location = 1) out vec3 v_normal;
layout(location = 2) out vec2 v_uv;
layout(location = 3) out vec4 v_mat0;
layout(location = 4) out vec4 v_mat1;
layout(location = 5) out vec4 v_tint;
void main() {
  v_world_pos = a_pos;
  v_normal = a_normal;
  v_uv = a_uv;
  v_mat0 = a_mat0;
  v_mat1 = a_mat1;
  v_tint = a_tint;
  gl_Position = view_proj * vec4(a_pos, 1.0);
}
)GLSL";
  s.terrain_vert.bindings = {{"WfTerrainDraw", 0, 0}};
  s.terrain_vert.locations = {
      {"a_pos", 0, true},   {"a_normal", 1, true},
      {"a_uv", 2, true},    {"a_mat0", 3, true},
      {"a_mat1", 4, true},  {"a_tint", 5, true},
      {"v_world_pos", 0, false}, {"v_normal", 1, false},
      {"v_uv", 2, false},   {"v_mat0", 3, false},
      {"v_mat1", 4, false}, {"v_tint", 5, false}};

  s.terrain_frag.glsl =
      "#version 450\n" + std::string(frame_block_glsl()) +
      frag_common_glsl() + R"GLSL(
layout(location = 0) in vec3 v_world_pos;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_uv;
layout(location = 3) in vec4 v_mat0;
layout(location = 4) in vec4 v_mat1;
layout(location = 5) in vec4 v_tint;
layout(location = 0) out vec4 out_color;

// Layer constants mirror blend_terrain_pbr exactly.
const vec3 kAlbedo[5] = vec3[5](
    vec3(0.052, 0.155, 0.028),   // Grass
    vec3(0.128, 0.080, 0.044),   // Soil
    vec3(0.098, 0.098, 0.104),   // Rock
    vec3(0.380, 0.292, 0.168),   // Sand
    vec3(0.820, 0.845, 0.880));  // Snow
const float kRough[5] = float[5](0.95, 0.92, 0.85, 0.80, 0.55);

float ggx_d(float ndoth, float rough) {
  float a = max(rough * rough, 1e-4);
  float a2 = a * a;
  float d = ndoth * ndoth * (a2 - 1.0) + 1.0;
  return a2 / (3.14159265 * d * d);
}
float smith_g1(float ndotx, float rough) {
  float a = rough * rough;
  float k = a * 0.5;
  return ndotx / (ndotx * (1.0 - k) + k + 1e-6);
}

void main() {
  vec3 n = normalize(v_normal);
  vec3 v = normalize(camera_pos.xyz - v_world_pos);
  if (dot(n, v) < 0.0) n = -n;  // two-sided, as CPU shade()

  // Material weights: renormalize, snow display gamma,
  // slope rock boost -- same order as the CPU path
  // (CPU applies gamma inside blend, rock boost on the
  // centroid weights before blend; net effect mirrored).
  float w[5];
  w[0] = max(v_mat0.x, 0.0);
  w[1] = max(v_mat0.y, 0.0);
  w[2] = max(v_mat0.z, 0.0);
  w[3] = max(v_mat0.w, 0.0);
  w[4] = max(v_mat1.x, 0.0);
  float steep = smoothstep(0.18, 0.55, 1.0 - n.y);
  w[2] += steep * 0.85;
  float sum = w[0] + w[1] + w[2] + w[3] + w[4];
  if (sum <= 1e-6) {
    w[0] = 0.0; w[1] = 1.0; w[2] = 0.0; w[3] = 0.0; w[4] = 0.0;
    sum = 1.0;
  }
  for (int i = 0; i < 5; ++i) w[i] /= sum;
  if (w[4] > 0.0) {
    w[4] = pow(w[4], 0.65);
    float s2 = w[0] + w[1] + w[2] + w[3] + w[4];
    for (int i = 0; i < 5; ++i) w[i] /= s2;
  }
  vec3 albedo = vec3(0.0);
  float rough = 0.0;
  for (int i = 0; i < 5; ++i) {
    albedo += kAlbedo[i] * w[i];
    rough += kRough[i] * w[i];
  }
  albedo *= v_tint.rgb;
  float elev = v_mat1.y;
  if (elev < 0.0) {
    float depth01 = clamp(-elev / 20.0, 0.0, 1.0);
    albedo = mix(albedo, vec3(0.012, 0.055, 0.070),
                 depth01 * 0.75);
    rough = rough + (0.55 - rough) * depth01;
  }
  rough = clamp(rough, 0.05, 1.0);
  // uv is carried for interface parity with the CPU scene
  // (no detail texture in this batch); keep it live with a
  // zero-weight term so reflection sees the varying.
  albedo *= 1.0 + 0.0 * (v_uv.x + v_uv.y);

  // GGX direct sun + hemisphere ambient + sky reflection,
  // mirroring soft_detail::shade with visibility = 1
  // (no shadow map in the Vulkan batch -- declared).
  vec3 l = sun_dir_elev.xyz;
  float ndotl = max(dot(n, l), 0.0);
  float ndotv = max(dot(n, v), 1e-4);
  vec3 h = normalize(l + v);
  float ndoth = max(dot(n, h), 0.0);
  float vdoth = max(dot(v, h), 0.0);
  vec3 f0 = vec3(0.04);
  float fres = pow(1.0 - vdoth, 5.0);
  vec3 f = f0 + (vec3(1.0) - f0) * fres;
  float d = ggx_d(ndoth, rough);
  float g = smith_g1(ndotl, rough) * smith_g1(ndotv, rough);
  vec3 spec = f * (d * g / max(4.0 * ndotl * ndotv, 1e-4));
  spec = min(spec, vec3(1.6));
  vec3 kd = vec3(1.0) - f;
  float elev01 = clamp(sun_dir_elev.w / 20.0, 0.0, 1.0);
  vec3 sun_col = mix(vec3(1.0, 0.40, 0.17),
                     vec3(1.0, 0.92, 0.82), elev01);
  float sun_i = sun_dir_elev.w > 0.0
                    ? 3.4 * (0.35 + 0.65 * elev01)
                    : 0.0;
  vec3 col = kd * albedo * (1.0 / 3.14159265) + spec;
  col = col * sun_col * (sun_i * ndotl);
  float hemi = 0.5 + 0.5 * n.y;
  vec3 ambient = mix(fog_color.rgb * 0.35, sky_color.rgb * 0.85,
                     hemi);
  col += albedo * ambient * (0.38 + 0.38 * (1.0 - abs(n.y)));
  vec3 refl = n * (2.0 * ndotv) - v;
  vec3 env_spec = wf_sky_radiance(refl);
  float fres_v = pow(1.0 - ndotv, 5.0);
  col += env_spec * (f0 + (vec3(1.0) - f0) * fres_v) *
         (1.0 - rough) * (1.0 - rough) * 0.45;
  float dist = length(v_world_pos - camera_pos.xyz);
  col = mix(col, fog_color.rgb * 0.88, wf_fog_factor(dist));
  out_color = vec4(wf_tonemap(col), 1.0);
}
)GLSL";
  s.terrain_frag.bindings = {{"WfTerrainFrame", 1, 0}};
  s.terrain_frag.locations = {
      {"v_world_pos", 0, true}, {"v_normal", 1, true},
      {"v_uv", 2, true},        {"v_mat0", 3, true},
      {"v_mat1", 4, true},      {"v_tint", 5, true},
      {"out_color", 0, false}};

  s.sky_vert.glsl = R"GLSL(#version 450
layout(location = 0) out vec2 v_ndc;
void main() {
  // Fullscreen triangle in Vulkan NDC (y down).
  vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
  v_ndc = p * 2.0 - 1.0;
  gl_Position = vec4(v_ndc, 1.0, 1.0);
}
)GLSL";
  s.sky_vert.locations = {{"v_ndc", 0, false}};

  s.sky_frag.glsl =
      "#version 450\n" + std::string(frame_block_glsl()) +
      frag_common_glsl() + R"GLSL(
layout(location = 0) in vec2 v_ndc;
layout(location = 0) out vec4 out_color;
void main() {
  // Vulkan NDC y is down: -v_ndc.y is up on screen.
  vec3 dir = normalize(cam_fwd_tan.xyz +
      cam_right_aspect.xyz * (v_ndc.x * cam_right_aspect.w *
                              cam_fwd_tan.w) +
      cam_up.xyz * (-v_ndc.y * cam_fwd_tan.w));
  out_color = vec4(wf_tonemap(wf_sky_radiance(dir)), 1.0);
}
)GLSL";
  s.sky_frag.bindings = {{"WfTerrainFrame", 1, 0}};
  s.sky_frag.locations = {{"v_ndc", 0, true},
                           {"out_color", 0, false}};

  s.water_vert.glsl =
      "#version 450\n" + std::string(draw_block_glsl()) + R"GLSL(
layout(location = 0) in vec3 a_pos;
layout(location = 0) out vec3 v_world_pos;
void main() {
  v_world_pos = a_pos;
  gl_Position = view_proj * vec4(a_pos, 1.0);
}
)GLSL";
  s.water_vert.bindings = {{"WfTerrainDraw", 0, 0}};
  s.water_vert.locations = {{"a_pos", 0, true},
                             {"v_world_pos", 0, false}};

  s.water_frag.glsl =
      "#version 450\n" + std::string(frame_block_glsl()) +
      frag_common_glsl() + R"GLSL(
layout(location = 0) in vec3 v_world_pos;
layout(location = 0) out vec4 out_color;

float wf_hash(vec2 p) {
  return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float wf_noise(vec2 p) {
  vec2 i = floor(p);
  vec2 f = fract(p);
  vec2 u = f * f * (3.0 - 2.0 * f);
  return mix(mix(wf_hash(i), wf_hash(i + vec2(1, 0)), u.x),
             mix(wf_hash(i + vec2(0, 1)),
                 wf_hash(i + vec2(1, 1)), u.x),
             u.y);
}

// Blended sea plane approximation of the CPU water post
// pass: Fresnel sky reflection + deep color + sun glint,
// alpha 0.72..0.97. No shoreline foam (needs scene depth),
// no refraction -- declared differences.
void main() {
  vec3 to_cam = camera_pos.xyz - v_world_pos;
  float dist = length(to_cam);
  vec3 view_dir = -to_cam / max(dist, 1e-4);
  float e = 2.5;
  vec2 q = v_world_pos.xz * 0.045;
  float n0 = wf_noise(q);
  float nx_ = wf_noise(q + vec2(e * 0.045, 0.0));
  float nz_ = wf_noise(q + vec2(0.0, e * 0.045));
  vec3 normal = normalize(vec3((n0 - nx_) * 0.55, 1.0,
                               (n0 - nz_) * 0.55));
  float ndotv = clamp(dot(normal, -view_dir), 0.0, 1.0);
  float fres = 0.02 + 0.98 * pow(1.0 - ndotv, 5.0);
  vec3 refl = view_dir - normal * (2.0 * dot(view_dir, normal));
  vec3 col = mix(vec3(0.006, 0.034, 0.054),
                 wf_sky_radiance(refl) * 0.74,
                 clamp(0.15 + 0.85 * fres, 0.0, 1.0));
  if (sun_dir_elev.w > 0.0) {
    float glint = pow(max(dot(refl, sun_dir_elev.xyz), 0.0),
                      240.0);
    col += vec3(1.0, 0.85, 0.65) * (glint * 1.8);
  }
  col = mix(col, fog_color.rgb * 0.88, wf_fog_factor(dist));
  float alpha = clamp(0.72 + 0.26 * fres, 0.0, 0.97);
  out_color = vec4(wf_tonemap(col), alpha);
}
)GLSL";
  s.water_frag.bindings = {{"WfTerrainFrame", 1, 0}};
  s.water_frag.locations = {{"v_world_pos", 0, true},
                             {"out_color", 0, false}};
  return s;
}

}  // namespace wf::render
