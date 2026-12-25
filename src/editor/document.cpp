#include "weftforge/editor/document.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <set>

namespace wf::editor {
namespace {

bool finite_vec3(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

Status check_transform(const Transform& t) {
  if (!finite_vec3(t.position) || !finite_vec3(t.scale) || !std::isfinite(t.rotation.x) ||
      !std::isfinite(t.rotation.y) || !std::isfinite(t.rotation.z) ||
      !std::isfinite(t.rotation.w)) {
    return make_error(ErrorCode::InvalidArgument, "transform contains non-finite values");
  }
  const float norm2 = t.rotation.x * t.rotation.x + t.rotation.y * t.rotation.y +
                      t.rotation.z * t.rotation.z + t.rotation.w * t.rotation.w;
  if (norm2 < 1e-12f) {
    return make_error(ErrorCode::InvalidArgument, "rotation quaternion is degenerate");
  }
  return ok_status();
}

Status check_components(const Components& components) {
  if (components.material.has_value()) {
    const MaterialComponent& m = *components.material;
    if (!std::isfinite(m.base_color.x) || !std::isfinite(m.base_color.y) ||
        !std::isfinite(m.base_color.z) || !std::isfinite(m.base_color.w) ||
        !finite_vec3(m.emissive) || !std::isfinite(m.metallic) || !std::isfinite(m.roughness)) {
      return make_error(ErrorCode::InvalidArgument, "material contains non-finite values");
    }
    if (m.metallic < 0.0f || m.metallic > 1.0f || m.roughness < 0.0f || m.roughness > 1.0f) {
      return make_error(ErrorCode::OutOfRange, "metallic/roughness must be within [0,1]");
    }
  }
  if (components.camera.has_value()) {
    const CameraComponent& c = *components.camera;
    if (!std::isfinite(c.fov_y_degrees) || c.fov_y_degrees <= 0.0f || c.fov_y_degrees >= 180.0f) {
      return make_error(ErrorCode::OutOfRange, "camera fov_y_degrees must be within (0,180)");
    }
    if (!std::isfinite(c.near_plane) || !std::isfinite(c.far_plane) || c.near_plane <= 0.0f ||
        c.far_plane <= c.near_plane) {
      return make_error(ErrorCode::OutOfRange, "camera near/far planes are invalid");
    }
  }
  return ok_status();
}

std::uint64_t random_salt() {
  std::random_device device;
  std::uint64_t salt = (static_cast<std::uint64_t>(device()) << 32) | device();
  if (salt == 0) {
    salt = 0x9E3779B97F4A7C15ull;
  }
  return salt;
}

}  // namespace

EditorDocument::EditorDocument() = default;

EditorDocument EditorDocument::create(const std::string& name) {
  EditorDocument document;
  document.name_ = name;
  document.id_salt_ = random_salt();
  document.next_id_counter_ = 1;
  document.scene_id_ = document.allocate_id();
  return document;
}

ObjectId EditorDocument::allocate_id() {
  ObjectId id;
  do {
    id = ObjectId{id_salt_, next_id_counter_++};
  } while (contains(id) || id == scene_id_);
  return id;
}

const SceneObject* EditorDocument::find(ObjectId id) const {
  const auto it = objects_.find(id);
  return it == objects_.end() ? nullptr : &it->second;
}

std::vector<ObjectId> EditorDocument::roots() const {
  std::vector<ObjectId> result;
  for (const auto& [id, object] : objects_) {
    if (!object.parent.valid()) {
      result.push_back(id);
    }
  }
  return result;
}

std::vector<ObjectId> EditorDocument::children_of(ObjectId parent) const {
  std::vector<ObjectId> result;
  for (const auto& [id, object] : objects_) {
    if (object.parent == parent) {
      result.push_back(id);
    }
  }
  return result;
}

std::vector<ObjectId> EditorDocument::traversal_order() const {
  std::vector<ObjectId> result;
  std::vector<ObjectId> stack = roots();
  std::reverse(stack.begin(), stack.end());
  std::set<ObjectId> visited;
  while (!stack.empty()) {
    const ObjectId id = stack.back();
    stack.pop_back();
    if (!visited.insert(id).second) {
      continue;
    }
    result.push_back(id);
    std::vector<ObjectId> children = children_of(id);
    for (auto it = children.rbegin(); it != children.rend(); ++it) {
      stack.push_back(*it);
    }
  }
  return result;
}

bool EditorDocument::is_ancestor(ObjectId ancestor, ObjectId descendant) const {
  ObjectId current = descendant;
  std::set<ObjectId> seen;
  while (current.valid()) {
    const SceneObject* object = find(current);
    if (object == nullptr) {
      return false;
    }
    if (object->parent == ancestor) {
      return true;
    }
    if (!seen.insert(current).second) {
      return false;  // cycle guard
    }
    current = object->parent;
  }
  return false;
}

Result<ObjectId> EditorDocument::add_object(const std::string& name, ObjectId parent) {
  if (parent.valid() && !contains(parent)) {
    return make_error(ErrorCode::NotFound, "parent object not found: " + parent.to_string());
  }
  SceneObject object;
  object.id = allocate_id();
  object.name = name;
  object.parent = parent;
  const ObjectId id = object.id;
  objects_.emplace(id, std::move(object));
  return id;
}

Status EditorDocument::insert_object(const SceneObject& object) {
  if (!object.id.valid()) {
    return make_error(ErrorCode::InvalidArgument, "object id is invalid");
  }
  if (contains(object.id)) {
    return make_error(ErrorCode::AlreadyExists, "duplicate object id: " + object.id.to_string());
  }
  if (object.parent.valid() && !contains(object.parent)) {
    return make_error(ErrorCode::NotFound,
                      "parent object not found: " + object.parent.to_string());
  }
  if (Status checked = check_transform(object.transform); !checked.ok()) {
    return checked;
  }
  if (Status checked = check_components(object.components); !checked.ok()) {
    return checked;
  }
  objects_.emplace(object.id, object);
  // Keep the counter ahead of any restored ID so IDs are never reused.
  if (object.id.high == id_salt_ && object.id.low >= next_id_counter_) {
    next_id_counter_ = object.id.low + 1;
  }
  return ok_status();
}

Result<std::vector<SceneObject>> EditorDocument::remove_subtree(ObjectId id) {
  if (!contains(id)) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  std::vector<SceneObject> removed;
  std::vector<ObjectId> stack{id};
  std::vector<ObjectId> order;
  while (!stack.empty()) {
    const ObjectId current = stack.back();
    stack.pop_back();
    order.push_back(current);
    for (const ObjectId child : children_of(current)) {
      stack.push_back(child);
    }
  }
  for (const ObjectId current : order) {
    removed.push_back(objects_.at(current));
  }
  for (const ObjectId current : order) {
    objects_.erase(current);
  }
  return removed;
}

Status EditorDocument::rename(ObjectId id, const std::string& name) {
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  it->second.name = name;
  return ok_status();
}

Status EditorDocument::reparent(ObjectId id, ObjectId new_parent) {
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  if (new_parent.valid()) {
    if (!contains(new_parent)) {
      return make_error(ErrorCode::NotFound, "parent object not found: " + new_parent.to_string());
    }
    if (new_parent == id || is_ancestor(id, new_parent)) {
      return make_error(ErrorCode::InvalidArgument,
                        "reparent would create a cycle: " + id.to_string());
    }
  }
  it->second.parent = new_parent;
  return ok_status();
}

Status EditorDocument::set_transform(ObjectId id, const Transform& transform) {
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  if (Status checked = check_transform(transform); !checked.ok()) {
    return checked;
  }
  Transform normalized = transform;
  normalized.rotation = normalized.rotation.normalized();
  it->second.transform = normalized;
  return ok_status();
}

Status EditorDocument::set_hidden(ObjectId id, bool hidden) {
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  it->second.hidden = hidden;
  return ok_status();
}

Status EditorDocument::set_locked(ObjectId id, bool locked) {
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  it->second.locked = locked;
  return ok_status();
}

Status EditorDocument::set_components(ObjectId id, const Components& components) {
  const auto it = objects_.find(id);
  if (it == objects_.end()) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  if (Status checked = check_components(components); !checked.ok()) {
    return checked;
  }
  it->second.components = components;
  return ok_status();
}

Status EditorDocument::validate() const {
  for (const auto& [id, object] : objects_) {
    if (object.id != id) {
      return make_error(ErrorCode::Internal, "object map key mismatch: " + id.to_string());
    }
    if (object.parent.valid() && !contains(object.parent)) {
      return make_error(ErrorCode::NotFound, "dangling parent " + object.parent.to_string() +
                                                 " for object " + id.to_string());
    }
    if (Status checked = check_transform(object.transform); !checked.ok()) {
      return make_error(checked.error().code,
                        "object " + id.to_string() + ": " + checked.error().message);
    }
    if (Status checked = check_components(object.components); !checked.ok()) {
      return make_error(checked.error().code,
                        "object " + id.to_string() + ": " + checked.error().message);
    }
    // Cycle check: walk to the root with a visited set.
    std::set<ObjectId> seen;
    ObjectId current = id;
    while (current.valid()) {
      if (!seen.insert(current).second) {
        return make_error(ErrorCode::InvalidArgument,
                          "parent cycle detected at object " + id.to_string());
      }
      const SceneObject* node = find(current);
      if (node == nullptr) {
        break;
      }
      current = node->parent;
    }
  }
  return ok_status();
}

}  // namespace wf::editor
