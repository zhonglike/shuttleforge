#include "weftforge/editor/document_io.h"

#include <cmath>
#include <set>

#include "nlohmann/json.hpp"
#include "weftforge/core/filesystem.h"

namespace wf::editor {
namespace {

using Json = nlohmann::json;

const char* kind_name(AssetKind kind) {
  switch (kind) {
    case AssetKind::Mesh: return "mesh";
    case AssetKind::Texture: return "texture";
    case AssetKind::Material: return "material";
    case AssetKind::Other: return "other";
  }
  return "other";
}

bool parse_kind(const std::string& name, AssetKind& kind) {
  if (name == "mesh") {
    kind = AssetKind::Mesh;
  } else if (name == "texture") {
    kind = AssetKind::Texture;
  } else if (name == "material") {
    kind = AssetKind::Material;
  } else if (name == "other") {
    kind = AssetKind::Other;
  } else {
    return false;
  }
  return true;
}

Json vec3_json(const Vec3& v) { return Json::array({v.x, v.y, v.z}); }
Json vec4_json(const Vec4& v) { return Json::array({v.x, v.y, v.z, v.w}); }

bool read_float_array(const Json& json, const char* field, float* out, std::size_t count,
                      std::string& error) {
  const auto it = json.find(field);
  if (it == json.end() || !it->is_array() || it->size() != count) {
    error = std::string("field '") + field + "' must be an array of " + std::to_string(count) +
            " numbers";
    return false;
  }
  for (std::size_t i = 0; i < count; ++i) {
    if (!(*it)[i].is_number()) {
      error = std::string("field '") + field + "' contains a non-number";
      return false;
    }
    out[i] = (*it)[i].get<float>();
    if (!std::isfinite(out[i])) {
      error = std::string("field '") + field + "' contains a non-finite number";
      return false;
    }
  }
  return true;
}

template <typename T>
bool read_number(const Json& json, const char* field, T& out, std::string& error) {
  const auto it = json.find(field);
  if (it == json.end() || !it->is_number()) {
    error = std::string("field '") + field + "' must be a number";
    return false;
  }
  out = it->get<T>();
  return true;
}

bool read_string(const Json& json, const char* field, std::string& out, std::string& error) {
  const auto it = json.find(field);
  if (it == json.end() || !it->is_string()) {
    error = std::string("field '") + field + "' must be a string";
    return false;
  }
  out = it->get<std::string>();
  return true;
}

bool read_bool(const Json& json, const char* field, bool fallback, bool& out, std::string& error) {
  const auto it = json.find(field);
  if (it == json.end()) {
    out = fallback;
    return true;
  }
  if (!it->is_boolean()) {
    error = std::string("field '") + field + "' must be a boolean";
    return false;
  }
  out = it->get<bool>();
  return true;
}

std::string hex64_padded(std::uint64_t value) {
  static const char* kDigits = "0123456789abcdef";
  std::string out(16, '0');
  for (int i = 15; i >= 0; --i) {
    out[static_cast<std::size_t>(i)] = kDigits[value & 0xFu];
    value >>= 4;
  }
  return out;
}

bool parse_hex64(const std::string& text, std::uint64_t& out) {
  if (text.size() != 16) {
    return false;
  }
  std::uint64_t value = 0;
  for (const char c : text) {
    value <<= 4;
    if (c >= '0' && c <= '9') {
      value |= static_cast<std::uint64_t>(c - '0');
    } else if (c >= 'a' && c <= 'f') {
      value |= static_cast<std::uint64_t>(c - 'a' + 10);
    } else if (c >= 'A' && c <= 'F') {
      value |= static_cast<std::uint64_t>(c - 'A' + 10);
    } else {
      return false;
    }
  }
  out = value;
  return true;
}

Error parse_error(const std::string& message) {
  return make_error(ErrorCode::ParseError, message);
}

}  // namespace

// ---------------------------------------------------------------------------
// Asset manifest
// ---------------------------------------------------------------------------

Result<AssetId> AssetManifest::register_bytes(const std::string& relative_path, AssetKind kind,
                                              const void* data, std::size_t size) {
  if (relative_path.empty()) {
    return make_error(ErrorCode::InvalidArgument, "asset path must not be empty");
  }
  const Sha256Digest digest = sha256(data, size);
  const AssetId id = asset_id_from_digest(digest);
  const auto existing = records_.find(id);
  if (existing != records_.end()) {
    if (existing->second.sha256_hex != digest.hex()) {
      return make_error(ErrorCode::ChecksumMismatch,
                        "asset id collision with different content: " + id.to_string());
    }
    return id;  // identical content dedupes
  }
  AssetRecord record;
  record.id = id;
  record.relative_path = relative_path;
  record.kind = kind;
  record.sha256_hex = digest.hex();
  record.size_bytes = size;
  records_.emplace(id, std::move(record));
  return id;
}

Result<AssetId> AssetManifest::register_file(const std::string& project_root,
                                             const std::string& relative_path, AssetKind kind) {
  const std::string path = fs::join_path(project_root, relative_path);
  auto bytes = fs::read_binary_file(path);
  if (!bytes.ok()) {
    return bytes.error();
  }
  return register_bytes(relative_path, kind, bytes.value().data(), bytes.value().size());
}

const AssetRecord* AssetManifest::find(AssetId id) const {
  const auto it = records_.find(id);
  return it == records_.end() ? nullptr : &it->second;
}

Status AssetManifest::verify_asset(const std::string& project_root, AssetId id) const {
  const AssetRecord* record = find(id);
  if (record == nullptr) {
    return make_error(ErrorCode::NotFound, "asset not in manifest: " + id.to_string());
  }
  const std::string path = fs::join_path(project_root, record->relative_path);
  auto bytes = fs::read_binary_file(path);
  if (!bytes.ok()) {
    return make_error(ErrorCode::NotFound, "asset file missing: " + record->relative_path +
                                               " (asset " + id.to_string() + ")");
  }
  if (bytes.value().size() != record->size_bytes) {
    return make_error(ErrorCode::ChecksumMismatch,
                      "asset size mismatch: " + record->relative_path + " (asset " +
                          id.to_string() + ")");
  }
  const std::string actual = sha256(bytes.value().data(), bytes.value().size()).hex();
  if (actual != record->sha256_hex) {
    return make_error(ErrorCode::ChecksumMismatch,
                      "asset checksum mismatch: " + record->relative_path + " (asset " +
                          id.to_string() + ")");
  }
  return ok_status();
}

Result<std::string> AssetManifest::resolve_verified(const std::string& project_root,
                                                    AssetId id) const {
  if (Status verified = verify_asset(project_root, id); !verified.ok()) {
    return verified.error();
  }
  return fs::join_path(project_root, find(id)->relative_path);
}

std::string AssetManifest::to_json() const {
  Json root;
  root["format"] = "weftforge-asset-manifest";
  root["schema_version"] = kManifestSchemaVersion;
  Json assets = Json::array();
  for (const auto& [id, record] : records_) {
    Json entry;
    entry["id"] = id.to_string();
    entry["path"] = record.relative_path;
    entry["kind"] = kind_name(record.kind);
    entry["sha256"] = record.sha256_hex;
    entry["size"] = record.size_bytes;
    assets.push_back(entry);
  }
  root["assets"] = assets;
  return root.dump(2);
}

Result<AssetManifest> AssetManifest::from_json(const std::string& text) {
  Json root;
  try {
    root = Json::parse(text);
  } catch (const std::exception& ex) {
    return parse_error(std::string("asset manifest JSON parse failed: ") + ex.what());
  }
  std::string error;
  std::string format;
  if (!read_string(root, "format", format, error) || format != "weftforge-asset-manifest") {
    return parse_error("asset manifest format tag missing or wrong");
  }
  std::uint32_t version = 0;
  if (!read_number(root, "schema_version", version, error)) {
    return parse_error("asset manifest: " + error);
  }
  if (version > kManifestSchemaVersion) {
    return parse_error("asset manifest schema_version " + std::to_string(version) +
                       " is newer than supported " + std::to_string(kManifestSchemaVersion));
  }
  const auto assets_it = root.find("assets");
  if (assets_it == root.end() || !assets_it->is_array()) {
    return parse_error("asset manifest field 'assets' must be an array");
  }
  AssetManifest manifest;
  for (const Json& entry : *assets_it) {
    AssetRecord record;
    std::string id_text;
    std::string kind_text;
    if (!read_string(entry, "id", id_text, error) || !AssetId::from_string(id_text, record.id)) {
      return parse_error("asset manifest entry has invalid id");
    }
    if (!read_string(entry, "path", record.relative_path, error) ||
        !read_string(entry, "kind", kind_text, error) || !parse_kind(kind_text, record.kind) ||
        !read_string(entry, "sha256", record.sha256_hex, error) ||
        !read_number(entry, "size", record.size_bytes, error)) {
      return parse_error("asset manifest entry " + id_text + ": " + error);
    }
    if (manifest.records_.count(record.id) != 0) {
      return parse_error("duplicate asset id in manifest: " + id_text);
    }
    manifest.records_.emplace(record.id, record);
  }
  return manifest;
}

// ---------------------------------------------------------------------------
// Scene document
// ---------------------------------------------------------------------------

std::string document_to_json(const EditorDocument& document) {
  Json root;
  root["format"] = "weftforge-scene";
  root["schema_version"] = kSceneSchemaVersion;
  root["scene_id"] = document.scene_id().to_string();
  root["name"] = document.name();
  root["id_salt"] = hex64_padded(document.id_salt());
  root["next_id_counter"] = document.next_id_counter();

  Json objects = Json::array();
  for (const ObjectId id : document.traversal_order()) {
    const SceneObject& object = *document.find(id);
    Json entry;
    entry["id"] = object.id.to_string();
    entry["name"] = object.name;
    entry["parent"] = object.parent.valid() ? Json(object.parent.to_string()) : Json(nullptr);
    Json transform;
    transform["position"] = vec3_json(object.transform.position);
    transform["rotation"] = Json::array({object.transform.rotation.x, object.transform.rotation.y,
                                         object.transform.rotation.z, object.transform.rotation.w});
    transform["scale"] = vec3_json(object.transform.scale);
    entry["transform"] = transform;
    entry["hidden"] = object.hidden;
    entry["locked"] = object.locked;
    Json components = Json::object();
    if (object.components.mesh.has_value()) {
      Json mesh;
      mesh["asset"] = object.components.mesh->asset.to_string();
      components["mesh"] = mesh;
    }
    if (object.components.material.has_value()) {
      const MaterialComponent& m = *object.components.material;
      Json material;
      material["asset"] = m.asset.valid() ? Json(m.asset.to_string()) : Json(nullptr);
      material["base_color"] = vec4_json(m.base_color);
      material["metallic"] = m.metallic;
      material["roughness"] = m.roughness;
      material["emissive"] = vec3_json(m.emissive);
      components["material"] = material;
    }
    if (object.components.camera.has_value()) {
      const CameraComponent& c = *object.components.camera;
      Json camera;
      camera["fov_y_degrees"] = c.fov_y_degrees;
      camera["near"] = c.near_plane;
      camera["far"] = c.far_plane;
      components["camera"] = camera;
    }
    entry["components"] = components;
    objects.push_back(entry);
  }
  root["objects"] = objects;

  Json lights;
  Json directional;
  directional["direction_to_light"] = vec3_json(document.directional_light().direction_to_light);
  directional["color"] = vec3_json(document.directional_light().color);
  lights["directional"] = directional;
  Json point;
  point["position"] = vec3_json(document.point_light().position);
  point["color"] = vec3_json(document.point_light().color);
  point["intensity"] = document.point_light().intensity;
  point["range"] = document.point_light().range;
  lights["point"] = point;
  root["lights"] = lights;
  return root.dump(2);
}

Result<EditorDocument> document_from_json(const std::string& text) {
  Json root;
  try {
    root = Json::parse(text);
  } catch (const std::exception& ex) {
    return parse_error(std::string("scene document JSON parse failed: ") + ex.what());
  }
  std::string error;
  std::string format;
  if (!read_string(root, "format", format, error) || format != "weftforge-scene") {
    return parse_error("scene document format tag missing or wrong");
  }
  std::uint32_t version = 0;
  if (!read_number(root, "schema_version", version, error)) {
    return parse_error("scene document: " + error);
  }
  if (version > kSceneSchemaVersion) {
    return parse_error("scene document schema_version " + std::to_string(version) +
                       " is newer than supported " + std::to_string(kSceneSchemaVersion));
  }
  // Migration hook: versions below current run registered migrations here.
  // v1 is the first version, so no steps exist yet.

  EditorDocument document;
  std::string name;
  if (!read_string(root, "name", name, error)) {
    return parse_error("scene document: " + error);
  }
  document.set_name(name);
  std::string scene_id_text;
  ObjectId scene_id;
  if (!read_string(root, "scene_id", scene_id_text, error) ||
      !ObjectId::from_string(scene_id_text, scene_id)) {
    return parse_error("scene document has invalid scene_id");
  }
  std::string salt_text;
  std::uint64_t salt = 0;
  if (!read_string(root, "id_salt", salt_text, error) || !parse_hex64(salt_text, salt)) {
    return parse_error("scene document has invalid id_salt");
  }
  std::uint64_t next_counter = 1;
  if (!read_number(root, "next_id_counter", next_counter, error)) {
    return parse_error("scene document: " + error);
  }
  document.restore_identity(scene_id, salt, next_counter);

  const auto objects_it = root.find("objects");
  if (objects_it == root.end() || !objects_it->is_array()) {
    return parse_error("scene document field 'objects' must be an array");
  }
  // Two passes: collect objects, then insert parents before children.
  std::vector<SceneObject> parsed;
  std::set<ObjectId> seen_ids;
  for (const Json& entry : *objects_it) {
    SceneObject object;
    std::string id_text;
    if (!read_string(entry, "id", id_text, error) || !ObjectId::from_string(id_text, object.id)) {
      return parse_error("scene object has invalid id");
    }
    if (!seen_ids.insert(object.id).second) {
      return parse_error("duplicate object id in scene document: " + id_text);
    }
    if (!read_string(entry, "name", object.name, error)) {
      return parse_error("scene object " + id_text + ": " + error);
    }
    const auto parent_it = entry.find("parent");
    if (parent_it == entry.end()) {
      return parse_error("scene object " + id_text + ": missing parent field");
    }
    if (parent_it->is_null()) {
      object.parent = kInvalidObjectId;
    } else if (parent_it->is_string()) {
      if (!ObjectId::from_string(parent_it->get<std::string>(), object.parent)) {
        return parse_error("scene object " + id_text + " has invalid parent id");
      }
    } else {
      return parse_error("scene object " + id_text + ": parent must be string or null");
    }
    const auto transform_it = entry.find("transform");
    if (transform_it == entry.end() || !transform_it->is_object()) {
      return parse_error("scene object " + id_text + ": missing transform");
    }
    float position[3];
    float rotation[4];
    float scale[3];
    if (!read_float_array(*transform_it, "position", position, 3, error) ||
        !read_float_array(*transform_it, "rotation", rotation, 4, error) ||
        !read_float_array(*transform_it, "scale", scale, 3, error)) {
      return parse_error("scene object " + id_text + ": " + error);
    }
    object.transform.position = Vec3{position[0], position[1], position[2]};
    object.transform.rotation = Quat{rotation[0], rotation[1], rotation[2], rotation[3]};
    object.transform.scale = Vec3{scale[0], scale[1], scale[2]};
    if (!read_bool(entry, "hidden", false, object.hidden, error) ||
        !read_bool(entry, "locked", false, object.locked, error)) {
      return parse_error("scene object " + id_text + ": " + error);
    }
    const auto components_it = entry.find("components");
    if (components_it != entry.end() && components_it->is_object()) {
      const Json& components = *components_it;
      const auto mesh_it = components.find("mesh");
      if (mesh_it != components.end()) {
        MeshComponent mesh;
        std::string asset_text;
        if (!read_string(*mesh_it, "asset", asset_text, error) ||
            !AssetId::from_string(asset_text, mesh.asset)) {
          return parse_error("scene object " + id_text + ": invalid mesh asset");
        }
        object.components.mesh = mesh;
      }
      const auto material_it = components.find("material");
      if (material_it != components.end()) {
        MaterialComponent material;
        const auto asset_it = material_it->find("asset");
        if (asset_it != material_it->end() && asset_it->is_string()) {
          if (!AssetId::from_string(asset_it->get<std::string>(), material.asset)) {
            return parse_error("scene object " + id_text + ": invalid material asset");
          }
        }
        float base_color[4];
        float emissive[3];
        if (!read_float_array(*material_it, "base_color", base_color, 4, error) ||
            !read_number(*material_it, "metallic", material.metallic, error) ||
            !read_number(*material_it, "roughness", material.roughness, error) ||
            !read_float_array(*material_it, "emissive", emissive, 3, error)) {
          return parse_error("scene object " + id_text + ": " + error);
        }
        material.base_color = Vec4{base_color[0], base_color[1], base_color[2], base_color[3]};
        material.emissive = Vec3{emissive[0], emissive[1], emissive[2]};
        object.components.material = material;
      }
      const auto camera_it = components.find("camera");
      if (camera_it != components.end()) {
        CameraComponent camera;
        if (!read_number(*camera_it, "fov_y_degrees", camera.fov_y_degrees, error) ||
            !read_number(*camera_it, "near", camera.near_plane, error) ||
            !read_number(*camera_it, "far", camera.far_plane, error)) {
          return parse_error("scene object " + id_text + ": " + error);
        }
        object.components.camera = camera;
      }
    }
    parsed.push_back(object);
  }
  // Insert in dependency order (parents first); leftover objects mean a
  // dangling parent or a cycle.
  std::set<ObjectId> inserted;
  bool progress = true;
  while (progress && inserted.size() < parsed.size()) {
    progress = false;
    for (const SceneObject& object : parsed) {
      if (inserted.count(object.id) != 0) {
        continue;
      }
      if (object.parent.valid() && inserted.count(object.parent) == 0) {
        continue;
      }
      if (Status status = document.insert_object(object); !status.ok()) {
        return status.error();
      }
      inserted.insert(object.id);
      progress = true;
    }
  }
  if (inserted.size() != parsed.size()) {
    for (const SceneObject& object : parsed) {
      if (inserted.count(object.id) == 0) {
        return parse_error("scene object " + object.id.to_string() +
                           " has a dangling parent or is in a parent cycle (parent " +
                           object.parent.to_string() + ")");
      }
    }
  }

  const auto lights_it = root.find("lights");
  if (lights_it != root.end() && lights_it->is_object()) {
    const auto directional_it = lights_it->find("directional");
    if (directional_it != lights_it->end()) {
      DirectionalLightData light;
      float direction[3];
      float color[3];
      if (!read_float_array(*directional_it, "direction_to_light", direction, 3, error) ||
          !read_float_array(*directional_it, "color", color, 3, error)) {
        return parse_error("scene directional light: " + error);
      }
      light.direction_to_light = Vec3{direction[0], direction[1], direction[2]};
      light.color = Vec3{color[0], color[1], color[2]};
      document.set_directional_light(light);
    }
    const auto point_it = lights_it->find("point");
    if (point_it != lights_it->end()) {
      PointLightData light;
      float position[3];
      float color[3];
      if (!read_float_array(*point_it, "position", position, 3, error) ||
          !read_float_array(*point_it, "color", color, 3, error) ||
          !read_number(*point_it, "intensity", light.intensity, error) ||
          !read_number(*point_it, "range", light.range, error)) {
        return parse_error("scene point light: " + error);
      }
      light.position = Vec3{position[0], position[1], position[2]};
      light.color = Vec3{color[0], color[1], color[2]};
      document.set_point_light(light);
    }
  }

  if (Status valid = document.validate(); !valid.ok()) {
    return valid.error();
  }
  // restore_identity ran before inserts; insert_object may have advanced
  // the counter past restored IDs — that only strengthens never-reuse.
  return document;
}

Status verify_document_assets(const EditorDocument& document, const AssetManifest& manifest,
                              const std::string& project_root) {
  for (const auto& [id, object] : document.objects()) {
    if (object.components.mesh.has_value()) {
      if (Status verified = manifest.verify_asset(project_root, object.components.mesh->asset);
          !verified.ok()) {
        return make_error(verified.error().code, "object " + id.to_string() + " (" + object.name +
                                                     "): " + verified.error().message);
      }
    }
    if (object.components.material.has_value() && object.components.material->asset.valid()) {
      if (Status verified = manifest.verify_asset(project_root, object.components.material->asset);
          !verified.ok()) {
        return make_error(verified.error().code, "object " + id.to_string() + " (" + object.name +
                                                     "): " + verified.error().message);
      }
    }
  }
  return ok_status();
}

// ---------------------------------------------------------------------------
// File-level save/load
// ---------------------------------------------------------------------------

Status save_manifest(const AssetManifest& manifest, const std::string& project_root) {
  return fs::write_text_file_atomic(fs::join_path(project_root, "assets.manifest.json"),
                                    manifest.to_json());
}

Status save_document(const EditorDocument& document, const std::string& project_root,
                     const std::string& scene_file_name) {
  const std::string path = fs::join_path(fs::join_path(project_root, "scenes"), scene_file_name);
  return fs::write_text_file_atomic(path, document_to_json(document));
}

Result<AssetManifest> load_manifest(const std::string& project_root) {
  auto text = fs::read_text_file(fs::join_path(project_root, "assets.manifest.json"));
  if (!text.ok()) {
    return text.error();
  }
  return AssetManifest::from_json(text.value());
}

Result<EditorDocument> load_document(const std::string& project_root,
                                     const std::string& scene_file_name) {
  const std::string path = fs::join_path(fs::join_path(project_root, "scenes"), scene_file_name);
  auto text = fs::read_text_file(path);
  if (!text.ok()) {
    return text.error();
  }
  return document_from_json(text.value());
}

Status AssetManifest::update_path(const std::string& project_root, AssetId id,
                                  const std::string& new_relative_path) {
  const auto it = records_.find(id);
  if (it == records_.end()) {
    return make_error(ErrorCode::NotFound, "asset not in manifest: " + id.to_string());
  }
  if (new_relative_path.empty()) {
    return make_error(ErrorCode::InvalidArgument, "asset path must not be empty");
  }
  auto bytes = fs::read_binary_file(fs::join_path(project_root, new_relative_path));
  if (!bytes.ok()) {
    return bytes.error();
  }
  const Sha256Digest digest = sha256(bytes.value().data(), bytes.value().size());
  if (digest.hex() != it->second.sha256_hex) {
    return make_error(ErrorCode::ChecksumMismatch,
                      "relocated file content does not match asset " + id.to_string() + ": " +
                          new_relative_path);
  }
  it->second.relative_path = new_relative_path;
  it->second.size_bytes = bytes.value().size();
  return ok_status();
}

std::string document_content_hash(const EditorDocument& document) {
  // Content hash: the canonical JSON minus allocator state. next_id_counter
  // advances monotonically (IDs are never reused, even across undo), so it
  // is not document content; excluding it makes undo/redo round-trips and
  // save/reopen compare equal on actual content.
  Json root = Json::parse(document_to_json(document));
  root.erase("next_id_counter");
  const std::string json = root.dump();
  return sha256(json.data(), json.size()).hex();
}

}  // namespace wf::editor
