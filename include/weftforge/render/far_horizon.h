#pragma once

// WEFTFORGE render: WEFT FAR HORIZON (WF-M4-006, ADR-0011).
//
// Far-field rendering from real chunk data: each resident 500 m chunk
// gets an L0-L3 LOD/HLOD representation generated from its own
// height grid and object list (never a skybox or static image):
//   L0: full 17x17 height mesh + every object
//   L1: 9x9 mesh + trees/structures
//   L2: 5x5 mesh + structures
//   L3: 3x3 HLOD proxy mesh + structure proxies
// Tier selection uses screen-space importance (projected chunk size
// in pixels) with hysteresis; within a transition band the mesh
// geomorphs (heights blend from the coarser surface to the tier
// surface) so near<->far switches have no pop-in holes. Border skirts
// hide T-junction cracks between chunks at different tiers.
//
// Culling: frustum (VP planes), chunk-level screen-space occlusion
// (conservative occluder grid), and horizon distance via an
// IHorizonModel. The horizon model is the M8 extension seam for
// earth-curvature horizon distance and ocean-to-horizon grading
// (owner addendum I/G): M4 ships the flat default and consumes the
// interface in culling/bounds math; M8 replaces the model.

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"
#include "weftforge/world/partition.h"

namespace wf::far_horizon {

enum class LodTier : int { L0 = 0, L1 = 1, L2 = 2, L3 = 3 };

// M8 extension seam: observer-height horizon distance + curvature
// drop. Implementations must be pure functions of their inputs.
class IHorizonModel {
 public:
  virtual ~IHorizonModel() = default;
  // Distance at which the surface falls below the visual horizon for
  // an observer at `observer_height_m` above the surface.
  virtual double horizon_distance_m(double observer_height_m) const = 0;
  // How far the surface drops below the observer's tangent plane at
  // `distance_m` (0 for a flat world).
  virtual double curvature_drop_m(double distance_m) const = 0;
};

// Flat-world default used until M8 (WEFT SKY/OCEAN) supplies the
// earth-curvature model. Explicitly not a curvature implementation.
class FlatHorizonModel final : public IHorizonModel {
 public:
  double horizon_distance_m(double) const override { return 1.0e12; }
  double curvature_drop_m(double) const override { return 0.0; }
};

struct FarHorizonConfig {
  // Screen-space importance thresholds (projected chunk diagonal, px).
  double l0_min_importance_px = 700.0;
  double l1_min_importance_px = 220.0;
  double l2_min_importance_px = 60.0;
  // Geomorph band above each threshold, as a ratio of the threshold.
  double transition_band_ratio = 0.30;
  // Tier hysteresis around thresholds, as a ratio of the threshold.
  double hysteresis_ratio = 0.12;
  double max_view_distance_m = 24000.0;
  double skirt_depth_m = 10.0;
  std::shared_ptr<const IHorizonModel> horizon = std::make_shared<FlatHorizonModel>();
};

struct LodChoice {
  LodTier tier = LodTier::L3;
  // 0 = coarser-tier surface, 1 = this tier's exact surface.
  double morph = 1.0;
};

// Projected size of a chunk diagonal in pixels at `distance_m`.
double screen_space_importance(double distance_m, float fov_y_radians,
                               std::uint32_t viewport_height_px);

// Tier for an importance value, with hysteresis against the previous
// tier and geomorph factor inside the transition band.
LodChoice choose_tier(double importance_px, std::optional<LodTier> previous,
                      const FarHorizonConfig& config);

// Height sampling helpers (chunk-local meters in [0,500]).
float sample_height(const world::ChunkContent& content, double local_x, double local_z);
float sample_height_coarse(const world::ChunkContent& content, double local_x, double local_z,
                           int coarse_step);

struct FarMeshData {
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
  Vec3 bounds_min{0.0f, 0.0f, 0.0f};
  Vec3 bounds_max{0.0f, 0.0f, 0.0f};
  std::uint32_t triangle_count() const {
    return static_cast<std::uint32_t>(indices.size() / 3);
  }
};

// Terrain mesh for a chunk at a tier/morph. Vertices are chunk-local
// (x/z in [0,500], y = height). Includes border skirts.
FarMeshData build_terrain_mesh(const world::ChunkContent& content, LodTier tier, double morph,
                               const FarHorizonConfig& config);

// Merged object proxy meshes per kind, tier-filtered (far tiers cull
// small kinds). Empty kinds are omitted.
std::map<std::string, FarMeshData> build_object_meshes(const world::ChunkContent& content,
                                                       LodTier tier);

// --- Culling ---------------------------------------------------------
struct Frustum {
  Vec4 planes[6];  // normalized; inside when dot(plane, p) >= 0 for all
};

Frustum frustum_from_view_projection(const Mat4& view_projection);
bool aabb_visible(const Frustum& frustum, const Vec3& bounds_min, const Vec3& bounds_max);

// Conservative heightfield occlusion (horizon mapping): each chunk
// contributes a screen-column profile of its actual surface points
// (height samples + object tops) as (NDC x, elevation angle, depth).
// A chunk is occluded only when, in every column it occupies, a
// nearer chunk's surface rises above its own highest surface point.
// Using real surface points (not AABB rects) prevents false culls
// through valleys.
struct OcclusionPoint {
  float ndc_x = 0.0f;
  float elevation_angle = 0.0f;  // radians above camera horizontal
  float depth = 0.0f;            // ground distance from camera
};

class ScreenOccluder {
 public:
  static constexpr int kColumns = 128;
  void clear();
  void add_occluder(const std::vector<OcclusionPoint>& profile);
  bool is_occluded(const std::vector<OcclusionPoint>& profile) const;

 private:
  float angles_[kColumns];
  float depths_[kColumns];
  bool covered_[kColumns] = {};
};

// Projects an AABB to an NDC screen rect; false when behind the camera.
bool project_aabb(const Mat4& view_projection, const Vec3& bounds_min, const Vec3& bounds_max,
                  float& min_x, float& min_y, float& max_x, float& max_y);

// --- Render system ---------------------------------------------------
struct FarHorizonStats {
  std::size_t resident_chunks = 0;
  std::size_t visible_chunks = 0;
  std::size_t tier_chunks[4] = {};
  std::uint64_t tier_triangles[4] = {};
  std::uint64_t total_triangles = 0;
  std::uint64_t draw_calls = 0;
  std::size_t culled_frustum = 0;
  std::size_t culled_occlusion = 0;
  std::size_t culled_horizon = 0;
  std::size_t culled_distance = 0;
  std::uint64_t meshes_built_total = 0;
  double cpu_build_ms_last_sync = 0.0;
  std::uint64_t gpu_bytes = 0;
};

// Owns GPU meshes for resident chunks and projects them into a Scene
// (render-space via the instance floating origin). The returned Scene
// references system-owned buffers: never call Scene::release_gpu on
// it; call shutdown() instead.
class FarHorizonSystem {
 public:
  explicit FarHorizonSystem(FarHorizonConfig config = {});
  ~FarHorizonSystem();
  FarHorizonSystem(const FarHorizonSystem&) = delete;
  FarHorizonSystem& operator=(const FarHorizonSystem&) = delete;

  void shutdown(rhi::Device& device);

  // Rebuilds the scene view for the partition's resident chunks as
  // seen by `camera` (render space) at the given viewport size.
  Scene& sync(rhi::Device& device, const world::WorldPartition& partition,
              const world::FloatingOrigin& floating_origin, const Camera& camera,
              std::uint32_t viewport_width, std::uint32_t viewport_height);

  const FarHorizonStats& stats() const { return stats_; }
  std::optional<LodTier> chunk_tier(world::ChunkCoord coord) const;

 private:
  struct ChunkRender {
    LodTier tier = LodTier::L3;
    int morph_bucket = -1;
    std::uint64_t load_count = 0;
    Mesh terrain;
    std::map<std::string, Mesh> objects;
    Vec3 bounds_min{0.0f, 0.0f, 0.0f};
    Vec3 bounds_max{0.0f, 0.0f, 0.0f};
    std::uint64_t gpu_bytes = 0;
  };

  Result<Mesh> upload_mesh(rhi::Device& device, const FarMeshData& data, const std::string& name,
                           int material_index);
  void destroy_chunk_render(rhi::Device& device, ChunkRender& render);
  int material_index_for(const std::string& kind) const;
  // Retired GPU buffers are destroyed after a few syncs so in-flight
  // frames (2 frame slots) never reference freed memory.
  void retire_buffer(rhi::BufferHandle buffer);
  void flush_retired(rhi::Device& device);

  FarHorizonConfig config_;
  Scene scene_;
  bool materials_ready_ = false;
  std::map<world::ChunkCoord, ChunkRender> cache_;
  std::map<world::ChunkCoord, LodTier> previous_tiers_;
  std::vector<std::pair<rhi::BufferHandle, int>> retired_buffers_;
  FarHorizonStats stats_;
};

}  // namespace wf::far_horizon
