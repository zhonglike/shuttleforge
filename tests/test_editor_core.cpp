// Editor core tests (M3 phase 1): identity, document hierarchy, command
// stack undo/redo, ADR-0009 persistence (round-trip, corruption, missing
// assets, atomic save) and document -> runtime scene projection with a
// real render.

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/editor/commands.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"
#include "weftforge/editor/id.h"
#include "weftforge/editor/scene_builder.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"

using namespace wf::editor;

namespace {

bool vec3_equal(const wf::Vec3& a, const wf::Vec3& b) {
  return a.x == b.x && a.y == b.y && a.z == b.z;
}

bool transform_equal(const wf::Transform& a, const wf::Transform& b) {
  return vec3_equal(a.position, b.position) && vec3_equal(a.scale, b.scale) &&
         a.rotation.x == b.rotation.x && a.rotation.y == b.rotation.y &&
         a.rotation.z == b.rotation.z && a.rotation.w == b.rotation.w;
}

std::string copy_helmet_asset(const std::string& project_root) {
  auto bytes = wf::fs::read_binary_file(std::string(WF_SOURCE_DIR) +
                                        "/assets/models/DamagedHelmet.glb");
  REQUIRE(bytes.ok());
  const std::string relative = "assets/DamagedHelmet.glb";
  REQUIRE(wf::fs::write_binary_file_atomic(wf::fs::join_path(project_root, relative),
                                           bytes.value())
              .ok());
  return relative;
}

}  // namespace

TEST_CASE("sha256 known-answer vectors", "[unit]") {
  REQUIRE(sha256("", 0).hex() ==
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  REQUIRE(sha256("abc", 3).hex() ==
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  const std::string million(1000000, 'a');
  REQUIRE(sha256(million.data(), million.size()).hex() ==
          "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
  const AssetId id = asset_id_from_digest(sha256("abc", 3));
  REQUIRE(id.to_string() == "ba7816bf8f01cfea414140de5dae2223");
}

TEST_CASE("object id string round-trip and validation", "[unit]") {
  const ObjectId id{0x0123456789abcdefull, 0xfedcba9876543210ull};
  REQUIRE(id.to_string() == "0123456789abcdeffedcba9876543210");
  ObjectId parsed;
  REQUIRE(ObjectId::from_string(id.to_string(), parsed));
  REQUIRE(parsed == id);
  REQUIRE_FALSE(ObjectId::from_string("xyz", parsed));
  REQUIRE_FALSE(ObjectId::from_string("0123456789abcdeffedcba987654321", parsed));   // 31 chars
  REQUIRE_FALSE(ObjectId::from_string("0123456789abcdeffedcba98765432100", parsed));  // 33 chars
  REQUIRE_FALSE(ObjectId::from_string("0123456789abcdeffedcba98765432zz", parsed));
}

TEST_CASE("document hierarchy operations", "[unit]") {
  EditorDocument document = EditorDocument::create("test");
  auto root = document.add_object("Root", kInvalidObjectId);
  REQUIRE(root.ok());
  auto child = document.add_object("Child", root.value());
  REQUIRE(child.ok());
  auto grandchild = document.add_object("Grandchild", child.value());
  REQUIRE(grandchild.ok());
  REQUIRE(document.object_count() == 3);
  REQUIRE(document.roots().size() == 1);
  REQUIRE(document.children_of(root.value()).size() == 1);
  const auto order = document.traversal_order();
  REQUIRE(order.size() == 3);
  REQUIRE(order[0] == root.value());
  REQUIRE(order[1] == child.value());
  REQUIRE(order[2] == grandchild.value());
  REQUIRE(document.is_ancestor(root.value(), grandchild.value()));
  REQUIRE_FALSE(document.is_ancestor(grandchild.value(), root.value()));

  // Reparent under own descendant is a cycle.
  auto cycle = document.reparent(root.value(), grandchild.value());
  REQUIRE_FALSE(cycle.ok());
  // Unknown parent is rejected.
  auto orphan = document.add_object("Orphan", ObjectId{0xdead, 0xbeef});
  REQUIRE_FALSE(orphan.ok());
  REQUIRE(orphan.error().code == wf::ErrorCode::NotFound);

  // Delete removes the subtree.
  auto removed = document.remove_subtree(child.value());
  REQUIRE(removed.ok());
  REQUIRE(removed.value().size() == 2);
  REQUIRE(document.object_count() == 1);
  REQUIRE(document.validate().ok());
}

TEST_CASE("object ids are never reused", "[unit]") {
  EditorDocument document = EditorDocument::create("ids");
  auto first = document.add_object("First", kInvalidObjectId);
  REQUIRE(first.ok());
  REQUIRE(document.remove_subtree(first.value()).ok());
  auto second = document.add_object("Second", kInvalidObjectId);
  REQUIRE(second.ok());
  REQUIRE(second.value() != first.value());

  CommandStack stack;
  auto create = std::make_unique<CreateObjectCommand>("Temp", kInvalidObjectId);
  CreateObjectCommand* create_ptr = create.get();
  REQUIRE(stack.execute(std::move(create), document).ok());
  const ObjectId temp_id = create_ptr->created_id();
  REQUIRE(stack.undo(document).ok());
  auto third = document.add_object("Third", kInvalidObjectId);
  REQUIRE(third.ok());
  REQUIRE(third.value() != temp_id);
  // Redo restores the original ID (stable identity across undo/redo).
  REQUIRE(stack.redo(document).ok());
  REQUIRE(document.contains(temp_id));
}

TEST_CASE("command stack undo redo and transactions", "[unit]") {
  EditorDocument document = EditorDocument::create("commands");
  CommandStack stack;

  auto create_root = std::make_unique<CreateObjectCommand>("Root", kInvalidObjectId);
  CreateObjectCommand* root_ptr = create_root.get();
  REQUIRE(stack.execute(std::move(create_root), document).ok());
  const ObjectId root = root_ptr->created_id();

  auto create_child = std::make_unique<CreateObjectCommand>("Child", root);
  CreateObjectCommand* child_ptr = create_child.get();
  REQUIRE(stack.execute(std::move(create_child), document).ok());
  const ObjectId child = child_ptr->created_id();

  wf::Transform moved;
  moved.position = wf::Vec3{1.0f, 2.0f, 3.0f};
  REQUIRE(stack.execute(std::make_unique<SetTransformCommand>(child, moved), document).ok());
  REQUIRE(vec3_equal(document.find(child)->transform.position, moved.position));

  REQUIRE(stack.execute(std::make_unique<RenameObjectCommand>(child, "Renamed"), document).ok());
  REQUIRE(document.find(child)->name == "Renamed");

  Components components;
  MaterialComponent material;
  material.metallic = 0.25f;
  material.roughness = 0.5f;
  components.material = material;
  REQUIRE(stack.execute(std::make_unique<SetComponentsCommand>(child, components), document).ok());
  REQUIRE(document.find(child)->components.material->metallic == 0.25f);

  // Transaction: two edits collapse into one undo step.
  REQUIRE(stack.begin_transaction("batch").ok());
  REQUIRE(stack.execute(std::make_unique<RenameObjectCommand>(child, "Batched"), document).ok());
  REQUIRE(stack.execute(std::make_unique<SetVisibilityCommand>(child, true, false), document).ok());
  REQUIRE(stack.end_transaction(document).ok());
  REQUIRE(document.find(child)->name == "Batched");
  REQUIRE(document.find(child)->hidden);
  REQUIRE(stack.undo(document).ok());
  REQUIRE(document.find(child)->name == "Renamed");
  REQUIRE_FALSE(document.find(child)->hidden);
  REQUIRE(stack.redo(document).ok());
  REQUIRE(document.find(child)->name == "Batched");

  // Delete + undo restores the subtree with original IDs.
  REQUIRE(stack.execute(std::make_unique<DeleteObjectCommand>(root), document).ok());
  REQUIRE(document.object_count() == 0);
  REQUIRE(stack.undo(document).ok());
  REQUIRE(document.object_count() == 2);
  REQUIRE(document.contains(root));
  REQUIRE(document.contains(child));

  // A failing command is not pushed.
  const bool could_undo = stack.can_undo();
  auto bad = stack.execute(std::make_unique<RenameObjectCommand>(ObjectId{1, 2}, "Nope"), document);
  REQUIRE_FALSE(bad.ok());
  REQUIRE(stack.can_undo() == could_undo);

  // Invalid component values are rejected by validation.
  Components invalid;
  MaterialComponent bad_material;
  bad_material.metallic = 2.0f;
  invalid.material = bad_material;
  REQUIRE_FALSE(document.set_components(child, invalid).ok());
  REQUIRE(document.validate().ok());
}

TEST_CASE("scene document json round-trip is exact", "[unit]") {
  EditorDocument document = EditorDocument::create("harbor");
  auto root = document.add_object("Root", kInvalidObjectId);
  REQUIRE(root.ok());
  auto warehouse = document.add_object("Warehouse", root.value());
  REQUIRE(warehouse.ok());
  wf::Transform transform;
  transform.position = wf::Vec3{12.5f, -3.25f, 7.75f};
  transform.rotation = wf::Quat::from_axis_angle(wf::Vec3{0.0f, 1.0f, 0.0f}, 0.7f);
  transform.scale = wf::Vec3{2.0f, 1.0f, 0.5f};
  REQUIRE(document.set_transform(warehouse.value(), transform).ok());
  Components components;
  MeshComponent mesh;
  mesh.asset = AssetId{0x1111, 0x2222};
  components.mesh = mesh;
  MaterialComponent material;
  material.base_color = wf::Vec4{0.8f, 0.2f, 0.1f, 1.0f};
  material.metallic = 0.9f;
  material.roughness = 0.35f;
  material.emissive = wf::Vec3{0.1f, 0.0f, 0.0f};
  components.material = material;
  REQUIRE(document.set_components(warehouse.value(), components).ok());
  REQUIRE(document.set_hidden(warehouse.value(), true).ok());
  auto camera_obj = document.add_object("Camera", kInvalidObjectId);
  REQUIRE(camera_obj.ok());
  Components camera_components;
  CameraComponent camera;
  camera.fov_y_degrees = 60.0f;
  camera_components.camera = camera;
  REQUIRE(document.set_components(camera_obj.value(), camera_components).ok());
  DirectionalLightData light;
  light.color = wf::Vec3{1.0f, 0.5f, 0.25f};
  document.set_directional_light(light);

  const std::string json = document_to_json(document);
  auto loaded = document_from_json(json);
  REQUIRE(loaded.ok());
  const EditorDocument& back = loaded.value();
  REQUIRE(back.name() == document.name());
  REQUIRE(back.scene_id() == document.scene_id());
  REQUIRE(back.id_salt() == document.id_salt());
  REQUIRE(back.next_id_counter() == document.next_id_counter());
  REQUIRE(back.object_count() == document.object_count());
  for (const auto& [id, object] : document.objects()) {
    const SceneObject* other = back.find(id);
    REQUIRE(other != nullptr);
    REQUIRE(other->name == object.name);
    REQUIRE(other->parent == object.parent);
    REQUIRE(transform_equal(other->transform, object.transform));
    REQUIRE(other->hidden == object.hidden);
    REQUIRE(other->locked == object.locked);
  }
  const SceneObject* loaded_warehouse = back.find(warehouse.value());
  REQUIRE(loaded_warehouse->components.mesh->asset == mesh.asset);
  REQUIRE(loaded_warehouse->components.material->metallic == 0.9f);
  REQUIRE(loaded_warehouse->components.material->roughness == 0.35f);
  REQUIRE(back.find(camera_obj.value())->components.camera->fov_y_degrees == 60.0f);
  REQUIRE(vec3_equal(back.directional_light().color, light.color));
  REQUIRE(back.validate().ok());
}

TEST_CASE("scene document load rejects corruption with named errors", "[unit][fault]") {
  REQUIRE_FALSE(document_from_json("not json at all").ok());
  REQUIRE_FALSE(document_from_json("{}").ok());

  EditorDocument document = EditorDocument::create("corrupt");
  auto root = document.add_object("Root", kInvalidObjectId);
  REQUIRE(root.ok());
  std::string json = document_to_json(document);

  // Newer schema version is rejected naming both versions.
  std::string newer = json;
  const std::string version_field = "\"schema_version\": 1";
  REQUIRE(newer.find(version_field) != std::string::npos);
  newer.replace(newer.find(version_field), version_field.size(), "\"schema_version\": 99");
  auto newer_result = document_from_json(newer);
  REQUIRE_FALSE(newer_result.ok());
  REQUIRE(newer_result.error().message.find("99") != std::string::npos);

  // Duplicate object IDs are rejected.
  const std::string id_text = root.value().to_string();
  std::string duplicate = json;
  const std::string scene_id_field = "\"scene_id\": \"" + document.scene_id().to_string() + "\"";
  REQUIRE(duplicate.find(scene_id_field) != std::string::npos);
  // Insert a second object reusing the root id by duplicating the object entry.
  const std::string object_entry_start = "\"id\": \"" + id_text + "\"";
  REQUIRE(duplicate.find(object_entry_start) != std::string::npos);
  auto duplicate_result = document_from_json(
      "{\"format\":\"weftforge-scene\",\"schema_version\":1,\"scene_id\":\"" +
      document.scene_id().to_string() + "\",\"name\":\"dup\",\"id_salt\":\"" +
      std::string(16, 'a') + "\",\"next_id_counter\":10,\"objects\":["
      "{\"id\":\"" + id_text + "\",\"name\":\"A\",\"parent\":null,"
      "\"transform\":{\"position\":[0,0,0],\"rotation\":[0,0,0,1],\"scale\":[1,1,1]}},"
      "{\"id\":\"" + id_text + "\",\"name\":\"B\",\"parent\":null,"
      "\"transform\":{\"position\":[0,0,0],\"rotation\":[0,0,0,1],\"scale\":[1,1,1]}}]}");
  REQUIRE_FALSE(duplicate_result.ok());
  REQUIRE(duplicate_result.error().message.find("duplicate") != std::string::npos);

  // Dangling parent is rejected.
  auto dangling_result = document_from_json(
      "{\"format\":\"weftforge-scene\",\"schema_version\":1,\"scene_id\":\"" +
      document.scene_id().to_string() + "\",\"name\":\"dangle\",\"id_salt\":\"" +
      std::string(16, 'b') + "\",\"next_id_counter\":10,\"objects\":["
      "{\"id\":\"" + id_text + "\",\"name\":\"A\",\"parent\":\"ffffffffffffffffffffffffffffffff\","
      "\"transform\":{\"position\":[0,0,0],\"rotation\":[0,0,0,1],\"scale\":[1,1,1]}}]}");
  REQUIRE_FALSE(dangling_result.ok());
  REQUIRE(dangling_result.error().message.find("dangling") != std::string::npos);

  // Non-finite transform values are rejected (JSON 1e999 -> inf via parser
  // or out-of-range; either way the load must fail, not accept).
  auto inf_result = document_from_json(
      "{\"format\":\"weftforge-scene\",\"schema_version\":1,\"scene_id\":\"" +
      document.scene_id().to_string() + "\",\"name\":\"inf\",\"id_salt\":\"" +
      std::string(16, 'c') + "\",\"next_id_counter\":10,\"objects\":["
      "{\"id\":\"" + id_text + "\",\"name\":\"A\",\"parent\":null,"
      "\"transform\":{\"position\":[1e999,0,0],\"rotation\":[0,0,0,1],\"scale\":[1,1,1]}}]}");
  REQUIRE_FALSE(inf_result.ok());
}

TEST_CASE("asset manifest dedupe verify and checksum failures", "[unit][fault]") {
  auto dir = wf::fs::make_temp_directory("wf_manifest");
  REQUIRE(dir.ok());
  const std::string root = dir.value();
  const std::string relative = copy_helmet_asset(root);

  AssetManifest manifest;
  auto first = manifest.register_file(root, relative, AssetKind::Mesh);
  REQUIRE(first.ok());
  auto second = manifest.register_file(root, relative, AssetKind::Mesh);
  REQUIRE(second.ok());
  REQUIRE(second.value() == first.value());
  REQUIRE(manifest.size() == 1);
  REQUIRE(manifest.verify_asset(root, first.value()).ok());

  // Manifest JSON round-trip.
  auto reloaded = AssetManifest::from_json(manifest.to_json());
  REQUIRE(reloaded.ok());
  REQUIRE(reloaded.value().size() == 1);
  REQUIRE(reloaded.value().find(first.value()) != nullptr);

  // Tampered file fails checksum verification.
  const std::string path = wf::fs::join_path(root, relative);
  auto bytes = wf::fs::read_binary_file(path);
  REQUIRE(bytes.ok());
  bytes.value()[100] ^= 0xFF;
  REQUIRE(wf::fs::write_binary_file_atomic(path, bytes.value()).ok());
  auto tampered = manifest.verify_asset(root, first.value());
  REQUIRE_FALSE(tampered.ok());
  REQUIRE(tampered.error().code == wf::ErrorCode::ChecksumMismatch);

  // Missing file is a named NotFound.
  REQUIRE(wf::fs::remove_file(path).ok());
  auto missing = manifest.verify_asset(root, first.value());
  REQUIRE_FALSE(missing.ok());
  REQUIRE(missing.error().code == wf::ErrorCode::NotFound);
  REQUIRE(missing.error().message.find(relative) != std::string::npos);
}

TEST_CASE("project save reopen and runtime scene render", "[integration]") {
  auto dir = wf::fs::make_temp_directory("wf_editor_project");
  REQUIRE(dir.ok());
  const std::string root = dir.value();
  const std::string relative = copy_helmet_asset(root);

  AssetManifest manifest;
  auto asset = manifest.register_file(root, relative, AssetKind::Mesh);
  REQUIRE(asset.ok());

  EditorDocument document = EditorDocument::create("harbor");
  CommandStack stack;
  auto create = std::make_unique<CreateObjectCommand>("Helmet", kInvalidObjectId);
  CreateObjectCommand* create_ptr = create.get();
  REQUIRE(stack.execute(std::move(create), document).ok());
  const ObjectId helmet = create_ptr->created_id();
  Components components;
  MeshComponent mesh;
  mesh.asset = asset.value();
  components.mesh = mesh;
  MaterialComponent material;
  material.metallic = 0.1f;
  material.roughness = 0.9f;
  components.material = material;
  REQUIRE(stack.execute(std::make_unique<SetComponentsCommand>(helmet, components), document).ok());
  wf::Transform transform;
  transform.position = wf::Vec3{0.0f, 1.0f, 0.0f};
  REQUIRE(stack.execute(std::make_unique<SetTransformCommand>(helmet, transform), document).ok());

  // Save: manifest first, then the scene document.
  REQUIRE(save_manifest(manifest, root).ok());
  REQUIRE(save_document(document, root, "harbor.wfscene").ok());
  REQUIRE_FALSE(wf::fs::file_exists(wf::fs::join_path(root, "scenes/harbor.wfscene.tmp")));

  // An interrupted-save temp sibling must not affect loading.
  REQUIRE(wf::fs::write_text_file_atomic(
              wf::fs::join_path(root, "scenes/harbor.wfscene.tmp"), "torn garbage")
              .ok());

  auto loaded_manifest = load_manifest(root);
  REQUIRE(loaded_manifest.ok());
  auto loaded_document = load_document(root, "harbor.wfscene");
  REQUIRE(loaded_document.ok());
  REQUIRE(loaded_document.value().object_count() == 1);
  REQUIRE(loaded_document.value().find(helmet) != nullptr);
  REQUIRE(verify_document_assets(loaded_document.value(), loaded_manifest.value(), root).ok());

  // Build the runtime scene and render it for real.
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto device = wf::rhi::Device::create(desc);
  REQUIRE(device.ok());
  auto scene = build_runtime_scene(loaded_document.value(), loaded_manifest.value(), root,
                                   *device.value());
  REQUIRE(scene.ok());
  REQUIRE(scene.value().collect_draws().size() == 1);
  // Document material override reached the runtime material.
  REQUIRE(scene.value().materials.size() == 1);
  REQUIRE(scene.value().materials[0].metallic_factor == 0.1f);
  REQUIRE(scene.value().materials[0].roughness_factor == 0.9f);

  wf::Renderer renderer;
  REQUIRE(renderer.init(*device.value(), wf::rhi::Format::R8G8B8A8_SRGB).ok());
  auto image = renderer.render_offscreen(*device.value(), scene.value(), scene.value().camera,
                                         320, 240);
  REQUIRE(image.ok());
  const std::uint8_t* clear = image.value().pixel(1, 1);
  std::size_t covered = 0;
  const std::size_t total = static_cast<std::size_t>(image.value().width) * image.value().height;
  for (std::size_t i = 0; i < total; ++i) {
    const std::uint8_t* p = &image.value().rgba[i * 4];
    const int diff = std::abs(static_cast<int>(p[0]) - clear[0]) +
                     std::abs(static_cast<int>(p[1]) - clear[1]) +
                     std::abs(static_cast<int>(p[2]) - clear[2]);
    if (diff > 24) {
      covered += 1;
    }
  }
  const double coverage = static_cast<double>(covered) / static_cast<double>(total);
  INFO("coverage=" << coverage);
  REQUIRE(coverage > 0.02);
  REQUIRE(device.value()->validation_error_count() == 0);
  scene.value().release_gpu(*device.value());
  renderer.shutdown(*device.value());

  // Hidden objects are excluded from the runtime projection.
  EditorDocument hidden_doc = loaded_document.value();
  REQUIRE(hidden_doc.set_hidden(helmet, true).ok());
  auto hidden_scene = build_runtime_scene(hidden_doc, loaded_manifest.value(), root,
                                          *device.value());
  REQUIRE(hidden_scene.ok());
  REQUIRE(hidden_scene.value().collect_draws().empty());
  hidden_scene.value().release_gpu(*device.value());

  // Missing asset fails the build with a named error.
  REQUIRE(wf::fs::remove_file(wf::fs::join_path(root, relative)).ok());
  auto broken = build_runtime_scene(loaded_document.value(), loaded_manifest.value(), root,
                                    *device.value());
  REQUIRE_FALSE(broken.ok());
  REQUIRE(broken.error().code == wf::ErrorCode::NotFound);
}
