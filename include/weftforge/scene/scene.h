#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"

namespace wf {

struct Vertex {
  float position[3];
  float normal[3];
  float uv[2];
  float tangent[4];  // xyz + handedness w
};
static_assert(sizeof(Vertex) == 48, "Vertex layout must stay 48 bytes");

struct Material {
  std::string name;
  Vec4 base_color_factor{1.0f, 1.0f, 1.0f, 1.0f};
  float metallic_factor = 1.0f;
  float roughness_factor = 1.0f;
  Vec3 emissive_factor{0.0f, 0.0f, 0.0f};
  rhi::ImageHandle base_color_texture = rhi::kInvalidHandle;
  rhi::ImageHandle metallic_roughness_texture = rhi::kInvalidHandle;
  rhi::ImageHandle normal_texture = rhi::kInvalidHandle;
  rhi::ImageHandle emissive_texture = rhi::kInvalidHandle;
  rhi::ImageHandle occlusion_texture = rhi::kInvalidHandle;
  // Renderer-managed GPU state (per frame slot, kFrameSlots = 2).
  rhi::BufferHandle uniform_buffer = rhi::kInvalidHandle;
  rhi::DescriptorSetHandle descriptor_sets[2] = {rhi::kInvalidHandle, rhi::kInvalidHandle};
  bool gpu_ready[2] = {false, false};
};

struct Mesh {
  std::string name;
  rhi::BufferHandle vertex_buffer = rhi::kInvalidHandle;
  rhi::BufferHandle index_buffer = rhi::kInvalidHandle;
  std::uint32_t index_count = 0;
  bool index32 = true;
  std::uint32_t vertex_count = 0;
  int material_index = -1;
  Vec3 bounds_min{0.0f, 0.0f, 0.0f};
  Vec3 bounds_max{0.0f, 0.0f, 0.0f};
};

struct Node {
  std::string name;
  Transform transform;
  bool has_matrix = false;
  Mat4 matrix = Mat4::identity();  // used when has_matrix (glTF node.matrix)
  int mesh_index = -1;
  std::vector<int> children;
  int parent = -1;
  Mat4 world_matrix = Mat4::identity();

  Mat4 local_matrix() const { return has_matrix ? matrix : transform.to_mat4(); }
};

struct DirectionalLight {
  Vec3 direction_to_light{0.4f, 0.8f, 0.35f};
  Vec3 color{3.0f, 2.9f, 2.7f};
};

struct PointLight {
  Vec3 position{2.0f, 2.0f, 2.0f};
  Vec3 color{1.0f, 0.9f, 0.8f};
  float intensity = 8.0f;
  float range = 20.0f;
};

struct Camera {
  Vec3 target{0.0f, 0.0f, 0.0f};
  float yaw = 0.6f;    // radians around Y
  float pitch = 0.35f; // radians above horizon
  float distance = 4.0f;
  float fov_y = 0.7853981f;
  float near_plane = 0.05f;
  float far_plane = 200.0f;

  Vec3 position() const;
  Mat4 view_matrix() const;
  Mat4 projection_matrix(float aspect) const;
  void update_from_input(const InputState& input, float delta_seconds);
  void frame_bounds(const Vec3& bounds_min, const Vec3& bounds_max);
};

struct DrawItem {
  const Mesh* mesh = nullptr;
  const Material* material = nullptr;
  Mat4 model = Mat4::identity();
  // Scene node index this draw came from (WF-M6-015:
  // motion-vector production keys previous-frame models
  // by node). -1 when not node-sourced.
  int node_index = -1;
};

struct Scene {
  std::vector<Node> nodes;
  std::vector<int> roots;
  std::vector<Mesh> meshes;
  std::vector<Material> materials;
  std::vector<rhi::ImageHandle> owned_textures;
  DirectionalLight directional_light;
  PointLight point_light;
  // M6 stage 3 (WF-M6-012): additional point lights consumed
  // by the Forward+ renderer. The legacy single point_light
  // stays for the legacy Renderer; Forward+ uses point_lights
  // when non-empty and falls back to {point_light} otherwise.
  std::vector<PointLight> point_lights;
  Camera camera;
  Vec3 bounds_min{0.0f, 0.0f, 0.0f};
  Vec3 bounds_max{0.0f, 0.0f, 0.0f};

  void compute_world_matrices();
  std::vector<DrawItem> collect_draws() const;
  void compute_bounds();
  void release_gpu(rhi::Device& device);
};

// Builds a simple scene (ground plane + boxes) for shadow/lighting tests and
// as a fallback demo. Meshes/materials are uploaded through the RHI.
Result<Scene> make_test_scene(rhi::Device& device);

}  // namespace wf
