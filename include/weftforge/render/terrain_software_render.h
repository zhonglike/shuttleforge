#pragma once

// Shuttleforge generated-terrain software render
// (2026-12-25): integration evidence that the terrain_gen
// data layer (heightfield + biome/material soft weights +
// river cells + vegetation scatter) can be turned into a
// viewable frame by the CPU software renderer
// (software_render.h) with the M8 day-cycle environment
// mirror. The heightfield is downsampled to a regular
// vertex grid (default 128x128 vertices over the 2x2 km
// region, so ~15.7 m vertex spacing: carved river
// channels, erosion detail and shoreline shape below
// that scale are LOST -- declared, not hidden).
//
// Shading is a simplified approximation, NOT formal
// rendering: per-triangle PBR parameters are the
// centroid material-weight blend (grass/soil/rock/sand/
// snow) times a biome tint, quantized into a palette;
// smooth vertex normals come from the downsampled grid.
// Water is a post pass over the opaque frame: per-pixel
// ray/sea-plane intersection tested against the depth
// buffer, Schlick-Fresnel sky reflection + deep color +
// sun glint + shoreline foam, alpha-blended in sRGB
// byte space (same recorded approximation family as the
// SSAA resolve). It is NOT true transparency, refraction
// or planar reflection, and lakes share the sea-level
// plane. Vegetation instances from scatter_vegetation
// become 6-triangle cones (no trunk, no alpha cards);
// river cells become flat ribbons. Single-cascade PCF
// shadow is reused with a far plane scaled to the
// region (texel is meters across: soft blob shadows,
// not contact detail).
//
// The evidence scene uses the DEFAULT terrain seed with
// two disclosed config overrides (mountain_height_m
// 180->300, latitude_center_deg 43->49): the pure
// default world peaks at 109.8 m with max snow material
// weight 0.05 (no readable snowline); the overrides
// raise the peak to ~161 m and max snow weight to 0.42
// so pale summit caps read in frame. Snow is still the
// data layer's own weight blend -- no cell exceeds 0.5
// snow weight, nothing is painted on.
//
// Scope honesty: CPU reference frame only. NOT formal
// art assets, NOT the M11 formal scene, NOT the engine
// GPU image; real GPU NOT_VERIFIED, carrier 0/4,
// template 0/7, READY NONE unchanged.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/render/software_render.h"
#include "weftforge/world/terrain_gen.h"

namespace wf::render {

// World config for the evidence scene: default seed,
// disclosed overrides (see header comment).
inline world::TerrainGenConfig terrain_render_world_config() {
  world::TerrainGenConfig cfg;  // seed = default
  cfg.mountain_height_m = 300.0f;
  cfg.latitude_center_deg = 49.0f;
  return cfg;
}

struct TerrainRenderConfig {
  int verts_per_axis = 128;  // downsampled grid vertices
  float hour = 10.2f;        // M8 environment mirror
  // M8 fog is tuned for a ~500 m scene; the terrain
  // region is 2 km, so fog is rescaled (recorded).
  float fog_start_m = 1600.0f;
  float fog_end_m = 5400.0f;
  bool river_overlay = true;
  bool water = true;
  int vegetation_cap = 2400;  // nearest-to-camera kept
  float vegetation_spacing_m = 28.0f;
  std::uint64_t scatter_seed = 20261225ull;
  int shadow_resolution = 2048;
  float shadow_far_m = 3000.0f;
  float shadow_depth_pad_m = 400.0f;
  // Composed for the default-seed layout (peak NW at
  // about (-82,-608), ocean E/SE, rivers center/W):
  // camera offshore SE looking NW so coast, river plain
  // and mountain snow caps share the frame.
  SoftCamera camera{Vec3{1080.0f, 360.0f, 940.0f},
                    Vec3{-260.0f, 20.0f, -470.0f}, 50.0f};
};

inline SoftEnvironment terrain_render_environment(
    const TerrainRenderConfig& cfg) {
  SoftEnvironment env = soft_environment_at(cfg.hour);
  env.fog_start_m = cfg.fog_start_m;
  env.fog_end_m = cfg.fog_end_m;
  env.distant_ridge = false;  // real heightfield is the horizon
  // Slight grade so the horizon band does not blow out
  // against the sea at region scale (recorded tweak).
  env.fog_color = soft_detail::mul(env.fog_color,
                                   Vec3{0.80f, 0.87f, 0.98f});
  env.sky_color = soft_detail::mul(env.sky_color,
                                   Vec3{0.82f, 0.90f, 1.06f});
  return env;
}

// Biome-weight tint multiplier (forest darker/greener,
// salt flat pale, seabed blue-green, ...). Shared by the
// CPU blend below and the Vulkan terrain vertex builder
// (terrain_vulkan.h) so both paths tint identically.
// Zero/negative weight sum returns identity.
inline Vec3 terrain_biome_tint(
    const std::array<float, world::kTerrainBiomeCount>& biome_w) {
  static const Vec3 kTint[world::kTerrainBiomeCount] = {
      {0.55f, 0.75f, 0.80f},   // Ocean (seabed)
      {0.60f, 0.80f, 0.78f},   // Lake (lakebed)
      {1.15f, 1.05f, 0.85f},   // Desert
      {1.00f, 1.00f, 1.00f},   // Grassland
      {0.72f, 0.95f, 0.68f},   // Forest
      {0.62f, 0.85f, 0.72f},   // ConiferForest
      {1.05f, 1.00f, 0.85f},   // Tundra
      {1.08f, 1.08f, 1.10f},   // SnowPeak
      {0.70f, 0.90f, 0.62f},   // Wetland
      {1.55f, 1.48f, 1.36f},   // SaltFlat
  };
  float bsum = 0.0f;
  for (float v : biome_w) bsum += std::max(v, 0.0f);
  if (bsum <= 1e-6f) return {1.0f, 1.0f, 1.0f};
  Vec3 tint{0.0f, 0.0f, 0.0f};
  for (int i = 0; i < world::kTerrainBiomeCount; ++i)
    tint = tint + kTint[i] * (std::max(biome_w[i], 0.0f) / bsum);
  return tint;
}

// Material-weight blend -> PBR parameters (linear
// albedo). Weights are renormalized; a zero/negative
// sum falls back to soil. elev_m is height above sea
// level: submerged terrain is tinted toward deep teal
// so the seabed reads through the water blend.
inline PbrParams blend_terrain_pbr(
    const std::array<float, world::kSurfaceMaterialCount>& mat_w,
    const std::array<float, world::kTerrainBiomeCount>& biome_w,
    float elev_m) {
  using world::SurfaceMaterial;
  // Per-material linear albedo / roughness (tuning
  // placeholders for readability, not measured BRDFs).
  static const Vec3 kAlbedo[world::kSurfaceMaterialCount] = {
      {0.052f, 0.155f, 0.028f},  // Grass
      {0.128f, 0.080f, 0.044f},  // Soil
      {0.098f, 0.098f, 0.104f},  // Rock
      {0.380f, 0.292f, 0.168f},  // Sand
      {0.820f, 0.845f, 0.880f},  // Snow
  };
  static const float kRough[world::kSurfaceMaterialCount] = {
      0.95f, 0.92f, 0.85f, 0.80f, 0.55f};
  float sum = 0.0f;
  for (float v : mat_w) sum += std::max(v, 0.0f);
  std::array<float, world::kSurfaceMaterialCount> w{};
  if (sum <= 1e-6f) {
    w[static_cast<int>(SurfaceMaterial::Soil)] = 1.0f;
  } else {
    for (int i = 0; i < world::kSurfaceMaterialCount; ++i)
      w[i] = std::max(mat_w[i], 0.0f) / sum;
  }
  // Display gamma on the snow weight: the data layer's
  // max snow weight in the evidence world is 0.42, which
  // blends to an unreadable beige; w^0.65 amplifies the
  // existing signal without inventing snow where the
  // weight is zero. Declared render approximation.
  {
    float& sw = w[static_cast<int>(SurfaceMaterial::Snow)];
    if (sw > 0.0f) {
      sw = std::pow(sw, 0.65f);
      float s2 = 0.0f;
      for (float v : w) s2 += v;
      for (float& v : w) v /= s2;
    }
  }
  Vec3 albedo{0.0f, 0.0f, 0.0f};
  float rough = 0.0f;
  for (int i = 0; i < world::kSurfaceMaterialCount; ++i) {
    albedo = albedo + kAlbedo[i] * w[i];
    rough += kRough[i] * w[i];
  }
  albedo = soft_detail::mul(albedo, terrain_biome_tint(biome_w));
  if (elev_m < 0.0f) {
    const float depth01 =
        std::clamp(-elev_m / 20.0f, 0.0f, 1.0f);
    albedo = soft_detail::lerp3(
        albedo, Vec3{0.012f, 0.055f, 0.070f}, depth01 * 0.75f);
    rough = rough + (0.55f - rough) * depth01;
  }
  PbrParams p;
  p.basecolor = albedo;
  p.roughness = std::clamp(rough, 0.05f, 1.0f);
  p.metallic = 0.0f;
  return p;
}

// Project a world point with the renderer's camera math.
// Returns false when behind the near plane; px/py are
// pixel coordinates (may fall outside the frame).
inline bool project_terrain_point(const SoftCamera& cam, int width,
                                  int height, const Vec3& point,
                                  Vec2& px, float& depth) {
  if (width <= 0 || height <= 0) return false;
  const Vec3 fwd = (cam.look - cam.pos).normalized();
  Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  if (right.length() < 0.5f) right = Vec3{1, 0, 0};
  const Vec3 up = right.cross(fwd).normalized();
  const Vec3 rel = point - cam.pos;
  depth = rel.dot(fwd);
  if (depth < 0.12f) return false;
  const float tan_half =
      std::tan(cam.fov_deg * 3.14159265f / 360.0f);
  const float aspect =
      static_cast<float>(width) / static_cast<float>(height);
  px.x = (0.5f + 0.5f * (rel.dot(right) / depth) /
                     (tan_half * aspect)) *
         static_cast<float>(width);
  px.y = (0.5f - 0.5f * (rel.dot(up) / depth) / tan_half) *
         static_cast<float>(height);
  return true;
}

struct TerrainRenderStats {
  std::uint64_t terrain_triangles = 0;
  std::uint64_t river_triangles = 0;
  std::uint64_t vegetation_instances = 0;   // kept after cap
  std::uint64_t vegetation_scattered = 0;   // before cap
  std::uint64_t vegetation_triangles = 0;
  std::uint64_t materials = 0;
  std::uint64_t water_pixels = 0;
  float water_coverage = 0.0f;  // of final frame pixels
  SoftStats soft;
};

struct TerrainSoftwareScene {
  std::vector<SoftTriangle> tris;
  std::vector<SoftMaterial> mats;
  TerrainRenderStats stats;
};

namespace terrain_render_detail {

inline float bilinear(const std::vector<float>& grid, int nx, int nz,
                      float fx, float fz) {
  fx = std::clamp(fx, 0.0f, static_cast<float>(nx - 1));
  fz = std::clamp(fz, 0.0f, static_cast<float>(nz - 1));
  const int ix = std::min(static_cast<int>(fx), nx - 2);
  const int iz = std::min(static_cast<int>(fz), nz - 2);
  const float tx = fx - static_cast<float>(ix);
  const float tz = fz - static_cast<float>(iz);
  auto at = [&](int cx, int cz) {
    return grid[static_cast<std::size_t>(cz) * nx + cx];
  };
  const float a = at(ix, iz) + (at(ix + 1, iz) - at(ix, iz)) * tx;
  const float b =
      at(ix, iz + 1) + (at(ix + 1, iz + 1) - at(ix, iz + 1)) * tx;
  return a + (b - a) * tz;
}

inline float bilinear_strided(const std::vector<float>& grid, int nx,
                              int nz, int stride, int comp, float fx,
                              float fz) {
  fx = std::clamp(fx, 0.0f, static_cast<float>(nx - 1));
  fz = std::clamp(fz, 0.0f, static_cast<float>(nz - 1));
  const int ix = std::min(static_cast<int>(fx), nx - 2);
  const int iz = std::min(static_cast<int>(fz), nz - 2);
  const float tx = fx - static_cast<float>(ix);
  const float tz = fz - static_cast<float>(iz);
  auto at = [&](int cx, int cz) {
    return grid[(static_cast<std::size_t>(cz) * nx + cx) * stride +
                comp];
  };
  const float a = at(ix, iz) + (at(ix + 1, iz) - at(ix, iz)) * tx;
  const float b =
      at(ix, iz + 1) + (at(ix + 1, iz + 1) - at(ix, iz + 1)) * tx;
  return a + (b - a) * tz;
}

struct VegStyle {
  float height_m;
  float radius_m;
  Vec3 albedo;
  float roughness;
};
// Species ids from terrain_vegetation_species():
// 0 grass tuft, 1 shrub, 2 broadleaf, 3 conifer,
// 4 reed, 5 salt-tolerant scrub. Cone silhouettes only.
inline VegStyle veg_style(std::uint32_t species) {
  switch (species) {
    case 0: return {1.4f, 0.9f, {0.10f, 0.20f, 0.05f}, 0.95f};
    case 1: return {2.6f, 1.6f, {0.048f, 0.112f, 0.032f}, 0.95f};
    case 2: return {8.0f, 3.6f, {0.036f, 0.105f, 0.028f}, 0.95f};
    case 3: return {11.0f, 2.4f, {0.030f, 0.09f, 0.045f}, 0.95f};
    case 4: return {2.2f, 0.5f, {0.12f, 0.18f, 0.06f}, 0.90f};
    default: return {1.8f, 1.2f, {0.16f, 0.18f, 0.10f}, 0.95f};
  }
}

}  // namespace terrain_render_detail

// Build the triangle scene. Returns false on an empty
// world or invalid config (verts_per_axis < 2).
inline bool build_terrain_software_scene(
    const world::TerrainWorld& world,
    const TerrainRenderConfig& cfg, TerrainSoftwareScene& out) {
  using namespace terrain_render_detail;
  out = TerrainSoftwareScene{};
  const int nx = world.nx();
  const int nz = world.nz();
  const int n = cfg.verts_per_axis;
  if (nx < 2 || nz < 2 || n < 2 || world.heights.empty())
    return false;
  const float sea = world.config.sea_level_m;
  const float size = world.config.world_size_m;
  const float ox = world.config.origin_x;
  const float oz = world.config.origin_z;
  const float vstep = size / static_cast<float>(n - 1);

  // Downsampled vertex grid: position, smooth normal,
  // material + biome weights (bilinear from data layer).
  struct Vert {
    Vec3 pos;
    Vec3 normal;
    std::array<float, world::kSurfaceMaterialCount> mat_w;
    std::array<float, world::kTerrainBiomeCount> biome_w;
  };
  std::vector<Vert> verts(static_cast<std::size_t>(n) * n);
  auto sample_h = [&](float fx, float fz) {
    return bilinear(world.heights, nx, nz, fx, fz);
  };
  for (int j = 0; j < n; ++j)
    for (int i = 0; i < n; ++i) {
      const float fx = static_cast<float>(i) * (nx - 1) / (n - 1);
      const float fz = static_cast<float>(j) * (nz - 1) / (n - 1);
      Vert& v = verts[static_cast<std::size_t>(j) * n + i];
      v.pos = {ox + i * vstep, sample_h(fx, fz), oz + j * vstep};
      for (int c = 0; c < world::kSurfaceMaterialCount; ++c)
        v.mat_w[c] = bilinear_strided(
            world.material_weights, nx, nz,
            world::kSurfaceMaterialCount, c, fx, fz);
      for (int c = 0; c < world::kTerrainBiomeCount; ++c)
        v.biome_w[c] = bilinear_strided(
            world.biome_weights, nx, nz, world::kTerrainBiomeCount,
            c, fx, fz);
    }
  for (int j = 0; j < n; ++j)
    for (int i = 0; i < n; ++i) {
      auto h = [&](int ii, int jj) {
        ii = std::clamp(ii, 0, n - 1);
        jj = std::clamp(jj, 0, n - 1);
        return verts[static_cast<std::size_t>(jj) * n + ii].pos.y;
      };
      const float dhdx = (h(i + 1, j) - h(i - 1, j)) /
                         ((i == 0 || i == n - 1) ? vstep
                                                  : 2.0f * vstep);
      const float dhdz = (h(i, j + 1) - h(i, j - 1)) /
                         ((j == 0 || j == n - 1) ? vstep
                                                  : 2.0f * vstep);
      verts[static_cast<std::size_t>(j) * n + i].normal =
          Vec3{-dhdx, 1.0f, -dhdz}.normalized();
    }

  // Quantized palette: centroid blend rounded to 1/32
  // material steps + dominant biome + depth band.
  std::unordered_map<std::uint64_t, std::uint32_t> palette;
  auto material_for = [&](const Vert& a, const Vert& b,
                          const Vert& c) -> std::uint32_t {
    std::array<float, world::kSurfaceMaterialCount> mw{};
    std::array<float, world::kTerrainBiomeCount> bw{};
    for (int k = 0; k < world::kSurfaceMaterialCount; ++k)
      mw[k] = (a.mat_w[k] + b.mat_w[k] + c.mat_w[k]) / 3.0f;
    for (int k = 0; k < world::kTerrainBiomeCount; ++k)
      bw[k] = (a.biome_w[k] + b.biome_w[k] + c.biome_w[k]) / 3.0f;
    const float elev = (a.pos.y + b.pos.y + c.pos.y) / 3.0f - sea;
    // LOD compensation: material weights were classified
    // at 256-grid slope; averaging to the 128 mesh dilutes
    // the rock signal on steep faces. Re-derive a rock
    // boost from the mesh-scale normal (real geometry),
    // declared approximation.
    {
      const Vec3 nrm = (a.normal + b.normal + c.normal)
                           .normalized();
      const float steep = soft_detail::smoothstep(
          0.18f, 0.55f, 1.0f - nrm.y);
      mw[static_cast<int>(world::SurfaceMaterial::Rock)] +=
          steep * 0.85f;
    }
    int dom_biome = 0;
    for (int k = 1; k < world::kTerrainBiomeCount; ++k)
      if (bw[k] > bw[dom_biome]) dom_biome = k;
    const int depth_band =
        elev >= 0.0f
            ? 0
            : 1 + std::min(6, static_cast<int>(-elev / 3.0f));
    std::uint64_t key = static_cast<std::uint64_t>(dom_biome) |
                        (static_cast<std::uint64_t>(depth_band)
                         << 4);
    for (int k = 0; k < world::kSurfaceMaterialCount; ++k) {
      const auto q = static_cast<std::uint64_t>(
          std::clamp(std::lround(mw[k] * 32.0f), 0L, 32L));
      key |= q << (7 + 6 * k);
    }
    auto it = palette.find(key);
    if (it != palette.end()) return it->second;
    SoftMaterial m;
    m.pbr = blend_terrain_pbr(mw, bw, elev);
    const auto idx = static_cast<std::uint32_t>(out.mats.size());
    out.mats.push_back(m);
    palette.emplace(key, idx);
    return idx;
  };

  out.tris.reserve(static_cast<std::size_t>(n - 1) * (n - 1) * 2);
  for (int j = 0; j + 1 < n; ++j)
    for (int i = 0; i + 1 < n; ++i) {
      const Vert& v00 = verts[static_cast<std::size_t>(j) * n + i];
      const Vert& v10 =
          verts[static_cast<std::size_t>(j) * n + i + 1];
      const Vert& v01 =
          verts[static_cast<std::size_t>(j + 1) * n + i];
      const Vert& v11 =
          verts[static_cast<std::size_t>(j + 1) * n + i + 1];
      const Vert* quad[2][3] = {{&v00, &v01, &v10},
                                {&v10, &v01, &v11}};
      for (const auto& tri : quad) {
        SoftTriangle t;
        for (int k = 0; k < 3; ++k) {
          t.v[k] = tri[k]->pos;
          t.n[k] = tri[k]->normal;
          t.uv[k] = {tri[k]->pos.x / size, tri[k]->pos.z / size};
        }
        t.material = material_for(*tri[0], *tri[1], *tri[2]);
        t.cast_shadow = true;
        out.tris.push_back(t);
      }
    }
  out.stats.terrain_triangles = out.tris.size();

  // Seabed skirt: one large quad below sea level so the
  // water blend has scene depth (and a similar dark
  // under-color) beyond the square region edge instead
  // of a visible seam against the sky. Approximation,
  // not bathymetry.
  {
    SoftMaterial skirt_mat;
    skirt_mat.pbr.basecolor = {0.008f, 0.030f, 0.045f};
    skirt_mat.pbr.roughness = 0.6f;
    const auto skirt_idx =
        static_cast<std::uint32_t>(out.mats.size());
    out.mats.push_back(skirt_mat);
    const float e = size * 6.0f;  // edge beyond horizon/fog
    const float y = sea - 16.0f;
    const Vec3 q[2][3] = {
        {{ox - e, y, oz - e}, {ox - e, y, oz + size + e},
         {ox + size + e, y, oz - e}},
        {{ox + size + e, y, oz - e}, {ox - e, y, oz + size + e},
         {ox + size + e, y, oz + size + e}}};
    for (const auto& tri : q) {
      SoftTriangle t;
      for (int k = 0; k < 3; ++k) {
        t.v[k] = tri[k];
        t.n[k] = {0.0f, 1.0f, 0.0f};
      }
      t.material = skirt_idx;
      t.cast_shadow = false;
      out.tris.push_back(t);
    }
  }

  // River ribbons along D8 receiver segments.
  if (cfg.river_overlay) {
    SoftMaterial river_mat;
    river_mat.pbr.basecolor = {0.008f, 0.040f, 0.066f};
    river_mat.pbr.roughness = 0.35f;
    const auto river_idx =
        static_cast<std::uint32_t>(out.mats.size());
    out.mats.push_back(river_mat);
    const float cs = world.cell_size_m;
    auto center = [&](std::int32_t idx) {
      const int ix = idx % nx;
      const int iz = idx / nx;
      return Vec3{ox + ix * cs, world.heights[idx], oz + iz * cs};
    };
    for (std::int32_t idx = 0;
         idx < static_cast<std::int32_t>(world.river.size());
         ++idx) {
      if (!world.river[idx]) continue;
      const std::int32_t recv = world.receiver[idx];
      if (recv < 0 || recv >= static_cast<std::int32_t>(
                                  world.river.size()))
        continue;
      const Vec3 a = center(idx);
      const Vec3 b = center(recv);
      if (std::max(a.y, b.y) < sea - 0.5f) continue;  // under sea
      Vec3 dir = b - a;
      dir.y = 0.0f;
      if (dir.length() < 1e-4f) continue;
      dir = dir.normalized();
      const Vec3 side{-dir.z, 0.0f, dir.x};
      const float flow =
          idx < static_cast<std::int32_t>(world.flow_accum.size())
              ? world.flow_accum[idx]
              : 0.0f;
      const float half_w =
          1.4f + 1.8f * std::clamp(flow / 1500.0f, 0.0f, 1.0f);
      auto corner = [&](const Vec3& c, float s) {
        const float x = c.x + side.x * s;
        const float z = c.z + side.z * s;
        const float fx = (x - ox) / cs;
        const float fz = (z - oz) / cs;
        return Vec3{x, sample_h(fx, fz) + 0.55f, z};
      };
      const Vec3 p0 = corner(a, -half_w), p1 = corner(a, half_w);
      const Vec3 p2 = corner(b, -half_w), p3 = corner(b, half_w);
      const Vec3 quad[2][3] = {{p0, p2, p1}, {p1, p2, p3}};
      for (const auto& tri : quad) {
        SoftTriangle t;
        for (int k = 0; k < 3; ++k) {
          t.v[k] = tri[k];
          t.n[k] = {0.0f, 1.0f, 0.0f};
        }
        t.material = river_idx;
        t.cast_shadow = false;
        out.tris.push_back(t);
        ++out.stats.river_triangles;
      }
    }
  }

  // Vegetation scatter -> simplified cones, capped to
  // the instances nearest the camera (deterministic).
  if (cfg.vegetation_cap > 0 && cfg.vegetation_spacing_m > 0.0f) {
    world::ScatterConfig sc;
    sc.seed = cfg.scatter_seed;
    sc.area_min_x = ox;
    sc.area_min_z = oz;
    sc.area_size_m = size;
    sc.spacing_m = cfg.vegetation_spacing_m;
    sc.density_mask = [&world](float x, float z) {
      return world.density_at_world(x, z);
    };
    sc.biome_at = [&world](float x, float z) {
      return world.biome_at_world(x, z);
    };
    const physics::HeightfieldGrid grid =
        world.to_heightfield_grid();
    std::vector<world::VegetationInstance> inst =
        world::scatter_vegetation(
            sc, world::terrain_vegetation_species(), &grid);
    out.stats.vegetation_scattered = inst.size();
    if (static_cast<int>(inst.size()) > cfg.vegetation_cap) {
      const Vec3 cam = cfg.camera.pos;
      std::sort(inst.begin(), inst.end(),
                [&cam](const world::VegetationInstance& a,
                       const world::VegetationInstance& b) {
                  const float da = (a.position - cam).length();
                  const float db = (b.position - cam).length();
                  if (da != db) return da < db;
                  if (a.position.x != b.position.x)
                    return a.position.x < b.position.x;
                  return a.position.z < b.position.z;
                });
      inst.resize(static_cast<std::size_t>(cfg.vegetation_cap));
    }
    out.stats.vegetation_instances = inst.size();
    std::array<std::uint32_t, 6> veg_mat{};
    veg_mat.fill(std::numeric_limits<std::uint32_t>::max());
    constexpr int kSeg = 6;
    for (const auto& in : inst) {
      const VegStyle style = veg_style(in.species_id);
      const std::uint32_t sp =
          std::min<std::uint32_t>(in.species_id, 5);
      if (veg_mat[sp] ==
          std::numeric_limits<std::uint32_t>::max()) {
        SoftMaterial m;
        m.pbr.basecolor = style.albedo;
        m.pbr.roughness = style.roughness;
        veg_mat[sp] = static_cast<std::uint32_t>(out.mats.size());
        out.mats.push_back(m);
      }
      const float hgt = style.height_m * in.scale;
      const float rad = style.radius_m * in.scale;
      const Vec3 apex = in.position + Vec3{0.0f, hgt, 0.0f};
      for (int s = 0; s < kSeg; ++s) {
        const float a0 = in.yaw + s * 6.2831853f / kSeg;
        const float a1 = in.yaw + (s + 1) * 6.2831853f / kSeg;
        SoftTriangle t;
        t.v[0] = apex;
        t.v[1] = in.position +
                 Vec3{std::cos(a0) * rad, 0.0f,
                      std::sin(a0) * rad};
        t.v[2] = in.position +
                 Vec3{std::cos(a1) * rad, 0.0f,
                      std::sin(a1) * rad};
        const Vec3 face =
            (t.v[1] - t.v[0]).cross(t.v[2] - t.v[0]).normalized();
        t.n[0] = t.n[1] = t.n[2] =
            face.y < 0.0f ? -face : face;
        t.material = veg_mat[sp];
        t.cast_shadow = true;
        out.tris.push_back(t);
        ++out.stats.vegetation_triangles;
      }
    }
  }
  out.stats.materials = out.mats.size();
  return true;
}

// Water post pass (see header comment). Blends in sRGB
// byte space over the opaque frame; updates depth where
// water wins. Returns covered pixel count.
inline std::uint64_t apply_terrain_water(SoftImage& img,
                                         const SoftCamera& cam,
                                         const SoftEnvironment& env,
                                         float sea_level_m) {
  using namespace soft_detail;
  if (img.width <= 0 || img.height <= 0 ||
      cam.pos.y <= sea_level_m)
    return 0;
  const int width = img.width;
  const int height = img.height;
  const Vec3 fwd = (cam.look - cam.pos).normalized();
  Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  if (right.length() < 0.5f) right = Vec3{1, 0, 0};
  const Vec3 up = right.cross(fwd).normalized();
  const float tan_half =
      std::tan(cam.fov_deg * 3.14159265f / 360.0f);
  const float aspect =
      static_cast<float>(width) / static_cast<float>(height);
  const float exposure = std::pow(2.0f, env.exposure_ev);
  auto to_byte = [](float linear) {
    return static_cast<float>(
        std::clamp(linear_to_srgb(aces_approx(linear)) * 255.0f,
                   0.0f, 255.0f));
  };
  std::uint64_t covered = 0;
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) {
      const float ndc_x = (2.0f * (x + 0.5f) / width - 1.0f) *
                          aspect;
      const float ndc_y = 1.0f - 2.0f * (y + 0.5f) / height;
      const Vec3 dir = (fwd + right * (ndc_x * tan_half) +
                        up * (ndc_y * tan_half))
                           .normalized();
      if (dir.y > -1e-5f) continue;
      const float t = (sea_level_m - cam.pos.y) / dir.y;
      if (t <= 0.0f) continue;
      const float vz = t * dir.dot(fwd);
      const std::size_t idx =
          static_cast<std::size_t>(y * width + x);
      const float scene_depth = img.depth[idx];
      if (vz >= scene_depth - 0.25f) continue;  // land in front
      const Vec3 hit = cam.pos + dir * t;
      // Wave-perturbed normal from value-noise gradient.
      const float e = 2.5f;
      const float n0 = value_noise(hit.x * 0.045f, hit.z * 0.045f);
      const float nx_ =
          value_noise((hit.x + e) * 0.045f, hit.z * 0.045f);
      const float nz_ =
          value_noise(hit.x * 0.045f, (hit.z + e) * 0.045f);
      const Vec3 normal =
          Vec3{(n0 - nx_) * 0.55f, 1.0f, (n0 - nz_) * 0.55f}
              .normalized();
      const float ndotv =
          std::clamp(normal.dot(-dir), 0.0f, 1.0f);
      const float fres = schlick_fresnel(ndotv, 0.02f);
      const Vec3 refl =
          dir - normal * (2.0f * dir.dot(normal));
      Vec3 col = lerp3(Vec3{0.006f, 0.034f, 0.054f},
                       sky_radiance(refl, env) * 0.74f,
                       std::clamp(0.15f + 0.85f * fres, 0.0f, 1.0f));
      if (env.sun_elevation_deg > 0.0f) {
        const float glint =
            std::pow(std::max(refl.dot(env.sun_direction), 0.0f),
                     240.0f);
        col = col + Vec3{1.0f, 0.85f, 0.65f} * (glint * 1.8f);
      }
      // Shoreline foam where the bed is just under the
      // surface (forward-depth gap as a depth proxy).
      float foam = 0.0f;
      if (std::isfinite(scene_depth)) {
        const float gap = scene_depth - vz;
        const float shore =
            1.0f - smoothstep(0.0f, 7.0f, gap);
        const float patch = value_noise(hit.x * 0.12f,
                                        hit.z * 0.12f);
        foam = shore * smoothstep(0.48f, 0.80f, patch);
      }
      col = lerp3(col, Vec3{0.72f, 0.76f, 0.78f}, foam * 0.55f);
      const float ff = soft_fog_factor(t, env);
      col = lerp3(col, env.fog_color * 0.88f, ff);
      float alpha =
          std::clamp(0.72f + 0.26f * fres + foam * 0.25f, 0.0f,
                     0.97f);
      // Same alpha beyond the region edge as inside it,
      // so the square seabed boundary does not draw a
      // visible seam in the open sea.
      const float wb[3] = {to_byte(col.x * exposure),
                           to_byte(col.y * exposure),
                           to_byte(col.z * exposure)};
      for (int c = 0; c < 3; ++c) {
        const float old = static_cast<float>(
            img.rgb[idx * 3 + static_cast<std::size_t>(c)]);
        img.rgb[idx * 3 + static_cast<std::size_t>(c)] =
            static_cast<std::uint8_t>(std::clamp(
                old + (wb[c] - old) * alpha + 0.5f, 0.0f, 255.0f));
      }
      img.depth[idx] = vz;
      ++covered;
    }
  return covered;
}

// Full pipeline: build scene, render (optional 2x2
// SSAA: water is applied at supersampled resolution
// before the box downsample), water post pass.
inline SoftImage render_terrain_software(
    const world::TerrainWorld& world,
    const TerrainRenderConfig& cfg, int width, int height,
    bool ssaa2x2, TerrainRenderStats* stats_out = nullptr) {
  TerrainSoftwareScene scene;
  if (!build_terrain_software_scene(world, cfg, scene))
    return SoftImage{};
  const SoftEnvironment env = terrain_render_environment(cfg);
  const int rw = ssaa2x2 ? width * 2 : width;
  const int rh = ssaa2x2 ? height * 2 : height;
  SoftImage img = render_software(
      scene.tris, scene.mats, cfg.camera, env, rw, rh,
      cfg.shadow_resolution, cfg.shadow_far_m,
      cfg.shadow_depth_pad_m);
  std::uint64_t water_px = 0;
  if (cfg.water)
    water_px = apply_terrain_water(img, cfg.camera, env,
                                   world.config.sea_level_m);
  SoftImage out = ssaa2x2 ? downsample_ssaa2x2(img) : img;
  if (stats_out) {
    *stats_out = scene.stats;
    stats_out->soft = img.stats;
    stats_out->water_pixels = water_px;
    const double total =
        static_cast<double>(rw) * static_cast<double>(rh);
    stats_out->water_coverage =
        total > 0.0
            ? static_cast<float>(water_px / total)
            : 0.0f;
  }
  return out;
}

}  // namespace wf::render
