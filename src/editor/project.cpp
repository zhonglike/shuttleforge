#include "weftforge/editor/project.h"

#include "nlohmann/json.hpp"
#include "weftforge/core/filesystem.h"

namespace wf::editor {
namespace {

using Json = nlohmann::json;

std::string project_file_path(const std::string& root) {
  return fs::join_path(root, "project.wfproj");
}

bool has_tmp_suffix(const std::string& name) {
  return name.size() > 4 && name.compare(name.size() - 4, 4, ".tmp") == 0;
}

}  // namespace

std::string project_info_to_json(const ProjectInfo& info) {
  Json json;
  json["format"] = "weftforge-project";
  json["schema_version"] = info.schema_version;
  json["name"] = info.name;
  json["default_scene"] = info.default_scene;
  json["scenes"] = info.scenes;
  return json.dump(2) + "\n";
}

Result<ProjectInfo> project_info_from_json(const std::string& text) {
  Json json;
  try {
    json = Json::parse(text);
  } catch (const std::exception& e) {
    return make_error(ErrorCode::ParseError,
                      std::string("project file is not valid JSON: ") + e.what());
  }
  if (!json.is_object() || json.value("format", std::string()) != "weftforge-project") {
    return make_error(ErrorCode::ParseError, "project file format is not 'weftforge-project'");
  }
  ProjectInfo info;
  info.schema_version = json.value("schema_version", 0u);
  if (info.schema_version == 0 || info.schema_version > kProjectSchemaVersion) {
    return make_error(ErrorCode::ParseError,
                      "unsupported project schema_version " +
                          std::to_string(info.schema_version) + " (supported <= " +
                          std::to_string(kProjectSchemaVersion) + ")");
  }
  info.name = json.value("name", std::string());
  if (info.name.empty()) {
    return make_error(ErrorCode::ParseError, "project file field 'name' must be a string");
  }
  info.default_scene = json.value("default_scene", std::string("main.wfscene"));
  if (json.contains("scenes") && json["scenes"].is_array()) {
    for (const auto& scene : json["scenes"]) {
      if (scene.is_string()) {
        info.scenes.push_back(scene.get<std::string>());
      }
    }
  }
  if (info.scenes.empty()) {
    info.scenes.push_back(info.default_scene);
  }
  return info;
}

Result<ProjectInfo> create_project(const std::string& project_root, const std::string& name) {
  if (name.empty()) {
    return make_error(ErrorCode::InvalidArgument, "project name must not be empty");
  }
  if (fs::file_exists(project_file_path(project_root))) {
    return make_error(ErrorCode::AlreadyExists,
                      "project already exists: " + project_file_path(project_root));
  }
  for (const char* subdir : {"", "scenes", "assets", "cooked"}) {
    const std::string path = subdir[0] == '\0' ? project_root : fs::join_path(project_root, subdir);
    if (Status status = fs::ensure_directory(path); !status.ok()) {
      return status.error();
    }
  }
  ProjectInfo info;
  info.name = name;
  info.scenes = {info.default_scene};
  AssetManifest manifest;
  EditorDocument document = EditorDocument::create(name + " Scene");
  if (Status status = save_project(project_root, info, manifest, document); !status.ok()) {
    return status.error();
  }
  return info;
}

Result<OpenProjectResult> open_project(const std::string& project_root) {
  auto text = fs::read_text_file(project_file_path(project_root));
  if (!text.ok()) {
    return make_error(text.error().code,
                      "cannot open project at " + project_root + ": " + text.error().message);
  }
  auto info = project_info_from_json(text.value());
  if (!info.ok()) {
    return info.error();
  }
  auto manifest = load_manifest(project_root);
  if (!manifest.ok()) {
    return manifest.error();
  }
  auto document = load_document(project_root, info.value().default_scene);
  if (!document.ok()) {
    return document.error();
  }
  if (Status verified = verify_document_assets(document.value(), manifest.value(), project_root);
      !verified.ok()) {
    return verified.error();
  }
  OpenProjectResult result;
  result.info = info.value();
  result.manifest = std::move(manifest.value());
  result.document = std::move(document.value());
  // Interrupted-save detection: any ".tmp" sibling in the project root or
  // scenes/ means a save died mid-write. The renamed targets loaded above
  // are authoritative; surface the leftover for cleanup.
  for (const std::string& dir : {project_root, fs::join_path(project_root, "scenes")}) {
    auto entries = fs::list_directory(dir);
    if (!entries.ok()) {
      continue;
    }
    for (const std::string& entry : entries.value()) {
      if (has_tmp_suffix(entry)) {
        result.interrupted_save_found = true;
        result.interrupted_save_path = fs::join_path(dir, entry);
        break;
      }
    }
    if (result.interrupted_save_found) {
      break;
    }
  }
  return result;
}

Status save_project(const std::string& project_root, const ProjectInfo& info,
                    const AssetManifest& manifest, const EditorDocument& document) {
  if (Status status = fs::ensure_directory(fs::join_path(project_root, "scenes")); !status.ok()) {
    return status;
  }
  if (Status status = save_manifest(manifest, project_root); !status.ok()) {
    return status;
  }
  if (Status status = save_document(document, project_root, info.default_scene); !status.ok()) {
    return status;
  }
  return fs::write_text_file_atomic(project_file_path(project_root), project_info_to_json(info));
}

}  // namespace wf::editor
