// Shuttleforge shader stages evidence tool (2026-12-25).
//
// Standalone (not in CMake, like the other *_demo tools):
//   g++ -std=c++20 -O1 -Wall -Wextra -I include
//       tools/shader_stages_demo.cpp -o /tmp/shader_stages_demo
//
// Modes:
//   write <outdir>
//     Generate example GLSL: skinned vertex (SSBO palette),
//     opaque fragment (material graph), and the three
//     compute kernels. Compile-check externally:
//       glslangValidator -V example.vert -o example.vert.spv
//       spirv-val example.vert.spv   (etc. per stage)
//   reflect <dir>
//     Parse the .spv files in <dir> with the self-written
//     SPIR-V reflection subset and reconcile them against
//     the bindings/locations the codegen declared. Prints
//     one summary line per stage; exit 1 on any issue.
//     This validates generated text + reflection only;
//     no GPU execution. Real GPU NOT_VERIFIED.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/shader_stages.h"

using namespace wf::render;

namespace {

VertexShaderOptions example_vertex_options() {
  VertexShaderOptions o;
  o.tangent = true;
  o.skinning = true;
  o.skinning_source = SkinningSource::StorageBuffer;
  return o;
}

bool write_file(const std::string& path, const std::string& text) {
  std::FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const bool ok =
      std::fwrite(text.data(), 1, text.size(), f) == text.size();
  std::fclose(f);
  return ok;
}

bool read_file(const std::string& path,
               std::vector<std::uint8_t>& out) {
  std::FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  std::uint8_t buf[8192];
  std::size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
    out.insert(out.end(), buf, buf + n);
  std::fclose(f);
  return true;
}

int mode_write(const std::string& dir) {
  const VertexCodegenResult vert =
      generate_vertex_shader(example_vertex_options());
  const FragmentCodegenResult frag =
      generate_fragment_shader(build_example_material_graph());
  struct Stage {
    const char* file;
    std::string glsl;
  };
  std::vector<Stage> stages = {{"example.vert", vert.glsl},
                               {"example.frag", frag.glsl}};
  const ComputeKernelKind kinds[] = {
      ComputeKernelKind::VegetationWind,
      ComputeKernelKind::ParticleIntegrate,
      ComputeKernelKind::HeightfieldNormals};
  const char* names[] = {"wind.comp", "particle.comp",
                         "heightfield.comp"};
  for (int i = 0; i < 3; ++i) {
    ComputeShaderOptions o;
    o.kind = kinds[i];
    if (kinds[i] == ComputeKernelKind::HeightfieldNormals) {
      o.local_size_x = 16;
      o.local_size_y = 16;
    }
    stages.push_back({names[i], generate_compute_shader(o).glsl});
  }
  for (const Stage& s : stages) {
    const std::string path = dir + "/" + s.file;
    if (!write_file(path, s.glsl)) {
      std::fprintf(stderr, "cannot write %s\n", path.c_str());
      return 1;
    }
    std::printf("wrote %s (%zu bytes)\n", path.c_str(),
                s.glsl.size());
  }
  return 0;
}

int reflect_one(const std::string& dir, const char* file,
                const std::vector<DescriptorBindingDecl>& bindings,
                const std::vector<ExpectedLocation>& locations) {
  std::vector<std::uint8_t> bytes;
  const std::string path = dir + "/" + file;
  if (!read_file(path, bytes)) {
    std::fprintf(stderr, "cannot read %s\n", path.c_str());
    return 1;
  }
  const SpirvReflection refl = parse_spirv_bytes(bytes);
  if (refl.error != SpirvError::Ok) {
    std::printf("%s: parse error %s (%s)\n", file,
                spirv_error_name(refl.error),
                refl.detail.c_str());
    return 1;
  }
  const std::vector<LinkIssue> issues =
      reconcile_spirv(refl, bindings, locations);
  std::printf(
      "%s: SPIR-V %u.%u entry=%s model=%u vars=%zu "
      "bindings=%zu locations=%zu issues=%zu\n",
      file, refl.version_major, refl.version_minor,
      refl.entry_point.c_str(), refl.execution_model,
      refl.variables.size(), bindings.size(), locations.size(),
      issues.size());
  for (const SpirvVariable& v : refl.variables)
    std::printf(
        "  var %-20s %-12s %-15s set=%d binding=%d loc=%d%s%s\n",
        v.name.c_str(), v.type_name.c_str(),
        spirv_storage_class_name(v.storage_class),
        v.descriptor_set, v.binding, v.location,
        v.is_buffer_block ? " buffer" : "",
        v.builtin ? " builtin" : "");
  for (const LinkIssue& issue : issues)
    std::printf("  ISSUE %s %s %s\n", issue.code.c_str(),
                issue.name.c_str(), issue.detail.c_str());
  return issues.empty() ? 0 : 1;
}

int mode_reflect(const std::string& dir) {
  int rc = 0;
  const VertexCodegenResult vert =
      generate_vertex_shader(example_vertex_options());
  std::vector<ExpectedLocation> vert_locations;
  for (const VertexAttributeDecl& a : vert.attributes)
    vert_locations.push_back(
        {a.name, static_cast<std::int32_t>(a.location), true});
  for (const VaryingDecl& v : vert.varyings)
    vert_locations.push_back(
        {v.name, static_cast<std::int32_t>(v.location), false});
  rc |= reflect_one(dir, "example.vert.spv", vert.bindings,
                    vert_locations);

  std::vector<DescriptorBindingDecl> frag_bindings =
      opaque_fragment_bindings();
  frag_bindings.push_back({"u_tex_albedo", 0, 2});
  std::vector<ExpectedLocation> frag_locations;
  for (const VaryingDecl& v : opaque_fragment_varyings())
    frag_locations.push_back(
        {v.name, static_cast<std::int32_t>(v.location), true});
  frag_locations.push_back({"o_color", 0, false});
  rc |= reflect_one(dir, "example.frag.spv", frag_bindings,
                    frag_locations);

  const ComputeKernelKind kinds[] = {
      ComputeKernelKind::VegetationWind,
      ComputeKernelKind::ParticleIntegrate,
      ComputeKernelKind::HeightfieldNormals};
  const char* names[] = {"wind.comp.spv", "particle.comp.spv",
                         "heightfield.comp.spv"};
  for (int i = 0; i < 3; ++i) {
    ComputeShaderOptions o;
    o.kind = kinds[i];
    if (kinds[i] == ComputeKernelKind::HeightfieldNormals) {
      o.local_size_x = 16;
      o.local_size_y = 16;
    }
    rc |= reflect_one(dir, names[i],
                      generate_compute_shader(o).bindings, {});
  }
  std::printf("reflect %s\n", rc == 0 ? "OK" : "FAILED");
  return rc;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc == 3 && std::strcmp(argv[1], "write") == 0)
    return mode_write(argv[2]);
  if (argc == 3 && std::strcmp(argv[1], "reflect") == 0)
    return mode_reflect(argv[2]);
  std::fprintf(stderr, "usage: %s write|reflect <dir>\n",
               argv[0]);
  return 2;
}
