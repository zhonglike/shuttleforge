#include "weftforge/render/far_horizon.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace wf::far_horizon {

namespace {

constexpr double kChunkDiagonalM = 707.1067811865476;  // 500 * sqrt(2)
constexpr double kGridSpacingM = 500.0 / 16.0;         // 31.25

int tier_step(LodTier tier) { return 1 << static_cast<int>(tier); }

float clampf(float value, float lo, float hi) { return std::clamp(value, lo, hi); }

void push_vertex(FarMeshData& mesh, const Vec3& position, const Vec3& normal, float u, float v) {
  Vertex vertex{};
  vertex.position[0] = position.x;
  vertex.position[1] = position.y;
  vertex.position[2] = position.z;
  const Vec3 n = normal.normalized();
  vertex.normal[0] = n.x;
  vertex.normal[1] = n.y;
  vertex.normal[2] = n.z;
  vertex.uv[0] = u;
  vertex.uv[1] = v;
  Vec3 tangent = Vec3{0.0f, 1.0f, 0.0f}.cross(n);
  if (tangent.length() < 1e-4f) tangent = Vec3{1.0f, 0.0f, 0.0f};
  tangent = tangent.normalized();
  vertex.tangent[0] = tangent.x;
  vertex.tangent[1] = tangent.y;
  vertex.tangent[2] = tangent.z;
  vertex.tangent[3] = 1.0f;
  mesh.vertices.push_back(vertex);
}

void push_quad(FarMeshData& mesh, std::uint32_t a, std::uint32_t b, std::uint32_t c,
               std::uint32_t d, const Vec3& desired_normal) {
  const Vec3 pa{mesh.vertices[a].position[0], mesh.vertices[a].position[1],
                mesh.vertices[a].position[2]};
  const Vec3 pb{mesh.vertices[b].position[0], mesh.vertices[b].position[1],
                mesh.vertices[b].position[2]};
  const Vec3 pc{mesh.vertices[c].position[0], mesh.vertices[c].position[1],
                mesh.vertices[c].position[2]};
  const Vec3 geometric = (pb - pa).cross(pc - pa);
  if (geometric.dot(desired_normal) >= 0.0f) {
    mesh.indices.insert(mesh.indices.end(), {a, b, c, a, c, d});
  } else {
    mesh.indices.insert(mesh.indices.end(), {a, c, b, a, d, c});
  }
}

void finish_bounds(FarMeshData& mesh) {
  bool first = true;
  for (const Vertex& vertex : mesh.vertices) {
    const Vec3 p{vertex.position[0], vertex.position[1], vertex.position[2]};
    if (first) {
      mesh.bounds_min = p;
      mesh.bounds_max = p;
      first = false;
    } else {
      mesh.bounds_min.x = std::min(mesh.bounds_min.x, p.x);
      mesh.bounds_min.y = std::min(mesh.bounds_min.y, p.y);
      mesh.bounds_min.z = std::min(mesh.bounds_min.z, p.z);
      mesh.bounds_max.x = std::max(mesh.bounds_max.x, p.x);
      mesh.bounds_max.y = std::max(mesh.bounds_max.y, p.y);
      mesh.bounds_max.z = std::max(mesh.bounds_max.z, p.z);
    }
  }
}

struct BoxBuilder {
  FarMeshData mesh;
  void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& normal) {
    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    push_vertex(mesh, a, normal, 0.0f, 0.0f);
    push_vertex(mesh, b, normal, 1.0f, 0.0f);
    push_vertex(mesh, c, normal, 1.0f, 1.0f);
    push_vertex(mesh, d, normal, 0.0f, 1.0f);
    push_quad(mesh, base, base + 1, base + 2, base + 3, normal);
  }
  void box(const Vec3& center, const Vec3& size) {
    const float x0 = center.x - size.x * 0.5f, x1 = center.x + size.x * 0.5f;
    const float y0 = center.y - size.y * 0.5f, y1 = center.y + size.y * 0.5f;
    const float z0 = center.z - size.z * 0.5f, z1 = center.z + size.z * 0.5f;
    quad({x0, y1, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y1, z1}, {0, 1, 0});
    quad({x0, y0, z1}, {x1, y0, z1}, {x1, y0, z0}, {x0, y0, z0}, {0, -1, 0});
    quad({x0, y0, z1}, {x0, y1, z1}, {x1, y1, z1}, {x1, y0, z1}, {0, 0, 1});
    quad({x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0}, {x0, y0, z0}, {0, 0, -1});
    quad({x1, y0, z1}, {x1, y1, z1}, {x1, y1, z0}, {x1, y0, z0}, {1, 0, 0});
    quad({x0, y0, z0}, {x0, y1, z0}, {x0, y1, z1}, {x0, y0, z1}, {-1, 0, 0});
  }
};

bool kind_visible_at_tier(const std::string& kind, LodTier tier) {
  switch (tier) {
    case LodTier::L0:
      return true;
    case LodTier::L1:
      return kind == "tree" || kind == "structure";
    case LodTier::L2:
    case LodTier::L3:
      return kind == "structure";
  }
  return false;
}

Vec3 kind_size(const std::string& kind) {
  if (kind == "tree") return {2.5f, 7.0f, 2.5f};
  if (kind == "rock") return {3.0f, 2.0f, 3.0f};
  if (kind == "structure") return {10.0f, 8.0f, 10.0f};
  return {1.5f, 1.5f, 1.5f};  // prop
}

}  // namespace

double screen_space_importance(double distance_m, float fov_y_radians,
                               std::uint32_t viewport_height_px) {
  const double distance = std::max(distance_m, 1.0);
  const double tan_half = std::tan(static_cast<double>(fov_y_radians) * 0.5);
  if (tan_half <= 0.0) return 0.0;
  return kChunkDiagonalM / (2.0 * distance * tan_half) *
         static_cast<double>(viewport_height_px);
}

LodChoice choose_tier(double importance_px, std::optional<LodTier> previous,
                      const FarHorizonConfig& config) {
  const double thresholds[3] = {config.l0_min_importance_px, config.l1_min_importance_px,
                                config.l2_min_importance_px};
  LodTier base = LodTier::L3;
  if (importance_px >= thresholds[0]) {
    base = LodTier::L0;
  } else if (importance_px >= thresholds[1]) {
    base = LodTier::L1;
  } else if (importance_px >= thresholds[2]) {
    base = LodTier::L2;
  }
  LodTier tier = base;
  if (previous.has_value() && *previous != base) {
    const int prev = static_cast<int>(*previous);
    const int cur = static_cast<int>(base);
    if (prev < cur) {
      // Previous is finer; keep it while importance stays within the
      // hysteresis band below the crossed boundary.
      const double boundary = thresholds[prev];
      if (importance_px >= boundary * (1.0 - config.hysteresis_ratio)) {
        tier = *previous;
      }
    } else {
      const double boundary = thresholds[cur];
      if (importance_px <= boundary * (1.0 + config.hysteresis_ratio)) {
        tier = *previous;
      }
    }
  }
  double morph = 1.0;
  const int t = static_cast<int>(tier);
  if (t < 3) {
    const double boundary = thresholds[t];
    morph = std::clamp((importance_px - boundary) / (boundary * config.transition_band_ratio),
                       0.0, 1.0);
  } else {
    morph = std::clamp((importance_px - thresholds[2] * 0.5) / (thresholds[2] * 0.5), 0.0, 1.0);
  }
  return LodChoice{tier, morph};
}

float sample_height(const world::ChunkContent& content, double local_x, double local_z) {
  if (content.height_grid.size() !=
      static_cast<std::size_t>(world::kHeightGridSize * world::kHeightGridSize)) {
    return 0.0f;
  }
  const double u = std::clamp(local_x / kGridSpacingM, 0.0, 16.0);
  const double v = std::clamp(local_z / kGridSpacingM, 0.0, 16.0);
  const int iu = std::min(static_cast<int>(std::floor(u)), 15);
  const int iv = std::min(static_cast<int>(std::floor(v)), 15);
  const double fu = u - iu;
  const double fv = v - iv;
  const auto at = [&](int gx, int gz) {
    return static_cast<double>(
        content.height_grid[static_cast<std::size_t>(gz * world::kHeightGridSize + gx)]);
  };
  const double a = at(iu, iv);
  const double b = at(iu + 1, iv);
  const double c = at(iu, iv + 1);
  const double d = at(iu + 1, iv + 1);
  return static_cast<float>((a + (b - a) * fu) + ((c + (d - c) * fu) - (a + (b - a) * fu)) * fv);
}

float sample_height_coarse(const world::ChunkContent& content, double local_x, double local_z,
                           int coarse_step) {
  if (coarse_step <= 1) {
    return sample_height(content, local_x, local_z);
  }
  const double u = std::clamp(local_x / kGridSpacingM, 0.0, 16.0);
  const double v = std::clamp(local_z / kGridSpacingM, 0.0, 16.0);
  const double cu = u / coarse_step;
  const double cv = v / coarse_step;
  const int iu = static_cast<int>(std::floor(cu));
  const int iv = static_cast<int>(std::floor(cv));
  const double fu = cu - iu;
  const double fv = cv - iv;
  const auto lattice = [&](int li, int lj) {
    const int gx = std::min(li * coarse_step, 16);
    const int gz = std::min(lj * coarse_step, 16);
    return static_cast<double>(sample_height(content, gx * kGridSpacingM, gz * kGridSpacingM));
  };
  const double a = lattice(iu, iv);
  const double b = lattice(iu + 1, iv);
  const double c = lattice(iu, iv + 1);
  const double d = lattice(iu + 1, iv + 1);
  return static_cast<float>((a + (b - a) * fu) + ((c + (d - c) * fu) - (a + (b - a) * fu)) * fv);
}

FarMeshData build_terrain_mesh(const world::ChunkContent& content, LodTier tier, double morph,
                               const FarHorizonConfig& config) {
  FarMeshData mesh;
  const int step = tier_step(tier);
  const int points = 16 / step + 1;
  const double m = std::clamp(morph, 0.0, 1.0);
  const auto blended_height = [&](double lx, double lz) {
    const float fine = sample_height(content, lx, lz);
    const float coarse = sample_height_coarse(content, lx, lz, step * 2);
    return static_cast<float>(coarse + (fine - coarse) * m);
  };
  const double eps = step * kGridSpacingM * 0.5;
  for (int j = 0; j < points; ++j) {
    for (int i = 0; i < points; ++i) {
      const double lx = i * step * kGridSpacingM;
      const double lz = j * step * kGridSpacingM;
      const float h = blended_height(lx, lz);
      const float hx = blended_height(lx + eps, lz) - blended_height(lx - eps, lz);
      const float hz = blended_height(lx, lz + eps) - blended_height(lx, lz - eps);
      const Vec3 normal{-hx / static_cast<float>(2.0 * eps), 1.0f,
                        -hz / static_cast<float>(2.0 * eps)};
      push_vertex(mesh, Vec3{static_cast<float>(lx), h, static_cast<float>(lz)}, normal,
                  static_cast<float>(lx / 64.0), static_cast<float>(lz / 64.0));
    }
  }
  const auto index_at = [&](int i, int j) {
    return static_cast<std::uint32_t>(j * points + i);
  };
  for (int j = 0; j + 1 < points; ++j) {
    for (int i = 0; i + 1 < points; ++i) {
      push_quad(mesh, index_at(i, j), index_at(i + 1, j), index_at(i + 1, j + 1),
                index_at(i, j + 1), Vec3{0.0f, 1.0f, 0.0f});
    }
  }
  // Border skirts: drop duplicated border vertices so T-junction
  // cracks against coarser neighbors stay hidden below the surface.
  const float skirt = static_cast<float>(config.skirt_depth_m);
  const auto add_skirt_edge = [&](const std::vector<std::uint32_t>& edge, const Vec3& outward) {
    std::vector<std::uint32_t> dropped;
    for (std::uint32_t idx : edge) {
      const Vertex& src = mesh.vertices[idx];
      const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
      push_vertex(mesh,
                  Vec3{src.position[0], src.position[1] - skirt, src.position[2]}, outward,
                  src.uv[0], src.uv[1]);
      dropped.push_back(base);
    }
    for (std::size_t k = 0; k + 1 < edge.size(); ++k) {
      push_quad(mesh, edge[k], edge[k + 1], dropped[k + 1], dropped[k], outward);
    }
  };
  std::vector<std::uint32_t> north, south, west, east;
  for (int i = 0; i < points; ++i) {
    north.push_back(index_at(i, 0));
    south.push_back(index_at(i, points - 1));
  }
  for (int j = 0; j < points; ++j) {
    west.push_back(index_at(0, j));
    east.push_back(index_at(points - 1, j));
  }
  add_skirt_edge(north, Vec3{0.0f, 0.0f, -1.0f});
  add_skirt_edge(south, Vec3{0.0f, 0.0f, 1.0f});
  add_skirt_edge(west, Vec3{-1.0f, 0.0f, 0.0f});
  add_skirt_edge(east, Vec3{1.0f, 0.0f, 0.0f});
  finish_bounds(mesh);
  return mesh;
}

std::map<std::string, FarMeshData> build_object_meshes(const world::ChunkContent& content,
                                                       LodTier tier) {
  std::map<std::string, BoxBuilder> builders;
  const world::WorldPosition origin = world::chunk_origin(content.coord);
  for (const world::GeneratedObject& object : content.objects) {
    if (!kind_visible_at_tier(object.kind, tier)) {
      continue;
    }
    const double lx = object.position.x - origin.x;
    const double lz = object.position.z - origin.z;
    const float ground = sample_height(content, lx, lz);
    int variant = 0;
    auto it = object.state.find("variant");
    if (it != object.state.end()) {
      variant = std::atoi(it->second.c_str());
    }
    Vec3 size = kind_size(object.kind);
    const float scale = 0.8f + 0.15f * static_cast<float>(std::clamp(variant, 0, 3));
    size = size * scale;
    if (tier == LodTier::L3) {
      size.x *= 1.2f;
      size.z *= 1.2f;
      size.y *= 0.7f;  // HLOD proxy silhouette
    }
    const Vec3 center{static_cast<float>(lx), ground + size.y * 0.5f, static_cast<float>(lz)};
    builders[object.kind].box(center, size);
  }
  std::map<std::string, FarMeshData> out;
  for (auto& [kind, builder] : builders) {
    finish_bounds(builder.mesh);
    out[kind] = std::move(builder.mesh);
  }
  return out;
}

Frustum frustum_from_view_projection(const Mat4& vp) {
  const auto row = [&](int r) {
    return Vec4{vp.m[r], vp.m[r + 4], vp.m[r + 8], vp.m[r + 12]};
  };
  const Vec4 r0 = row(0);
  const Vec4 r1 = row(1);
  const Vec4 r2 = row(2);
  const Vec4 r3 = row(3);
  const auto add = [](const Vec4& a, const Vec4& b) {
    return Vec4{a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
  };
  const auto sub = [](const Vec4& a, const Vec4& b) {
    return Vec4{a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
  };
  Frustum frustum;
  frustum.planes[0] = add(r3, r0);   // left
  frustum.planes[1] = sub(r3, r0);   // right
  frustum.planes[2] = add(r3, r1);   // bottom
  frustum.planes[3] = sub(r3, r1);   // top
  frustum.planes[4] = r2;            // near (Vulkan z in [0,1])
  frustum.planes[5] = sub(r3, r2);   // far
  for (Vec4& plane : frustum.planes) {
    const float length = std::sqrt(plane.x * plane.x + plane.y * plane.y + plane.z * plane.z);
    if (length > 0.0f) {
      plane.x /= length;
      plane.y /= length;
      plane.z /= length;
      plane.w /= length;
    }
  }
  return frustum;
}

bool aabb_visible(const Frustum& frustum, const Vec3& bounds_min, const Vec3& bounds_max) {
  for (const Vec4& plane : frustum.planes) {
    const Vec3 p{plane.x >= 0.0f ? bounds_max.x : bounds_min.x,
                 plane.y >= 0.0f ? bounds_max.y : bounds_min.y,
                 plane.z >= 0.0f ? bounds_max.z : bounds_min.z};
    if (plane.x * p.x + plane.y * p.y + plane.z * p.z + plane.w < 0.0f) {
      return false;
    }
  }
  return true;
}

bool project_aabb(const Mat4& view_projection, const Vec3& bounds_min, const Vec3& bounds_max,
                  float& min_x, float& min_y, float& max_x, float& max_y) {
  bool first = true;
  for (int mask = 0; mask < 8; ++mask) {
    const Vec3 corner{(mask & 1) ? bounds_max.x : bounds_min.x,
                      (mask & 2) ? bounds_max.y : bounds_min.y,
                      (mask & 4) ? bounds_max.z : bounds_min.z};
    const Vec4 clip = view_projection * Vec4{corner.x, corner.y, corner.z, 1.0f};
    if (clip.w <= 0.0001f) {
      return false;
    }
    const float nx = clip.x / clip.w;
    const float ny = clip.y / clip.w;
    if (first) {
      min_x = max_x = nx;
      min_y = max_y = ny;
      first = false;
    } else {
      min_x = std::min(min_x, nx);
      max_x = std::max(max_x, nx);
      min_y = std::min(min_y, ny);
      max_y = std::max(max_y, ny);
    }
  }
  min_x = clampf(min_x, -1.0f, 1.0f);
  max_x = clampf(max_x, -1.0f, 1.0f);
  min_y = clampf(min_y, -1.0f, 1.0f);
  max_y = clampf(max_y, -1.0f, 1.0f);
  return true;
}

void ScreenOccluder::clear() {
  for (int i = 0; i < kColumns; ++i) {
    angles_[i] = -1.0e9f;
    depths_[i] = 0.0f;
    covered_[i] = false;
  }
}

namespace {

int column_of(float ndc_x) {
  return std::clamp(static_cast<int>((ndc_x + 1.0f) * 0.5f * ScreenOccluder::kColumns), 0,
                    ScreenOccluder::kColumns - 1);
}

}  // namespace

void ScreenOccluder::add_occluder(const std::vector<OcclusionPoint>& profile) {
  for (const OcclusionPoint& point : profile) {
    const int column = column_of(point.ndc_x);
    if (!covered_[column] || point.elevation_angle > angles_[column]) {
      angles_[column] = point.elevation_angle;
      depths_[column] = point.depth;
      covered_[column] = true;
    }
  }
}

bool ScreenOccluder::is_occluded(const std::vector<OcclusionPoint>& profile) const {
  if (profile.empty()) {
    return false;
  }
  // Highest surface point per column of the candidate chunk.
  float best_angle[kColumns];
  float best_depth[kColumns];
  bool present[kColumns] = {};
  for (int i = 0; i < kColumns; ++i) {
    best_angle[i] = -1.0e9f;
    best_depth[i] = 0.0f;
  }
  for (const OcclusionPoint& point : profile) {
    const int column = column_of(point.ndc_x);
    if (!present[column] || point.elevation_angle > best_angle[column]) {
      best_angle[column] = point.elevation_angle;
      best_depth[column] = point.depth;
      present[column] = true;
    }
  }
  bool any = false;
  for (int column = 0; column < kColumns; ++column) {
    if (!present[column]) {
      continue;
    }
    any = true;
    // Occluded only when a nearer surface rises strictly above this
    // chunk's highest point in the column.
    if (!covered_[column] || angles_[column] <= best_angle[column] + 0.002f ||
        depths_[column] >= best_depth[column]) {
      return false;
    }
  }
  return any;
}

FarHorizonSystem::FarHorizonSystem(FarHorizonConfig config) : config_(std::move(config)) {}

FarHorizonSystem::~FarHorizonSystem() = default;

void FarHorizonSystem::retire_buffer(rhi::BufferHandle buffer) {
  if (buffer != rhi::kInvalidHandle) {
    retired_buffers_.push_back({buffer, 3});
  }
}

void FarHorizonSystem::flush_retired(rhi::Device& device) {
  std::vector<std::pair<rhi::BufferHandle, int>> keep;
  for (auto& [buffer, ttl] : retired_buffers_) {
    if (--ttl <= 0) {
      device.destroy_buffer(buffer);
    } else {
      keep.push_back({buffer, ttl});
    }
  }
  retired_buffers_ = std::move(keep);
}

void FarHorizonSystem::destroy_chunk_render(rhi::Device& device, ChunkRender& render) {
  (void)device;  // destruction is deferred through retire_buffer
  retire_buffer(render.terrain.vertex_buffer);
  retire_buffer(render.terrain.index_buffer);
  for (auto& [kind, mesh] : render.objects) {
    (void)kind;
    retire_buffer(mesh.vertex_buffer);
    retire_buffer(mesh.index_buffer);
  }
  render = ChunkRender{};
}

void FarHorizonSystem::shutdown(rhi::Device& device) {
  device.wait_idle();
  for (auto& [coord, render] : cache_) {
    (void)coord;
    destroy_chunk_render(device, render);
  }
  cache_.clear();
  for (auto& [buffer, ttl] : retired_buffers_) {
    (void)ttl;
    device.destroy_buffer(buffer);
  }
  retired_buffers_.clear();
  for (Material& material : scene_.materials) {
    device.destroy_buffer(material.uniform_buffer);
    for (int slot = 0; slot < 2; ++slot) {
      device.destroy_descriptor_set(material.descriptor_sets[slot]);
      material.descriptor_sets[slot] = rhi::kInvalidHandle;
      material.gpu_ready[slot] = false;
    }
    material.uniform_buffer = rhi::kInvalidHandle;
  }
  scene_.meshes.clear();
  scene_.nodes.clear();
  scene_.roots.clear();
}

Result<Mesh> FarHorizonSystem::upload_mesh(rhi::Device& device, const FarMeshData& data,
                                           const std::string& name, int material_index) {
  Mesh mesh;
  mesh.name = name;
  mesh.material_index = material_index;
  mesh.vertex_count = static_cast<std::uint32_t>(data.vertices.size());
  mesh.index_count = static_cast<std::uint32_t>(data.indices.size());
  mesh.index32 = true;
  mesh.bounds_min = data.bounds_min;
  mesh.bounds_max = data.bounds_max;
  rhi::BufferDesc vertex_desc;
  vertex_desc.size = data.vertices.size() * sizeof(Vertex);
  vertex_desc.usage = rhi::BufferUsage::Vertex;
  auto vertex_buffer = device.create_buffer(vertex_desc, data.vertices.data());
  if (!vertex_buffer.ok()) {
    return vertex_buffer.error();
  }
  mesh.vertex_buffer = vertex_buffer.value();
  rhi::BufferDesc index_desc;
  index_desc.size = data.indices.size() * sizeof(std::uint32_t);
  index_desc.usage = rhi::BufferUsage::Index;
  auto index_buffer = device.create_buffer(index_desc, data.indices.data());
  if (!index_buffer.ok()) {
    device.destroy_buffer(mesh.vertex_buffer);
    return index_buffer.error();
  }
  mesh.index_buffer = index_buffer.value();
  return mesh;
}

int FarHorizonSystem::material_index_for(const std::string& kind) const {
  if (kind == "tree") return 1;
  if (kind == "rock") return 2;
  if (kind == "structure") return 3;
  return 4;  // prop
}

std::optional<LodTier> FarHorizonSystem::chunk_tier(world::ChunkCoord coord) const {
  auto it = cache_.find(coord);
  if (it != cache_.end()) {
    return it->second.tier;
  }
  auto prev = previous_tiers_.find(coord);
  if (prev != previous_tiers_.end()) {
    return prev->second;
  }
  return std::nullopt;
}

Scene& FarHorizonSystem::sync(rhi::Device& device, const world::WorldPartition& partition,
                              const world::FloatingOrigin& floating_origin, const Camera& camera,
                              std::uint32_t viewport_width, std::uint32_t viewport_height) {
  flush_retired(device);
  if (!materials_ready_) {
    const auto make_material = [](const char* name, const Vec4& color, float roughness) {
      Material material;
      material.name = name;
      material.base_color_factor = color;
      material.metallic_factor = 0.0f;
      material.roughness_factor = roughness;
      return material;
    };
    scene_.materials.push_back(make_material("terrain", {0.32f, 0.42f, 0.22f, 1.0f}, 0.95f));
    scene_.materials.push_back(make_material("tree", {0.13f, 0.35f, 0.13f, 1.0f}, 0.9f));
    scene_.materials.push_back(make_material("rock", {0.42f, 0.42f, 0.45f, 1.0f}, 0.85f));
    scene_.materials.push_back(make_material("structure", {0.68f, 0.58f, 0.42f, 1.0f}, 0.8f));
    scene_.materials.push_back(make_material("prop", {0.30f, 0.35f, 0.62f, 1.0f}, 0.7f));
    scene_.directional_light.direction_to_light = Vec3{0.45f, 0.85f, 0.3f}.normalized();
    scene_.directional_light.color = {3.2f, 3.0f, 2.8f};
    scene_.point_light.intensity = 0.0f;
    materials_ready_ = true;
  }

  const std::uint64_t built_total_before = stats_.meshes_built_total;
  stats_ = FarHorizonStats{};
  stats_.meshes_built_total = built_total_before;
  const auto sync_start = std::chrono::steady_clock::now();

  const std::vector<world::ChunkCoord> loaded = partition.loaded_chunks();
  stats_.resident_chunks = loaded.size();
  const Vec3 camera_pos = camera.position();
  const float aspect = viewport_height > 0
                           ? static_cast<float>(viewport_width) / static_cast<float>(viewport_height)
                           : 1.0f;
  const Mat4 view_projection = camera.projection_matrix(aspect) * camera.view_matrix();
  const Frustum frustum = frustum_from_view_projection(view_projection);

  // Observer height above the surface for the horizon model: camera
  // height minus terrain height under the camera when available.
  double observer_height = camera_pos.y;
  {
    const world::WorldPosition camera_world = floating_origin.to_world(camera_pos);
    const world::ChunkCoord camera_chunk = world::chunk_of(camera_world);
    if (const world::ChunkContent* content = partition.content(camera_chunk)) {
      const world::WorldPosition local = world::local_in_chunk(camera_world);
      observer_height -= sample_height(*content, local.x, local.z);
    }
  }
  observer_height = std::max(observer_height, 0.0);
  const double horizon_distance = config_.horizon->horizon_distance_m(observer_height);

  struct Candidate {
    world::ChunkCoord coord;
    const world::ChunkContent* content;
    Vec3 render_origin;
    Vec3 bounds_min;
    Vec3 bounds_max;
    double distance;
  };
  std::vector<Candidate> candidates;
  for (world::ChunkCoord coord : loaded) {
    const world::ChunkContent* content = partition.content(coord);
    if (content == nullptr) {
      continue;
    }
    const Vec3 render_origin = floating_origin.to_render(world::chunk_origin(coord));
    float h_min = 0.0f;
    float h_max = 0.0f;
    if (!content->height_grid.empty()) {
      h_min = *std::min_element(content->height_grid.begin(), content->height_grid.end());
      h_max = *std::max_element(content->height_grid.begin(), content->height_grid.end());
    }
    const Vec3 center{render_origin.x + 250.0f, render_origin.y + (h_min + h_max) * 0.5f,
                      render_origin.z + 250.0f};
    const double dx = static_cast<double>(center.x - camera_pos.x);
    const double dz = static_cast<double>(center.z - camera_pos.z);
    const double distance = std::sqrt(dx * dx + dz * dz);
    if (distance > config_.max_view_distance_m) {
      ++stats_.culled_distance;
      continue;
    }
    if (distance - kChunkDiagonalM * 0.5 > horizon_distance) {
      ++stats_.culled_horizon;
      continue;
    }
    const float drop = static_cast<float>(config_.horizon->curvature_drop_m(distance));
    Candidate candidate;
    candidate.coord = coord;
    candidate.content = content;
    candidate.render_origin = render_origin;
    candidate.bounds_min = Vec3{render_origin.x, render_origin.y + h_min - drop, render_origin.z};
    candidate.bounds_max = Vec3{render_origin.x + 500.0f, render_origin.y + h_max + 12.0f - drop,
                                render_origin.z + 500.0f};
    candidate.distance = distance;
    if (!aabb_visible(frustum, candidate.bounds_min, candidate.bounds_max)) {
      ++stats_.culled_frustum;
      continue;
    }
    candidates.push_back(candidate);
  }
  std::sort(candidates.begin(), candidates.end(),
            [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });

  ScreenOccluder occluder;
  occluder.clear();
  std::vector<const Candidate*> visible;
  // Heightfield occlusion profile: project the chunk's real surface
  // points (height samples + object tops) into screen columns with
  // elevation angles. Candidates are processed near-to-far.
  const auto build_profile = [&](const Candidate& candidate) {
    std::vector<OcclusionPoint> profile;
    const auto add_point = [&](const Vec3& point) {
      const Vec4 clip = view_projection * Vec4{point.x, point.y, point.z, 1.0f};
      if (clip.w <= 0.0001f) {
        return;
      }
      const double dx = static_cast<double>(point.x - camera_pos.x);
      const double dz = static_cast<double>(point.z - camera_pos.z);
      const double ground = std::sqrt(dx * dx + dz * dz);
      OcclusionPoint occlusion_point;
      occlusion_point.ndc_x = clip.x / clip.w;
      occlusion_point.elevation_angle =
          static_cast<float>(std::atan2(static_cast<double>(point.y - camera_pos.y),
                                        std::max(ground, 0.1)));
      occlusion_point.depth = static_cast<float>(ground);
      profile.push_back(occlusion_point);
    };
    for (int gz = 0; gz < world::kHeightGridSize; gz += 2) {
      for (int gx = 0; gx < world::kHeightGridSize; gx += 2) {
        const float lx = static_cast<float>(gx * kGridSpacingM);
        const float lz = static_cast<float>(gz * kGridSpacingM);
        const float h = sample_height(*candidate.content, lx, lz);
        add_point(Vec3{candidate.render_origin.x + lx, candidate.render_origin.y + h,
                       candidate.render_origin.z + lz});
      }
    }
    const world::WorldPosition chunk_origin = world::chunk_origin(candidate.coord);
    for (const world::GeneratedObject& object : candidate.content->objects) {
      const float lx = static_cast<float>(object.position.x - chunk_origin.x);
      const float lz = static_cast<float>(object.position.z - chunk_origin.z);
      const float top = sample_height(*candidate.content, lx, lz) + kind_size(object.kind).y;
      add_point(Vec3{candidate.render_origin.x + lx, candidate.render_origin.y + top,
                     candidate.render_origin.z + lz});
    }
    return profile;
  };
  for (const Candidate& candidate : candidates) {
    const std::vector<OcclusionPoint> profile = build_profile(candidate);
    if (occluder.is_occluded(profile)) {
      ++stats_.culled_occlusion;
      continue;
    }
    occluder.add_occluder(profile);
    visible.push_back(&candidate);
  }

  scene_.meshes.clear();
  scene_.nodes.clear();
  scene_.roots.clear();
  double build_ms = 0.0;
  for (const Candidate* candidate : visible) {
    const double importance =
        screen_space_importance(candidate->distance, camera.fov_y, viewport_height);
    std::optional<LodTier> previous;
    auto prev_it = previous_tiers_.find(candidate->coord);
    if (prev_it != previous_tiers_.end()) {
      previous = prev_it->second;
    }
    const LodChoice choice = choose_tier(importance, previous, config_);
    previous_tiers_[candidate->coord] = choice.tier;
    const int morph_bucket = static_cast<int>(std::lround(choice.morph * 4.0));
    const std::uint64_t load_count = partition.load_count(candidate->coord);

    ChunkRender& render = cache_[candidate->coord];
    const bool stale = render.morph_bucket != morph_bucket || render.tier != choice.tier ||
                       render.load_count != load_count ||
                       render.terrain.vertex_buffer == rhi::kInvalidHandle;
    if (stale) {
      const auto build_start = std::chrono::steady_clock::now();
      destroy_chunk_render(device, render);
      FarMeshData terrain = build_terrain_mesh(*candidate->content, choice.tier, choice.morph,
                                               config_);
      auto terrain_mesh = upload_mesh(device, terrain, "terrain", 0);
      if (!terrain_mesh.ok()) {
        continue;
      }
      render.terrain = terrain_mesh.value();
      render.gpu_bytes = terrain.vertices.size() * sizeof(Vertex) +
                         terrain.indices.size() * sizeof(std::uint32_t);
      for (auto& [kind, data] : build_object_meshes(*candidate->content, choice.tier)) {
        auto object_mesh = upload_mesh(device, data, kind, material_index_for(kind));
        if (object_mesh.ok()) {
          render.gpu_bytes += data.vertices.size() * sizeof(Vertex) +
                              data.indices.size() * sizeof(std::uint32_t);
          render.objects[kind] = object_mesh.value();
        }
      }
      render.tier = choice.tier;
      render.morph_bucket = morph_bucket;
      render.load_count = load_count;
      render.bounds_min = terrain.bounds_min;
      render.bounds_max = terrain.bounds_max;
      ++stats_.meshes_built_total;
      build_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                            build_start)
                      .count();
    }

    const int tier_index = static_cast<int>(choice.tier);
    ++stats_.tier_chunks[tier_index];
    std::uint64_t triangles = render.terrain.index_count / 3;
    for (const auto& [kind, mesh] : render.objects) {
      (void)kind;
      triangles += mesh.index_count / 3;
    }
    stats_.tier_triangles[tier_index] += triangles;
    stats_.total_triangles += triangles;

    const auto add_node = [&](const Mesh& mesh) {
      Node node;
      node.name = mesh.name;
      node.mesh_index = static_cast<int>(scene_.meshes.size());
      node.transform.position = candidate->render_origin;
      scene_.meshes.push_back(mesh);
      scene_.roots.push_back(static_cast<int>(scene_.nodes.size()));
      scene_.nodes.push_back(node);
      ++stats_.draw_calls;
    };
    add_node(render.terrain);
    for (const auto& [kind, mesh] : render.objects) {
      (void)kind;
      add_node(mesh);
    }
  }
  stats_.visible_chunks = visible.size();
  stats_.cpu_build_ms_last_sync = build_ms;

  // Evict GPU meshes for chunks that left residency.
  std::vector<world::ChunkCoord> evict;
  for (const auto& [coord, render] : cache_) {
    (void)render;
    if (std::find(loaded.begin(), loaded.end(), coord) == loaded.end()) {
      evict.push_back(coord);
    }
  }
  for (world::ChunkCoord coord : evict) {
    destroy_chunk_render(device, cache_[coord]);
    cache_.erase(coord);
    previous_tiers_.erase(coord);
  }
  for (const auto& [coord, render] : cache_) {
    (void)coord;
    stats_.gpu_bytes += render.gpu_bytes;
  }

  scene_.camera = camera;
  scene_.compute_bounds();
  (void)sync_start;
  return scene_;
}

}  // namespace wf::far_horizon
