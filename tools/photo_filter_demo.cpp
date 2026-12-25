// Photo-mode filter evidence renderer (2026-12-25):
// salt-flat software-render reference frame (simplified
// box geometry, CPU rasterizer -- NOT formal assets, NOT
// the GPU image) with three filter-chain presets applied
// side by side: original | warm_sun | film. Data-layer
// example only; look verdict = owner.
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/photo_mode.h"

using namespace wf;

int main(int argc, char** argv) {
  const std::string out_path =
      argc > 1 ? argv[1]
               : "docs/reports/photo-mode-20261225/"
                 "photo_filter_triptych.png";
  std::vector<render::SoftTriangle> tris;
  std::vector<render::SoftMaterial> mats;
  if (!render::build_saltflat_reference_scene(tris, mats)) {
    std::fprintf(stderr, "scene build failed\n");
    return 1;
  }
  const auto env = render::soft_environment_at(18.7f);
  render::SoftCamera cam;
  constexpr int kW = 640, kH = 360;
  const auto base =
      render::render_software_aa(tris, mats, cam, env, kW, kH, 256, true);

  struct Variant {
    const char* name;
    photo::FilterChain chain;
  };
  const Variant variants[3] = {
      {"original", photo::preset_original()},
      {"warm_sun", photo::preset_warm_sun()},
      {"film", photo::preset_film()},
  };
  render::SoftImage triptych;
  triptych.width = kW * 3;
  triptych.height = kH;
  triptych.rgb.assign(static_cast<std::size_t>(kW) * 3 * kH * 3, 0);
  for (int v = 0; v < 3; ++v) {
    render::SoftImage img = base;
    if (photo::apply_filter(img, variants[v].chain) !=
        photo::PhotoError::Ok) {
      std::fprintf(stderr, "filter %s failed\n", variants[v].name);
      return 1;
    }
    std::printf("%s fnv=%016llx\n", variants[v].name,
                static_cast<unsigned long long>(img.fnv1a()));
    for (int y = 0; y < kH; ++y) {
      std::uint8_t* dst = &triptych.rgb[
          (static_cast<std::size_t>(y) * kW * 3 + v * kW) * 3];
      const std::uint8_t* src =
          &img.rgb[static_cast<std::size_t>(y) * kW * 3];
      for (int i = 0; i < kW * 3; ++i) dst[i] = src[i];
    }
  }
  const auto png = render::soft_encode_png(triptych);
  std::FILE* f = std::fopen(out_path.c_str(), "wb");
  if (!f) {
    std::fprintf(stderr, "cannot open %s\n", out_path.c_str());
    return 1;
  }
  std::fwrite(png.data(), 1, png.size(), f);
  std::fclose(f);
  std::printf("wrote %s %dx%d png=%zu bytes triptych fnv=%016llx\n",
              out_path.c_str(), triptych.width, triptych.height,
              png.size(),
              static_cast<unsigned long long>(triptych.fnv1a()));
  return 0;
}
