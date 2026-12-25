// Shuttleforge Metal codegen evidence tool (2026-12-25).
// Generates MSL vertex+fragment for the example material
// (plain + skinned variants), structurally validates the
// text, and writes .metal evidence files. There is no
// Metal compiler on this Linux VM: the output has never
// been compiled by the Metal toolchain (NOT_VERIFIED).
// Usage: metal_codegen_demo <output-dir>
#include <cstdio>
#include <fstream>
#include <string>

#include "weftforge/render/metal_compat.h"

using namespace wf::render;

namespace {

bool write_file(const std::string& path,
                const std::string& text) {
  std::ofstream out(path, std::ios::binary);
  if (!out) return false;
  out << text;
  return static_cast<bool>(out);
}

int emit(const std::string& dir, const std::string& stem,
         const MetalShaderOptions& opt) {
  const MetalCodegenResult gen =
      generate_metal_shaders(build_example_material_graph(),
                             opt);
  if (!gen.ok) {
    std::printf("%s FAILED %s\n", stem.c_str(),
                gen.detail.c_str());
    return 1;
  }
  const auto issues = validate_msl_structure(gen);
  const auto bind_issues = validate_metal_bindings(gen.bindings);
  std::printf(
      "%s ok vertex=%zuB fragment=%zuB bindings=%zu "
      "structure_issues=%zu binding_issues=%zu\n",
      stem.c_str(), gen.vertex_msl.size(),
      gen.fragment_msl.size(), gen.bindings.size(),
      issues.size(), bind_issues.size());
  if (!issues.empty() || !bind_issues.empty()) return 1;
  if (!write_file(dir + "/" + stem + "_vertex.metal",
                  gen.vertex_msl) ||
      !write_file(dir + "/" + stem + "_fragment.metal",
                  gen.fragment_msl)) {
    std::printf("%s FAILED write\n", stem.c_str());
    return 1;
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::printf("usage: metal_codegen_demo <output-dir>\n");
    return 2;
  }
  const std::string dir = argv[1];
  int rc = emit(dir, "example_opaque", MetalShaderOptions{});
  MetalShaderOptions skinned;
  skinned.skinning = true;
  skinned.tangent = true;
  rc |= emit(dir, "example_opaque_skinned", skinned);
  std::printf(
      "MSL text + structural validation only; Metal "
      "compile/run NOT_VERIFIED (no Apple toolchain/GPU "
      "on this VM)\n");
  return rc;
}
