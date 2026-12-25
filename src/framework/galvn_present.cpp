// gal_vn node presentation (B14-05). See header.
#include "weftforge/framework/galvn_present.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {
namespace {
Status bad(const char* m) {
  return make_error(ErrorCode::InvalidArgument, m);
}
std::uint64_t fnv1a(const std::uint8_t* data, std::size_t n) {
  std::uint64_t h = 1469598103934665603ull;
  for (std::size_t i = 0; i < n; ++i) {
    h ^= data[i];
    h *= 1099511628211ull;
  }
  return h;
}
float linear_to_srgb(float c) {
  c = std::max(0.0f, std::min(1.0f, c));
  return c <= 0.0031308f ? c * 12.92f
                         : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}
UiColor scale(UiColor c, float k) {
  return {c.r * k, c.g * k, c.b * k, 1.0f};
}
UiColor mix(UiColor a, UiColor b, float t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
          a.b + (b.b - a.b) * t, 1.0f};
}
}  // namespace

Result<GalVnPresentation> render_galvn_presentation(
    const GalVnSession& session, const SkinRenderBinding& binding,
    int width, int height, std::int64_t selected_index) {
  if (width < 64 || height < 64)
    return bad("galvn presentation size invalid").error();
  const GalVnNode& node = session.node();
  const std::int64_t choice_count =
      node.kind == GalVnNodeKind::Choice
          ? static_cast<std::int64_t>(node.choices.size())
          : 0;
  if (selected_index < -1 || selected_index >= choice_count)
    return bad("galvn presentation selection out of range").error();

  GalVnPresentation out;
  out.width = width;
  out.height = height;
  out.node_id = session.current_node();
  out.node_kind = node.kind;
  out.choices_shown = choice_count;
  out.selected = selected_index;
  for (std::int64_t i = 0; i < choice_count; ++i)
    if (session.choice_available(static_cast<std::size_t>(i)))
      ++out.choices_available;
  out.rgb.assign(static_cast<std::size_t>(width) * height * 3, 0);
  auto put = [&](int x, int y, UiColor c) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    std::size_t i = (static_cast<std::size_t>(y) * width + x) * 3;
    out.rgb[i] = static_cast<std::uint8_t>(linear_to_srgb(c.r) * 255.0f + 0.5f);
    out.rgb[i + 1] =
        static_cast<std::uint8_t>(linear_to_srgb(c.g) * 255.0f + 0.5f);
    out.rgb[i + 2] =
        static_cast<std::uint8_t>(linear_to_srgb(c.b) * 255.0f + 0.5f);
  };
  auto rect = [&](int x0, int y0, int x1, int y1, UiColor c) {
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) put(x, y, c);
  };
  auto border = [&](int x0, int y0, int x1, int y1, UiColor c) {
    for (int x = x0; x < x1; ++x) { put(x, y0, c); put(x, y1 - 1, c); }
    for (int y = y0; y < y1; ++y) { put(x0, y, c); put(x1 - 1, y, c); }
  };

  // Scene backdrop: vertical gradient background->surface.
  for (int y = 0; y < height; ++y) {
    const float t = static_cast<float>(y) / static_cast<float>(height);
    rect(0, y, width, y + 1, mix(binding.background, binding.surface, t));
  }
  // Backlog progress pips (top-left): one per backlog
  // entry, capped; presentation of reading progress.
  const int pip = 4;
  const std::size_t pips = std::min<std::size_t>(session.backlog().size(), 32);
  for (std::size_t i = 0; i < pips; ++i)
    rect(8 + static_cast<int>(i) * (pip + 3), 8,
         8 + static_cast<int>(i) * (pip + 3) + pip, 8 + pip,
         binding.accent);

  const int margin = std::max(8, static_cast<int>(binding.spacing_px));
  const int panel_h = height / 3;
  const int panel_y0 = height - panel_h - margin;
  const int panel_y1 = height - margin;
  const int panel_x0 = margin, panel_x1 = width - margin;
  rect(panel_x0, panel_y0, panel_x1, panel_y1, binding.surface);
  border(panel_x0, panel_y0, panel_x1, panel_y1, binding.accent);

  if (node.kind == GalVnNodeKind::Ending) {
    // Ending banner: accent band + ending-id length bar.
    const int band_y0 = height / 3, band_y1 = band_y0 + height / 6;
    rect(margin, band_y0, width - margin, band_y1, binding.accent);
    const int bar_w = std::min(width - 2 * margin,
                               static_cast<int>(node.ending_id.size()) * 8);
    rect(margin + 8, band_y0 + 8, margin + 8 + bar_w, band_y0 + 16,
         binding.text);
  }

  if (node.kind == GalVnNodeKind::Line ||
      node.kind == GalVnNodeKind::EndingGate) {
    // Speaker name plate (width by speaker length).
    if (!node.speaker.empty()) {
      const int plate_w =
          16 + static_cast<int>(node.speaker.size()) * 7;
      rect(panel_x0 + margin, panel_y0 - 14,
           panel_x0 + margin + plate_w, panel_y0 + 2, binding.accent);
      rect(panel_x0 + margin + 6, panel_y0 - 10,
           panel_x0 + margin + plate_w - 6, panel_y0 - 4, binding.text);
    }
    // Text bars: wrapped lines sized by text length
    // (presentation layout, not glyph rasterization).
    const int chars_per_line = std::max(
        8, (panel_x1 - panel_x0 - 2 * margin) / 7);
    std::size_t remaining = node.text.size();
    int line_y = panel_y0 + margin;
    while (remaining > 0 && line_y + 6 < panel_y1 - margin) {
      const std::size_t take =
          std::min<std::size_t>(remaining, chars_per_line);
      rect(panel_x0 + margin, line_y,
           panel_x0 + margin + static_cast<int>(take) * 7, line_y + 6,
           binding.text);
      remaining -= take;
      line_y += 12;
    }
    // Advance indicator (bottom-right accent triangle-ish pip).
    rect(panel_x1 - margin - 8, panel_y1 - margin - 8,
         panel_x1 - margin, panel_y1 - margin, binding.accent);
  }

  if (node.kind == GalVnNodeKind::Choice) {
    const int btn_h = 22, gap = 8;
    const int total_h = static_cast<int>(choice_count) * (btn_h + gap);
    int btn_y = std::max(margin, (height - total_h) / 2 - panel_h / 2);
    for (std::int64_t i = 0; i < choice_count; ++i) {
      const bool available =
          session.choice_available(static_cast<std::size_t>(i));
      const bool selected = i == selected_index;
      const int bx0 = width / 4, bx1 = width - width / 4;
      UiColor fill = available ? binding.surface
                               : scale(binding.surface, 0.45f);
      if (selected) fill = mix(fill, binding.accent, 0.35f);
      rect(bx0, btn_y, bx1, btn_y + btn_h, fill);
      border(bx0, btn_y, bx1, btn_y + btn_h,
             selected ? binding.text
                      : available ? binding.accent
                                  : scale(binding.accent, 0.4f));
      // Label bar sized by choice label length.
      const int label_w = std::min(
          bx1 - bx0 - 24,
          static_cast<int>(node.choices[static_cast<std::size_t>(i)]
                               .label.size()) *
              7);
      rect(bx0 + 12, btn_y + 8, bx0 + 12 + label_w, btn_y + 14,
           available ? binding.text : scale(binding.text, 0.4f));
      if (!available)  // locked marker pip
        rect(bx1 - 18, btn_y + 7, bx1 - 10, btn_y + 15,
             scale(binding.accent, 0.4f));
      btn_y += btn_h + gap;
    }
  }

  out.hash = fnv1a(out.rgb.data(), out.rgb.size());
  out.grade = SkinEvidenceGrade::CpuSoftware;
  out.gpu_verified = false;
  return out;
}

}  // namespace wf::framework
