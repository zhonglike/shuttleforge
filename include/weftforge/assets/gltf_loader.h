#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace wf {

struct GltfLoadReport {
  std::uint32_t mesh_count = 0;
  std::uint32_t primitive_count = 0;
  std::uint32_t vertex_count = 0;
  std::uint32_t triangle_count = 0;
  std::uint32_t texture_count = 0;
  std::uint32_t material_count = 0;
  std::uint32_t node_count = 0;
  std::vector<std::string> unsupported_features;
};

struct GltfLoadResult {
  Scene scene;
  GltfLoadReport report;
};

// Loads a glTF 2.0 asset (.glb binary or .gltf JSON with external/data-URI
// buffers) into a Scene with GPU resources uploaded through the RHI.
// Unsupported features (skins, animations, morph targets, sparse accessors)
// are reported, never silently dropped.
Result<GltfLoadResult> load_gltf(rhi::Device& device, const std::string& path);

}  // namespace wf
