// HUD example evidence renderer (2026-12-25). Data-layer example
// only: fake text metrics, text drawn as measured-width bars (not
// glyphs), minimap is a checker placeholder. Not formal game UI.
// Usage: ui_hud_demo <out.png>
#include <cstdio>
#include <fstream>
#include <vector>

#include "weftforge/framework/ui_layout_widgets.h"
#include "weftforge/render/software_render.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: ui_hud_demo <out.png>\n");
    return 2;
  }
  using namespace wf::ui;
  TextMeasurer metrics = make_fake_monospace_metrics();
  wf::l10n::AccessibilitySettings a11y;
  Node hud = build_hud_example(1280, 720, 0.65f, 4,
                               "前方有河，慢点走。", a11y);
  LayoutMap layout;
  layout_tree(hud, {0, 0, 1280, 720}, metrics, layout);
  std::vector<DrawCmd> cmds;
  generate_draw_list(hud, layout, metrics, a11y, cmds);
  RgbImage img = rasterize_draw_list(cmds, 1280, 720,
                                     {0.10f, 0.14f, 0.18f, 1});
  wf::render::SoftImage soft;
  soft.width = img.width;
  soft.height = img.height;
  soft.rgb = img.rgb;
  std::vector<std::uint8_t> png = wf::render::soft_encode_png(soft);
  std::ofstream out(argv[1], std::ios::binary);
  if (!out) return 1;
  out.write(reinterpret_cast<const char*>(png.data()),
            static_cast<std::streamsize>(png.size()));
  std::printf("hud cmds=%zu fnv=%016llx png=%zu bytes\n", cmds.size(),
              static_cast<unsigned long long>(img.fnv1a()), png.size());
  return out ? 0 : 1;
}
