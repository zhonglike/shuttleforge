#pragma once

// WEFTFORGE editor core: project asset library (WF-M3-010 foundation).
//
// Scans the project's assets/ tree, classifies files, registers content
// into the ADR-0009 manifest (content-addressed IDs dedupe identical
// files), answers reference queries against a document, and relocates
// moved files by content hash. No GPU state lives here; thumbnails are
// an editor-application concern built on these records.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"

namespace wf::editor {

struct AssetFileInfo {
  std::string relative_path;  // relative to project root, forward slashes
  AssetKind kind = AssetKind::Other;
  std::uint64_t size_bytes = 0;
  bool registered = false;
  AssetId asset_id = kInvalidAssetId;  // valid when registered
};

// Classifies by file extension (case-insensitive).
AssetKind classify_asset_path(const std::string& relative_path);

// Recursive scan of <project_root>/assets. Registration state comes from
// the manifest (matched by content hash, so a moved file still shows as
// registered under its asset ID).
Result<std::vector<AssetFileInfo>> scan_project_assets(const std::string& project_root,
                                                       const AssetManifest& manifest);

// Objects referencing the asset through mesh or material components.
std::vector<ObjectId> asset_references(const EditorDocument& document, AssetId asset_id);

// Finds a file under assets/ whose content hash matches the asset record
// and updates the manifest path. Fails with NotFound when no file matches.
Result<std::string> relocate_asset(const std::string& project_root, AssetManifest& manifest,
                                   AssetId asset_id);

}  // namespace wf::editor
