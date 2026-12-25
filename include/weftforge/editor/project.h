#pragma once

// WEFTFORGE editor core: project files (ADR-0009 project manifest).
//
// A project directory holds project.wfproj (this file's format), the
// asset manifest, scene documents under scenes/, source assets under
// assets/ and cooked output under cooked/. Open is all-or-nothing: on
// any error the caller's current document/manifest stay untouched.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"

namespace wf::editor {

constexpr std::uint32_t kProjectSchemaVersion = 1;

struct ProjectInfo {
  std::string name;
  std::uint32_t schema_version = kProjectSchemaVersion;
  std::string default_scene = "main.wfscene";  // file name under scenes/
  std::vector<std::string> scenes;             // scene file names
};

struct OpenProjectResult {
  ProjectInfo info;
  AssetManifest manifest;
  EditorDocument document;  // default scene
  // True when a leftover ".tmp" sibling from an interrupted save was
  // found. The renamed target stayed authoritative; the tmp file is
  // reported, never auto-adopted (ADR-0009).
  bool interrupted_save_found = false;
  std::string interrupted_save_path;
};

// Creates the project layout and writes project.wfproj, an empty asset
// manifest and the default scene. Fails with AlreadyExists when a
// project file is already present.
Result<ProjectInfo> create_project(const std::string& project_root, const std::string& name);

// Loads project.wfproj + manifest + default scene and verifies every
// referenced asset (missing/corrupt assets fail with a named error).
Result<OpenProjectResult> open_project(const std::string& project_root);

// Saves manifest first, then the scene document (ADR-0009 ordering), and
// refreshes project.wfproj. All writes are atomic.
Status save_project(const std::string& project_root, const ProjectInfo& info,
                    const AssetManifest& manifest, const EditorDocument& document);

std::string project_info_to_json(const ProjectInfo& info);
Result<ProjectInfo> project_info_from_json(const std::string& text);

}  // namespace wf::editor
