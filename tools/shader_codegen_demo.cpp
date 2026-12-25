// Emits the example fragment shader + frame graph plan
// snapshot for external validation (glslangValidator -V,
// spirv-val). Usage: shader_codegen_demo <out_dir>
// Writes example_material.frag and frame_graph_plan.txt.
// Evidence tool only; no GPU execution.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "weftforge/render/frame_graph_plan.h"
#include "weftforge/render/shader_codegen.h"

int main(int argc, char** argv) {
  if (argc != 2) {
    std::fprintf(stderr, "usage: %s <out_dir>\n", argv[0]);
    return 2;
  }
  const std::filesystem::path dir = argv[1];
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);

  using namespace wf::render;
  const FragmentCodegenResult gen =
      generate_fragment_shader(build_example_material_graph());
  if (gen.error != ShaderIfaceError::Ok) {
    std::fprintf(stderr, "codegen failed: %s %s\n",
                 shader_iface_error_name(gen.error),
                 gen.detail.c_str());
    return 1;
  }
  const auto issues =
      validate_shader_interface(gen.interface, gen.glsl);
  if (!issues.empty()) {
    for (const auto& i : issues)
      std::fprintf(stderr, "interface issue: %s %s %s\n",
                   shader_iface_error_name(i.error),
                   i.name.c_str(), i.detail.c_str());
    return 1;
  }
  {
    std::ofstream f(dir / "example_material.frag");
    f << gen.glsl;
  }
  const FgPlan plan =
      build_example_frame_graph().compile(1920, 1080);
  if (plan.error != FgError::Ok) {
    std::fprintf(stderr, "frame graph failed: %s %s\n",
                 fg_error_name(plan.error),
                 plan.error_detail.c_str());
    return 1;
  }
  {
    std::ofstream f(dir / "frame_graph_plan.txt");
    f << plan.snapshot;
  }
  std::printf(
      "frag_bytes=%zu passes=%zu culled=%zu peak=%llu "
      "peak_aliased=%llu\n",
      gen.glsl.size(), plan.passes.size(),
      plan.culled_passes.size(),
      static_cast<unsigned long long>(plan.peak_transient_bytes),
      static_cast<unsigned long long>(plan.peak_aliased_bytes));
  return 0;
}
