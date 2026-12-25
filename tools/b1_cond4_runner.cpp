// B1 condition-4 runner (2026-12-19, self-approval; GPT unavailable).
// Start a generated template project with the real engine path:
// wf::editor::open_project -> enter entry scene (document loaded,
// TemplateAnchor + CameraRig present) -> basic flow: traversal +
// save_project + reopen with identical document_content_hash.
// Software only: no rendering, no GPU, no formal art/gameplay claim.
// Usage: b1_cond4_runner <project_dir> <expected_template_name>
// Exit 0 + COND4_OK line on success; named COND4_FAIL otherwise.
// NOTE: save_project rewrites the project dir atomically; the driver
// (tools/b1_cond4_check.py) always passes a scratch copy.
#include <cstdio>
#include <string>

#include "weftforge/editor/document_io.h"
#include "weftforge/editor/project.h"

namespace {

int fail(const char* step, const std::string& detail) {
  std::printf("COND4_FAIL step=%s detail=%s\n", step, detail.c_str());
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) {
    return fail("args", "usage: b1_cond4_runner <project_dir> <name>");
  }
  const std::string root = argv[1];
  const std::string expected_name = argv[2];

  auto opened = wf::editor::open_project(root);
  if (!opened.ok()) {
    return fail("open_project", opened.error().message);
  }
  const auto& info = opened.value().info;
  const auto& document = opened.value().document;
  if (info.name != expected_name) {
    return fail("project_name", info.name + " != " + expected_name);
  }
  if (info.default_scene != "main.wfscene") {
    return fail("default_scene", info.default_scene);
  }
  if (opened.value().interrupted_save_found) {
    return fail("interrupted_save", opened.value().interrupted_save_path);
  }

  // Entered the entry scene: anchor + camera must be live objects.
  bool anchor = false;
  bool camera = false;
  std::size_t objects = 0;
  for (const wf::editor::ObjectId id : document.traversal_order()) {
    const wf::editor::SceneObject* object = document.find(id);
    if (object == nullptr) {
      return fail("traversal", "null object in traversal_order");
    }
    ++objects;
    if (object->name == "TemplateAnchor" &&
        object->components.material.has_value()) {
      anchor = true;
    }
    if (object->name == "CameraRig" &&
        object->components.camera.has_value()) {
      camera = true;
    }
  }
  if (!anchor) return fail("scene_entry", "TemplateAnchor missing");
  if (!camera) return fail("scene_entry", "CameraRig missing");

  // Basic flow: save + reopen, content hash must be stable.
  const std::string hash_before =
      wf::editor::document_content_hash(document);
  if (wf::Status status = wf::editor::save_project(
          root, info, opened.value().manifest, document);
      !status.ok()) {
    return fail("save_project", status.error().message);
  }
  auto reopened = wf::editor::open_project(root);
  if (!reopened.ok()) {
    return fail("reopen", reopened.error().message);
  }
  const std::string hash_after =
      wf::editor::document_content_hash(reopened.value().document);
  if (hash_before != hash_after) {
    return fail("hash_stability", hash_before + " != " + hash_after);
  }

  std::printf(
      "COND4_OK template=%s scene=%s objects=%zu anchor=1 camera=1 "
      "hash=%s save_reopen=stable\n",
      expected_name.c_str(), document.name().c_str(), objects,
      hash_before.c_str());
  return 0;
}
