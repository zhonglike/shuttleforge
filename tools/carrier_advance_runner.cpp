// Carrier advance runner (2026-12-19, self-approval; GPT unavailable).
// Item1+2 of CARRIER_ADVANCE_PREP: open carrier project trio
// (project.wfproj + assets.manifest.json + entry scene), enter scene
// (CarrierAnchor + CameraRig), register the carrier's 4 procedural
// A5 assets via AssetManifest::register_file and verify_asset each,
// then save/reopen with stable document hash.
// Procedural assets are NOT formal art; 09/10 not waived;
// CARRIER_DELIVERED stays 0/4. Software only, no GPU claim.
// Usage: carrier_advance_runner <project_dir> <carrier_name>
// Exit 0 + CARRIER_OK line; named CARRIER_FAIL otherwise.
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/document_io.h"
#include "weftforge/editor/project.h"

namespace {
int fail(const char* step, const std::string& detail) {
  std::printf("CARRIER_FAIL step=%s detail=%s\n", step, detail.c_str());
  return 1;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) return fail("args", "usage: <project_dir> <carrier>");
  const std::string root = argv[1];
  const std::string carrier = argv[2];

  auto opened = wf::editor::open_project(root);
  if (!opened.ok()) return fail("open_project", opened.error().message);
  const auto& info = opened.value().info;
  const auto& document = opened.value().document;
  if (info.name != carrier) return fail("project_name", info.name);
  if (info.default_scene != "main.wfscene")
    return fail("default_scene", info.default_scene);
  if (opened.value().interrupted_save_found)
    return fail("interrupted_save", opened.value().interrupted_save_path);

  bool anchor = false, camera = false;
  std::size_t objects = 0;
  for (const wf::editor::ObjectId id : document.traversal_order()) {
    const wf::editor::SceneObject* object = document.find(id);
    if (object == nullptr) return fail("traversal", "null object");
    ++objects;
    if (object->name == "CarrierAnchor" &&
        object->components.material.has_value())
      anchor = true;
    if (object->name == "CameraRig" &&
        object->components.camera.has_value())
      camera = true;
  }
  if (!anchor) return fail("scene_entry", "CarrierAnchor missing");
  if (!camera) return fail("scene_entry", "CameraRig missing");

  // Item2: A5 procedural assets engine-importable (register + verify).
  wf::editor::AssetManifest manifest = opened.value().manifest;
  const std::vector<std::pair<std::string, wf::editor::AssetKind>> assets = {
      {"assets/ground_texture.ppm", wf::editor::AssetKind::Texture},
      {"assets/marker_prop.obj", wf::editor::AssetKind::Mesh},
      {"assets/cue_sfx.wav", wf::editor::AssetKind::Other},
      {"assets/ui_tokens.json", wf::editor::AssetKind::Other},
  };
  for (const auto& [path, kind] : assets) {
    auto id = manifest.register_file(root, path, kind);
    if (!id.ok()) return fail("register_file", path + ": " + id.error().message);
    if (wf::Status st = manifest.verify_asset(root, id.value()); !st.ok())
      return fail("verify_asset", path + ": " + st.error().message);
  }

  const std::string hash_before = wf::editor::document_content_hash(document);
  if (wf::Status st = wf::editor::save_project(root, info, manifest, document);
      !st.ok())
    return fail("save_project", st.error().message);
  auto reopened = wf::editor::open_project(root);
  if (!reopened.ok()) return fail("reopen", reopened.error().message);
  if (wf::editor::document_content_hash(reopened.value().document) != hash_before)
    return fail("hash_stability", "hash changed across save/reopen");
  // Manifest persisted: all 4 assets still verify after reopen.
  for (const auto& [id, record] : reopened.value().manifest.records()) {
    if (wf::Status st = reopened.value().manifest.verify_asset(root, id);
        !st.ok())
      return fail("verify_after_reopen", record.relative_path);
  }

  std::printf(
      "CARRIER_OK carrier=%s scene=%s objects=%zu anchor=1 camera=1 "
      "assets_registered=4 assets_verified=4 hash=%s save_reopen=stable "
      "formal_art=0\n",
      carrier.c_str(), document.name().c_str(), objects, hash_before.c_str());
  return 0;
}
