#include "weftforge/editor/scene_builder.h"

#include <map>
#include <utility>

#include "weftforge/assets/gltf_loader.h"

namespace wf::editor {
namespace {

// Appends a loaded glTF template scene under `parent_node`, applying the
// document material overrides to per-instance material copies. GPU buffer
// handles are shared between instances of the same asset; the RHI backend
// treats destroying an already-destroyed handle as a no-op, so
// Scene::release_gpu stays safe.
void append_template(Scene& out, const Scene& templ, int parent_node,
                     const MaterialComponent* overrides) {
  const int material_base = static_cast<int>(out.materials.size());
  for (const Material& material : templ.materials) {
    Material copy = material;
    copy.uniform_buffer = rhi::kInvalidHandle;
    copy.descriptor_sets[0] = rhi::kInvalidHandle;
    copy.descriptor_sets[1] = rhi::kInvalidHandle;
    copy.gpu_ready[0] = false;
    copy.gpu_ready[1] = false;
    if (overrides != nullptr) {
      copy.base_color_factor = overrides->base_color;
      copy.metallic_factor = overrides->metallic;
      copy.roughness_factor = overrides->roughness;
      copy.emissive_factor = overrides->emissive;
    }
    out.materials.push_back(copy);
  }
  const int mesh_base = static_cast<int>(out.meshes.size());
  for (const Mesh& mesh : templ.meshes) {
    Mesh copy = mesh;
    if (copy.material_index >= 0) {
      copy.material_index += material_base;
    }
    out.meshes.push_back(copy);
  }
  for (const rhi::ImageHandle texture : templ.owned_textures) {
    out.owned_textures.push_back(texture);
  }
  std::map<int, int> node_map;
  for (std::size_t i = 0; i < templ.nodes.size(); ++i) {
    const Node& source = templ.nodes[i];
    Node node;
    node.name = source.name;
    node.transform = source.transform;
    node.has_matrix = source.has_matrix;
    node.matrix = source.matrix;
    node.mesh_index = source.mesh_index >= 0 ? source.mesh_index + mesh_base : -1;
    const int index = static_cast<int>(out.nodes.size());
    node_map[static_cast<int>(i)] = index;
    out.nodes.push_back(node);
  }
  for (std::size_t i = 0; i < templ.nodes.size(); ++i) {
    const Node& source = templ.nodes[i];
    Node& node = out.nodes[static_cast<std::size_t>(node_map[static_cast<int>(i)])];
    node.parent = source.parent >= 0 ? node_map[source.parent] : parent_node;
    for (const int child : source.children) {
      node.children.push_back(node_map[child]);
    }
    if (source.parent < 0) {
      out.nodes[static_cast<std::size_t>(parent_node)].children.push_back(
          node_map[static_cast<int>(i)]);
    }
  }
}

}  // namespace

Result<Scene> build_runtime_scene(const EditorDocument& document, const AssetManifest& manifest,
                                  const std::string& project_root, rhi::Device& device) {
  if (Status verified = verify_document_assets(document, manifest, project_root);
      !verified.ok()) {
    return verified.error();
  }
  Scene scene;
  scene.directional_light.direction_to_light = document.directional_light().direction_to_light;
  scene.directional_light.color = document.directional_light().color;
  scene.point_light.position = document.point_light().position;
  scene.point_light.color = document.point_light().color;
  scene.point_light.intensity = document.point_light().intensity;
  scene.point_light.range = document.point_light().range;

  std::map<AssetId, GltfLoadResult> templates;
  std::map<ObjectId, int> node_of;
  const SceneObject* camera_object = nullptr;

  for (const ObjectId id : document.traversal_order()) {
    const SceneObject& object = *document.find(id);
    if (object.hidden) {
      continue;  // editor-hidden objects are excluded from the projection
    }
    Node node;
    node.name = object.name;
    node.transform = object.transform;
    const int index = static_cast<int>(scene.nodes.size());
    node_of[id] = index;
    scene.nodes.push_back(node);
    if (object.parent.valid()) {
      const auto parent_it = node_of.find(object.parent);
      if (parent_it != node_of.end()) {
        scene.nodes[static_cast<std::size_t>(index)].parent = parent_it->second;
        scene.nodes[static_cast<std::size_t>(parent_it->second)].children.push_back(index);
      } else {
        scene.roots.push_back(index);  // parent hidden: promote to root
      }
    } else {
      scene.roots.push_back(index);
    }

    if (object.components.camera.has_value() && camera_object == nullptr) {
      camera_object = &object;
    }
    if (object.components.mesh.has_value()) {
      const AssetId asset = object.components.mesh->asset;
      auto template_it = templates.find(asset);
      if (template_it == templates.end()) {
        auto path = manifest.resolve_verified(project_root, asset);
        if (!path.ok()) {
          scene.release_gpu(device);
          return path.error();
        }
        auto loaded = load_gltf(device, path.value());
        if (!loaded.ok()) {
          scene.release_gpu(device);
          return loaded.error();
        }
        template_it = templates.emplace(asset, std::move(loaded.value())).first;
      }
      const MaterialComponent* overrides =
          object.components.material.has_value() ? &*object.components.material : nullptr;
      append_template(scene, template_it->second.scene, index, overrides);
    }
  }

  scene.compute_world_matrices();
  scene.compute_bounds();
  if (camera_object != nullptr) {
    const CameraComponent& camera = *camera_object->components.camera;
    scene.camera.fov_y = radians(camera.fov_y_degrees);
    const int index = node_of[camera_object->id];
    const Mat4& world = scene.nodes[static_cast<std::size_t>(index)].world_matrix;
    scene.camera.target = world.transform_point(Vec3{0.0f, 0.0f, 0.0f});
    scene.camera.near_plane = camera.near_plane;
    scene.camera.far_plane = camera.far_plane;
  } else if (!scene.meshes.empty()) {
    scene.camera.frame_bounds(scene.bounds_min, scene.bounds_max);
  }
  return scene;
}

}  // namespace wf::editor
