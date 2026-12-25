#pragma once

// WEFTFORGE editor core: document -> runtime scene projection (ADR-0007).
//
// Builds a wf::Scene from an EditorDocument for viewport rendering and
// play preview. One-way: runtime GPU state never flows back into the
// document. Mesh assets are loaded through the runtime glTF pipeline;
// material parameters come from the document (asset material parameters
// are the base, document overrides win per-field where set).

#include "weftforge/core/result.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace wf::editor {

// Builds the runtime scene. Assets are verified against the manifest and
// project root before loading; missing/corrupt assets fail the build with
// a named error (no silent placeholder substitution).
Result<Scene> build_runtime_scene(const EditorDocument& document, const AssetManifest& manifest,
                                  const std::string& project_root, rhi::Device& device);

}  // namespace wf::editor
