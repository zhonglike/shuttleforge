#pragma once

// WEFTFORGE editor core: scene document model (ADR-0007/0009).
//
// EditorDocument is the editor's source of truth: stable object IDs,
// hierarchy, transforms, component parameters and asset references. It
// contains no GPU/RHI state; the runtime wf::Scene is a derived
// projection (see scene_builder.h). All mutations go through the command
// stack (commands.h) so undo/redo and save stay consistent.

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/editor/id.h"

namespace wf::editor {

struct MeshComponent {
  AssetId asset = kInvalidAssetId;  // glTF/model asset
};

struct MaterialComponent {
  AssetId asset = kInvalidAssetId;  // optional material asset (may be invalid)
  Vec4 base_color{1.0f, 1.0f, 1.0f, 1.0f};
  float metallic = 0.0f;
  float roughness = 1.0f;
  Vec3 emissive{0.0f, 0.0f, 0.0f};
};

struct CameraComponent {
  float fov_y_degrees = 45.0f;
  float near_plane = 0.05f;
  float far_plane = 200.0f;
};

struct Components {
  std::optional<MeshComponent> mesh;
  std::optional<MaterialComponent> material;
  std::optional<CameraComponent> camera;
};

struct SceneObject {
  ObjectId id = kInvalidObjectId;
  std::string name;
  ObjectId parent = kInvalidObjectId;  // invalid = root
  Transform transform;
  bool hidden = false;
  bool locked = false;
  Components components;
};

struct DirectionalLightData {
  Vec3 direction_to_light{0.4f, 0.8f, 0.35f};
  Vec3 color{3.0f, 2.9f, 2.7f};
};

struct PointLightData {
  Vec3 position{2.0f, 2.0f, 2.0f};
  Vec3 color{1.0f, 0.9f, 0.8f};
  float intensity = 8.0f;
  float range = 20.0f;
};

class EditorDocument {
 public:
  EditorDocument();

  // Creates an empty document with a fresh random ID salt.
  static EditorDocument create(const std::string& name);

  const std::string& name() const { return name_; }
  void set_name(const std::string& name) { name_ = name; }
  ObjectId scene_id() const { return scene_id_; }
  std::uint64_t id_salt() const { return id_salt_; }
  std::uint64_t next_id_counter() const { return next_id_counter_; }

  std::size_t object_count() const { return objects_.size(); }
  bool contains(ObjectId id) const { return objects_.find(id) != objects_.end(); }
  const SceneObject* find(ObjectId id) const;
  std::vector<ObjectId> roots() const;
  std::vector<ObjectId> children_of(ObjectId parent) const;
  // Depth-first order (parents before children), roots in insertion order.
  std::vector<ObjectId> traversal_order() const;
  bool is_ancestor(ObjectId ancestor, ObjectId descendant) const;

  // --- Mutation primitives (used by commands; validate before applying) ---
  // Allocates a fresh ID (never reused). Fails if parent is unknown.
  Result<ObjectId> add_object(const std::string& name, ObjectId parent);
  // Inserts a fully-formed object (deserialization/undo of delete).
  // Fails on duplicate ID or unknown parent.
  Status insert_object(const SceneObject& object);
  // Removes the object and its whole subtree; returns removed objects in
  // traversal order (for undo snapshots).
  Result<std::vector<SceneObject>> remove_subtree(ObjectId id);
  Status rename(ObjectId id, const std::string& name);
  Status reparent(ObjectId id, ObjectId new_parent);
  Status set_transform(ObjectId id, const Transform& transform);
  Status set_hidden(ObjectId id, bool hidden);
  Status set_locked(ObjectId id, bool locked);
  Status set_components(ObjectId id, const Components& components);

  const DirectionalLightData& directional_light() const { return directional_light_; }
  const PointLightData& point_light() const { return point_light_; }
  void set_directional_light(const DirectionalLightData& light) { directional_light_ = light; }
  void set_point_light(const PointLightData& light) { point_light_ = light; }

  // Structural validation: unique IDs, parents exist, acyclic, finite
  // transforms, component parameter ranges. Used after load and in tests.
  Status validate() const;

  // Serialization support (document_io.cpp).
  const std::map<ObjectId, SceneObject>& objects() const { return objects_; }
  void restore_identity(ObjectId scene_id, std::uint64_t salt, std::uint64_t next_counter) {
    scene_id_ = scene_id;
    id_salt_ = salt;
    next_id_counter_ = next_counter;
  }
  ObjectId allocate_id();

 private:
  std::string name_ = "Untitled";
  ObjectId scene_id_ = kInvalidObjectId;
  std::uint64_t id_salt_ = 0;
  std::uint64_t next_id_counter_ = 1;
  std::map<ObjectId, SceneObject> objects_;
  DirectionalLightData directional_light_{};
  PointLightData point_light_{};
};

}  // namespace wf::editor
