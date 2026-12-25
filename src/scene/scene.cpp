#include "weftforge/scene/scene.h"

#include <algorithm>
#include <cmath>

namespace wf {

Vec3 Camera::position() const {
  const float cp = std::cos(pitch);
  return {target.x + distance * cp * std::sin(yaw),
          target.y + distance * std::sin(pitch),
          target.z + distance * cp * std::cos(yaw)};
}

Mat4 Camera::view_matrix() const {
  return Mat4::look_at(position(), target, {0.0f, 1.0f, 0.0f});
}

Mat4 Camera::projection_matrix(float aspect) const {
  return Mat4::perspective(fov_y, aspect, near_plane, far_plane);
}

void Camera::update_from_input(const InputState& input, float delta_seconds) {
  if (input.mouse_left) {
    yaw -= input.mouse_dx * 0.005f;
    pitch += input.mouse_dy * 0.005f;
    const float limit = 1.45f;
    pitch = std::clamp(pitch, -limit, limit);
  }
  if (input.wheel != 0.0f) {
    distance *= std::pow(0.9f, input.wheel);
    distance = std::clamp(distance, 0.2f, 200.0f);
  }
  const float speed = distance * 0.8f * delta_seconds;
  const Vec3 forward = (target - position()).normalized();
  const Vec3 right = forward.cross({0.0f, 1.0f, 0.0f}).normalized();
  if (input.key_down(KeyCode::W)) target = target + forward * speed;
  if (input.key_down(KeyCode::S)) target = target - forward * speed;
  if (input.key_down(KeyCode::A)) target = target - right * speed;
  if (input.key_down(KeyCode::D)) target = target + right * speed;
  if (input.key_down(KeyCode::Q)) target.y -= speed;
  if (input.key_down(KeyCode::E)) target.y += speed;
}

void Camera::frame_bounds(const Vec3& bounds_min, const Vec3& bounds_max) {
  target = {(bounds_min.x + bounds_max.x) * 0.5f, (bounds_min.y + bounds_max.y) * 0.5f,
            (bounds_min.z + bounds_max.z) * 0.5f};
  const Vec3 extent = bounds_max - bounds_min;
  const float radius = std::max(extent.length() * 0.5f, 0.1f);
  distance = radius / std::tan(fov_y * 0.5f) * 1.15f;
  near_plane = std::max(radius * 0.01f, 0.01f);
  far_plane = radius * 40.0f + 10.0f;
}

namespace {

void compute_world_recursive(Scene& scene, int index, const Mat4& parent_world) {
  Node& node = scene.nodes[static_cast<std::size_t>(index)];
  node.world_matrix = parent_world * node.local_matrix();
  for (int child : node.children) {
    compute_world_recursive(scene, child, node.world_matrix);
  }
}

void collect_recursive(const Scene& scene, int index, std::vector<DrawItem>& out) {
  const Node& node = scene.nodes[static_cast<std::size_t>(index)];
  if (node.mesh_index >= 0 && static_cast<std::size_t>(node.mesh_index) < scene.meshes.size()) {
    const Mesh& mesh = scene.meshes[static_cast<std::size_t>(node.mesh_index)];
    const Material* material = nullptr;
    if (mesh.material_index >= 0 &&
        static_cast<std::size_t>(mesh.material_index) < scene.materials.size()) {
      material = &scene.materials[static_cast<std::size_t>(mesh.material_index)];
    }
    out.push_back(DrawItem{&mesh, material, node.world_matrix, index});
  }
  for (int child : node.children) {
    collect_recursive(scene, child, out);
  }
}

}  // namespace

void Scene::compute_world_matrices() {
  for (int root : roots) {
    compute_world_recursive(*this, root, Mat4::identity());
  }
}

std::vector<DrawItem> Scene::collect_draws() const {
  std::vector<DrawItem> out;
  for (int root : roots) {
    collect_recursive(*this, root, out);
  }
  return out;
}

void Scene::compute_bounds() {
  compute_world_matrices();
  bool first = true;
  for (const DrawItem& draw : collect_draws()) {
    const Vec3 corners[2] = {draw.mesh->bounds_min, draw.mesh->bounds_max};
    for (int mask = 0; mask < 8; ++mask) {
      const Vec3 corner{(mask & 1) ? corners[1].x : corners[0].x,
                        (mask & 2) ? corners[1].y : corners[0].y,
                        (mask & 4) ? corners[1].z : corners[0].z};
      const Vec3 world = draw.model.transform_point(corner);
      if (first) {
        bounds_min = world;
        bounds_max = world;
        first = false;
      } else {
        bounds_min.x = std::min(bounds_min.x, world.x);
        bounds_min.y = std::min(bounds_min.y, world.y);
        bounds_min.z = std::min(bounds_min.z, world.z);
        bounds_max.x = std::max(bounds_max.x, world.x);
        bounds_max.y = std::max(bounds_max.y, world.y);
        bounds_max.z = std::max(bounds_max.z, world.z);
      }
    }
  }
}

void Scene::release_gpu(rhi::Device& device) {
  for (Mesh& mesh : meshes) {
    device.destroy_buffer(mesh.vertex_buffer);
    device.destroy_buffer(mesh.index_buffer);
    mesh.vertex_buffer = rhi::kInvalidHandle;
    mesh.index_buffer = rhi::kInvalidHandle;
  }
  for (Material& material : materials) {
    device.destroy_buffer(material.uniform_buffer);
    for (int slot = 0; slot < 2; ++slot) {
      device.destroy_descriptor_set(material.descriptor_sets[slot]);
      material.descriptor_sets[slot] = rhi::kInvalidHandle;
      material.gpu_ready[slot] = false;
    }
    material.uniform_buffer = rhi::kInvalidHandle;
  }
  for (rhi::ImageHandle texture : owned_textures) {
    device.destroy_image(texture);
  }
  owned_textures.clear();
}

namespace {

struct BoxBuilder {
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;

  void quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& normal) {
    const auto base = static_cast<std::uint32_t>(vertices.size());
    const Vec3 tangent = (b - a).normalized();
    const Vec3 pts[4] = {a, b, c, d};
    const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 4; ++i) {
      Vertex vertex{};
      vertex.position[0] = pts[i].x;
      vertex.position[1] = pts[i].y;
      vertex.position[2] = pts[i].z;
      vertex.normal[0] = normal.x;
      vertex.normal[1] = normal.y;
      vertex.normal[2] = normal.z;
      vertex.uv[0] = uvs[i][0];
      vertex.uv[1] = uvs[i][1];
      vertex.tangent[0] = tangent.x;
      vertex.tangent[1] = tangent.y;
      vertex.tangent[2] = tangent.z;
      vertex.tangent[3] = 1.0f;
      vertices.push_back(vertex);
    }
    const Vec3 geometric_normal = (b - a).cross(c - a);
    if (geometric_normal.dot(normal) >= 0.0f) {
      indices.insert(indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    } else {
      indices.insert(indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
    }
  }

  void box(const Vec3& center, const Vec3& size) {
    const float x0 = center.x - size.x * 0.5f, x1 = center.x + size.x * 0.5f;
    const float y0 = center.y - size.y * 0.5f, y1 = center.y + size.y * 0.5f;
    const float z0 = center.z - size.z * 0.5f, z1 = center.z + size.z * 0.5f;
    quad({x0, y1, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y1, z1}, {0, 1, 0});    // top
    quad({x0, y0, z1}, {x1, y0, z1}, {x1, y0, z0}, {x0, y0, z0}, {0, -1, 0});  // bottom
    quad({x0, y0, z1}, {x0, y1, z1}, {x1, y1, z1}, {x1, y0, z1}, {0, 0, 1});   // front
    quad({x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0}, {x0, y0, z0}, {0, 0, -1});  // back
    quad({x1, y0, z1}, {x1, y1, z1}, {x1, y1, z0}, {x1, y0, z0}, {1, 0, 0});   // right
    quad({x0, y0, z0}, {x0, y1, z0}, {x0, y1, z1}, {x0, y0, z1}, {-1, 0, 0});  // left
  }
};

Result<Mesh> upload_mesh(rhi::Device& device, const BoxBuilder& builder, const std::string& name,
                         int material_index) {
  Mesh mesh;
  mesh.name = name;
  mesh.material_index = material_index;
  mesh.vertex_count = static_cast<std::uint32_t>(builder.vertices.size());
  mesh.index_count = static_cast<std::uint32_t>(builder.indices.size());
  mesh.index32 = true;
  bool first = true;
  for (const Vertex& vertex : builder.vertices) {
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
  rhi::BufferDesc vertex_desc;
  vertex_desc.size = builder.vertices.size() * sizeof(Vertex);
  vertex_desc.usage = rhi::BufferUsage::Vertex;
  auto vertex_buffer = device.create_buffer(vertex_desc, builder.vertices.data());
  if (!vertex_buffer.ok()) {
    return vertex_buffer.error();
  }
  mesh.vertex_buffer = vertex_buffer.value();
  rhi::BufferDesc index_desc;
  index_desc.size = builder.indices.size() * sizeof(std::uint32_t);
  index_desc.usage = rhi::BufferUsage::Index;
  auto index_buffer = device.create_buffer(index_desc, builder.indices.data());
  if (!index_buffer.ok()) {
    device.destroy_buffer(mesh.vertex_buffer);
    return index_buffer.error();
  }
  mesh.index_buffer = index_buffer.value();
  return mesh;
}

}  // namespace

Result<Scene> make_test_scene(rhi::Device& device) {
  Scene scene;

  Material ground_material;
  ground_material.name = "ground";
  ground_material.base_color_factor = {0.55f, 0.55f, 0.58f, 1.0f};
  ground_material.metallic_factor = 0.0f;
  ground_material.roughness_factor = 0.9f;
  scene.materials.push_back(ground_material);

  Material box_material;
  box_material.name = "box";
  box_material.base_color_factor = {0.75f, 0.35f, 0.25f, 1.0f};
  box_material.metallic_factor = 0.1f;
  box_material.roughness_factor = 0.45f;
  scene.materials.push_back(box_material);

  Material metal_material;
  metal_material.name = "metal";
  metal_material.base_color_factor = {0.9f, 0.85f, 0.8f, 1.0f};
  metal_material.metallic_factor = 1.0f;
  metal_material.roughness_factor = 0.25f;
  scene.materials.push_back(metal_material);

  BoxBuilder ground;
  ground.quad({-6, 0, -6}, {6, 0, -6}, {6, 0, 6}, {-6, 0, 6}, {0, 1, 0});
  auto ground_mesh = upload_mesh(device, ground, "ground", 0);
  if (!ground_mesh.ok()) {
    return ground_mesh.error();
  }
  scene.meshes.push_back(ground_mesh.value());

  BoxBuilder box;
  box.box({0.0f, 0.75f, 0.0f}, {1.5f, 1.5f, 1.5f});
  auto box_mesh = upload_mesh(device, box, "box", 1);
  if (!box_mesh.ok()) {
    scene.release_gpu(device);
    return box_mesh.error();
  }
  scene.meshes.push_back(box_mesh.value());

  BoxBuilder pillar;
  pillar.box({2.2f, 1.5f, -1.0f}, {0.8f, 3.0f, 0.8f});
  auto pillar_mesh = upload_mesh(device, pillar, "pillar", 2);
  if (!pillar_mesh.ok()) {
    scene.release_gpu(device);
    return pillar_mesh.error();
  }
  scene.meshes.push_back(pillar_mesh.value());

  Node ground_node;
  ground_node.name = "ground";
  ground_node.mesh_index = 0;
  scene.nodes.push_back(ground_node);
  scene.roots.push_back(0);

  Node box_node;
  box_node.name = "box";
  box_node.mesh_index = 1;
  box_node.transform.rotation = Quat::from_axis_angle({0, 1, 0}, 0.5f);
  scene.nodes.push_back(box_node);
  scene.roots.push_back(1);

  Node pillar_node;
  pillar_node.name = "pillar";
  pillar_node.mesh_index = 2;
  scene.nodes.push_back(pillar_node);
  scene.roots.push_back(2);

  scene.directional_light.direction_to_light = Vec3{0.45f, 0.85f, 0.3f}.normalized();
  scene.directional_light.color = {3.2f, 3.0f, 2.8f};
  scene.point_light.position = {-2.5f, 2.0f, 2.5f};
  scene.point_light.intensity = 10.0f;
  scene.compute_bounds();
  scene.camera.frame_bounds(scene.bounds_min, scene.bounds_max);
  // Frame the box/pillar group tightly; the full ground bounds would make
  // the test objects too small to exercise lighting and shadows.
  scene.camera.target = {0.7f, 1.0f, 0.0f};
  scene.camera.yaw = 0.65f;
  scene.camera.pitch = 0.38f;
  scene.camera.distance = 7.5f;
  scene.camera.near_plane = 0.05f;
  scene.camera.far_plane = 100.0f;
  return scene;
}

}  // namespace wf
