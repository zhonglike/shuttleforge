#include "weftforge/editor/asset_library.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <system_error>

#include "weftforge/core/filesystem.h"

namespace wf::editor {
namespace {

std::string lower_extension(const std::string& path) {
  const std::size_t dot = path.rfind('.');
  if (dot == std::string::npos) {
    return "";
  }
  std::string ext = path.substr(dot + 1);
  for (char& c : ext) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return ext;
}

std::string to_forward_slashes(std::string path) {
  std::replace(path.begin(), path.end(), '\\', '/');
  return path;
}

}  // namespace

AssetKind classify_asset_path(const std::string& relative_path) {
  const std::string ext = lower_extension(relative_path);
  if (ext == "glb" || ext == "gltf") {
    return AssetKind::Mesh;
  }
  if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "tga" ||
      ext == "webp") {
    return AssetKind::Texture;
  }
  if (ext == "wfmat") {
    return AssetKind::Material;
  }
  return AssetKind::Other;
}

Result<std::vector<AssetFileInfo>> scan_project_assets(const std::string& project_root,
                                                       const AssetManifest& manifest) {
  const std::filesystem::path assets_dir = std::filesystem::path(project_root) / "assets";
  std::vector<AssetFileInfo> result;
  std::error_code ec;
  if (!std::filesystem::exists(assets_dir, ec)) {
    return result;  // no assets directory yet: empty library, not an error
  }
  std::filesystem::recursive_directory_iterator it(assets_dir, ec);
  if (ec) {
    return make_error(ErrorCode::IoError, "cannot scan assets directory: " + ec.message());
  }
  const std::filesystem::recursive_directory_iterator end;
  for (; it != end; it.increment(ec)) {
    if (ec) {
      return make_error(ErrorCode::IoError, "assets scan failed: " + ec.message());
    }
    if (!it->is_regular_file(ec)) {
      continue;
    }
    const std::string relative =
        to_forward_slashes(std::filesystem::relative(it->path(), project_root, ec).generic_string());
    if (ec) {
      continue;
    }
    AssetFileInfo info;
    info.relative_path = relative;
    info.kind = classify_asset_path(relative);
    info.size_bytes = it->file_size(ec);
    if (ec) {
      info.size_bytes = 0;
    }
    // Registration state by content hash: identical content under any
    // path is the same asset (ADR-0009 dedupe).
    auto bytes = fs::read_binary_file(it->path().string());
    if (bytes.ok()) {
      const AssetId id = asset_id_from_digest(sha256(bytes.value().data(), bytes.value().size()));
      if (manifest.find(id) != nullptr) {
        info.registered = true;
        info.asset_id = id;
      }
    }
    result.push_back(info);
  }
  std::sort(result.begin(), result.end(), [](const AssetFileInfo& a, const AssetFileInfo& b) {
    return a.relative_path < b.relative_path;
  });
  return result;
}

std::vector<ObjectId> asset_references(const EditorDocument& document, AssetId asset_id) {
  std::vector<ObjectId> references;
  for (const auto& [id, object] : document.objects()) {
    const bool mesh_ref =
        object.components.mesh.has_value() && object.components.mesh->asset == asset_id;
    const bool material_ref = object.components.material.has_value() &&
                              object.components.material->asset == asset_id;
    if (mesh_ref || material_ref) {
      references.push_back(id);
    }
  }
  return references;
}

Result<std::string> relocate_asset(const std::string& project_root, AssetManifest& manifest,
                                   AssetId asset_id) {
  const AssetRecord* record = manifest.find(asset_id);
  if (record == nullptr) {
    return make_error(ErrorCode::NotFound, "asset not in manifest: " + asset_id.to_string());
  }
  auto scanned = scan_project_assets(project_root, manifest);
  if (!scanned.ok()) {
    return scanned.error();
  }
  for (const AssetFileInfo& info : scanned.value()) {
    if (info.registered && info.asset_id == asset_id) {
      if (Status status = manifest.update_path(project_root, asset_id, info.relative_path);
          !status.ok()) {
        return status.error();
      }
      return info.relative_path;
    }
  }
  return make_error(ErrorCode::NotFound,
                    "no file with matching content found for asset " + asset_id.to_string() +
                        " (expected at " + record->relative_path + ")");
}

}  // namespace wf::editor
