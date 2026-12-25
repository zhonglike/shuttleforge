#pragma once

// Shuttleforge UI draw-list glyph consumer (2026-12-25).
// Integration layer between ui_layout_widgets.h (layout + draw
// commands, text as measured lines) and font_raster.h (real
// TrueType/CFF outlines + coverage rasterization): Text commands
// are consumed as actual glyphs blended by coverage, replacing the
// measured-width bars of rasterize_draw_list for evidence renders.
//
// Honest scope: CPU software consumer only. No shaping (codepoints
// laid out left-to-right with kern-table kerning only, no
// GSUB/GPOS, no bidi), no hinting, no subpixel positioning (pen
// snapped to whole px per glyph), no RHI/GPU text path, no editor
// GUI. The Chinese HUD builder below is an integration example,
// NOT formal game UI; look/feel NOT_VERIFIED. Font files are
// supplied by the caller (system fonts read-only in tools/tests);
// no font is bundled or redistributed here.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "weftforge/framework/font_raster.h"
#include "weftforge/framework/ui_layout_widgets.h"

namespace wf::ui {

// Real-advance measurer backed by a parsed font. Codepoints the
// primary font does not map fall back to the fallback font's
// advance when given, else the primary .notdef advance. The fonts
// must outlive the measurer. Kerning is NOT included (the
// TextMeasurer interface is per-codepoint); the glyph consumer
// below applies kern-table kerning while drawing, so drawn width
// can differ from measured width by the kern sum.
inline TextMeasurer make_font_text_measurer(const font::Font& primary,
                                            const font::Font* fallback =
                                                nullptr) {
  TextMeasurer m;
  m.advance = [&primary, fallback](std::uint32_t cp, float font_size) {
    if (primary.glyph_id(cp) != 0 || cp == 0)
      return primary.advance_px(cp, font_size);
    if (fallback && fallback->glyph_id(cp) != 0)
      return fallback->advance_px(cp, font_size);
    return primary.advance_px(cp, font_size);  // .notdef advance
  };
  if (primary.units_per_em() > 0) {
    float extent = static_cast<float>(primary.ascender_units() -
                                      primary.descender_units()) /
                   static_cast<float>(primary.units_per_em());
    m.line_height_factor = clampf(extent, 1.15f, 1.5f);
  }
  return m;
}

struct GlyphConsumeStats {
  int text_cmds = 0;
  int glyphs_drawn = 0;    // bitmaps with coverage blended
  int glyphs_empty = 0;    // space-like: advance only
  int glyphs_missing = 0;  // unmapped in both fonts (.notdef drawn)
  long ink_pixels = 0;     // pixels blended with coverage > 0
};

// Consume a draw list into an existing RGB image (size must match
// the layout viewport). Rect/rounded/border/image commands behave
// as in rasterize_draw_list; Text commands draw real glyphs:
// coverage * color alpha blended over the current pixels, pen
// advanced by real advances + kern-table kerning, baseline placed
// from the primary font's ascender/descender inside the line rect.
// Clip push/pop is honored for every command including glyphs.
inline void rasterize_draw_list_glyphs_into(
    const std::vector<DrawCmd>& cmds, RgbImage& img,
    const font::Font& primary, const font::Font* fallback = nullptr,
    GlyphConsumeStats* stats = nullptr) {
  const int w = img.width, h = img.height;
  if (w <= 0 || h <= 0 ||
      img.rgb.size() != static_cast<std::size_t>(w) * h * 3)
    return;
  GlyphConsumeStats local;
  auto blend = [&](int x, int y, UiColor c, float coverage01) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    float a = clampf(c.a, 0, 1) * clampf(coverage01, 0, 1);
    if (a <= 0) return;
    std::size_t i = (static_cast<std::size_t>(y) * w + x) * 3;
    img.rgb[i] = static_cast<std::uint8_t>(
        img.rgb[i] * (1 - a) + clampf(c.r, 0, 1) * 255 * a);
    img.rgb[i + 1] = static_cast<std::uint8_t>(
        img.rgb[i + 1] * (1 - a) + clampf(c.g, 0, 1) * 255 * a);
    img.rgb[i + 2] = static_cast<std::uint8_t>(
        img.rgb[i + 2] * (1 - a) + clampf(c.b, 0, 1) * 255 * a);
  };
  std::vector<UiRect> clips{
      {0, 0, static_cast<float>(w), static_cast<float>(h)}};
  auto in_clip = [&](int x, int y) {
    const UiRect& c = clips.back();
    return x >= c.x && y >= c.y && x < c.x + c.w && y < c.y + c.h;
  };
  // Glyph cache for this call: (font slot, gid, font_size*100).
  std::map<std::tuple<int, int, int>, font::GlyphBitmap> cache;
  auto glyph = [&](const font::Font& f, int slot, std::uint16_t gid,
                   float px) -> const font::GlyphBitmap& {
    auto key = std::make_tuple(slot, static_cast<int>(gid),
                               static_cast<int>(std::lround(px * 100)));
    auto it = cache.find(key);
    if (it == cache.end())
      it = cache.emplace(key, font::rasterize_glyph(f, gid, px, 4)).first;
    return it->second;
  };

  for (const DrawCmd& cmd : cmds) {
    if (cmd.kind == DrawKind::ClipPush) {
      UiRect prev = clips.back();
      float x0 = std::max(prev.x, cmd.rect.x);
      float y0 = std::max(prev.y, cmd.rect.y);
      float x1 = std::min(prev.x + prev.w, cmd.rect.x + cmd.rect.w);
      float y1 = std::min(prev.y + prev.h, cmd.rect.y + cmd.rect.h);
      clips.push_back(
          {x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0)});
      continue;
    }
    if (cmd.kind == DrawKind::ClipPop) {
      if (clips.size() > 1) clips.pop_back();
      continue;
    }
    if (cmd.kind == DrawKind::Text) {
      ++local.text_cmds;
      auto decoded = framework::decode_utf8(cmd.text);
      if (!decoded.ok() || !(cmd.font_size > 0)) continue;
      float upem = static_cast<float>(std::max(1, primary.units_per_em()));
      float asc_px = primary.ascender_units() / upem * cmd.font_size;
      float desc_px = -primary.descender_units() / upem * cmd.font_size;
      float baseline = cmd.rect.y +
                       std::max(0.0f, (cmd.rect.h - (asc_px + desc_px)) *
                                          0.5f) +
                       asc_px;
      float pen = cmd.rect.x;
      std::uint16_t prev_gid = 0;
      const font::Font* prev_font = nullptr;
      for (std::uint32_t cp : decoded.value()) {
        const font::Font* f = &primary;
        int slot = 0;
        std::uint16_t gid = primary.glyph_id(cp);
        if (gid == 0 && cp != 0 && fallback &&
            fallback->glyph_id(cp) != 0) {
          f = fallback;
          slot = 1;
          gid = fallback->glyph_id(cp);
        }
        if (gid == 0 && cp != 0) ++local.glyphs_missing;
        if (prev_font == f && prev_gid != 0)
          pen += f->kerning_units(prev_gid, gid) * cmd.font_size /
                 static_cast<float>(std::max(1, f->units_per_em()));
        const font::GlyphBitmap& bmp = glyph(*f, slot, gid, cmd.font_size);
        if (bmp.empty()) {
          ++local.glyphs_empty;
        } else {
          ++local.glyphs_drawn;
          int ox = static_cast<int>(std::lround(pen)) + bmp.bearing_x;
          int oy = static_cast<int>(std::lround(baseline)) - bmp.bearing_y;
          for (int row = 0; row < bmp.height; ++row)
            for (int col = 0; col < bmp.width; ++col) {
              std::uint8_t cov =
                  bmp.coverage[static_cast<std::size_t>(row) * bmp.width +
                               col];
              if (cov == 0 || !in_clip(ox + col, oy + row)) continue;
              blend(ox + col, oy + row, cmd.color, cov / 255.0f);
              ++local.ink_pixels;
            }
        }
        pen += bmp.advance_px;
        prev_gid = gid;
        prev_font = f;
      }
      continue;
    }
    // Rect / RoundedRect / Image: same semantics as the bar
    // rasterizer (image = checker placeholder, not a real texture).
    UiRect r = cmd.rect;
    int x0 = static_cast<int>(std::floor(r.x));
    int y0 = static_cast<int>(std::floor(r.y));
    int x1 = static_cast<int>(std::ceil(r.x + r.w));
    int y1 = static_cast<int>(std::ceil(r.y + r.h));
    float radius = cmd.kind == DrawKind::RoundedRect ? cmd.corner_radius : 0;
    for (int y = y0; y < y1; ++y) {
      for (int x = x0; x < x1; ++x) {
        if (!in_clip(x, y)) continue;
        float px = x + 0.5f, py = y + 0.5f;
        if (px < r.x || py < r.y || px >= r.x + r.w || py >= r.y + r.h)
          continue;
        if (radius > 0) {
          float cx = clampf(px, r.x + radius, r.x + r.w - radius);
          float cy = clampf(py, r.y + radius, r.y + r.h - radius);
          float dx = px - cx, dy = py - cy;
          if (dx * dx + dy * dy > radius * radius) continue;
        }
        if (cmd.border_width > 0) {
          float bw = cmd.border_width;
          bool inner = px >= r.x + bw && py >= r.y + bw &&
                       px < r.x + r.w - bw && py < r.y + r.h - bw;
          if (inner) continue;
        }
        UiColor c = cmd.color;
        if (cmd.kind == DrawKind::Image) {
          bool dark = ((x / 16) + (y / 16)) % 2 == 0;
          c = dark ? UiColor{0.16f, 0.22f, 0.3f, 1}
                   : UiColor{0.24f, 0.34f, 0.44f, 1};
        }
        blend(x, y, c, 1.0f);
      }
    }
  }
  if (stats) *stats = local;
}

// Solid-background convenience wrapper.
inline RgbImage rasterize_draw_list_glyphs(
    const std::vector<DrawCmd>& cmds, int w, int h, UiColor background,
    const font::Font& primary, const font::Font* fallback = nullptr,
    GlyphConsumeStats* stats = nullptr) {
  RgbImage img;
  img.width = w;
  img.height = h;
  img.rgb.assign(static_cast<std::size_t>(std::max(0, w)) *
                     std::max(0, h) * 3,
                 0);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      std::size_t i = (static_cast<std::size_t>(y) * w + x) * 3;
      img.rgb[i] = static_cast<std::uint8_t>(clampf(background.r, 0, 1) * 255);
      img.rgb[i + 1] =
          static_cast<std::uint8_t>(clampf(background.g, 0, 1) * 255);
      img.rgb[i + 2] =
          static_cast<std::uint8_t>(clampf(background.b, 0, 1) * 255);
    }
  rasterize_draw_list_glyphs_into(cmds, img, primary, fallback, stats);
  return img;
}

// ------------------------------------------------------- Chinese HUD
// Integration example (NOT formal game UI): title top-left, day +
// clock top-right (owner HUD standard: days and hh:mm only),
// settings panel with sliders right, stamina bottom-left, 9-slot
// hotbar with Chinese item names bottom-center, subtitle bar above
// it honoring a11y scale/background, key hint bottom-right. All
// geometry comes from layout_tree with the caller's measurer;
// sizes below assume a ~960x540 viewport and single-line texts.
inline Node build_chinese_hud_example(
    float viewport_w, float viewport_h,
    const l10n::AccessibilitySettings& a11y, Edges safe_insets = {}) {
  auto text_node = [](const char* id, const std::string& text, float fs,
                      float width, UiColor color,
                      TextAlignX align = TextAlignX::Left) {
    Node n;
    n.id = id;
    n.kind = NodeKind::Text;
    n.text = text;
    n.font_size = fs;
    n.style.width = width;
    n.text_color = color;
    n.text_align = align;
    n.a11y_label = text;
    return n;
  };
  const UiColor kWhite{0.96f, 0.97f, 0.98f, 1};
  const UiColor kMuted{0.78f, 0.82f, 0.86f, 1};
  const UiColor kPanel{0.05f, 0.07f, 0.09f, 0.72f};

  Node root;
  root.id = "hud_zh_root";
  root.kind = NodeKind::Box;
  root.style.width = viewport_w;
  root.style.height = viewport_h;

  // Title block, top-left.
  Node title;
  title.id = "title_block";
  title.kind = NodeKind::FlexColumn;
  title.use_anchor = true;
  title.anchor = AnchorPoint::TopLeft;
  title.anchor_offset_x = 24;
  title.anchor_offset_y = 18;
  title.safe_insets = safe_insets;
  title.gap = 4;
  title.style.width = 430;
  title.children.push_back(text_node("title", "无忧无虑的自然生活", 30, 430,
                                     kWhite));
  title.children.push_back(text_node(
      "title_sub", "Shuttleforge HUD 示例 · 非正式 UI", 14, 430, kMuted));
  root.children.push_back(title);

  // Day + clock, top-right.
  Node day = text_node("day_clock", "第 3 天  18:42", 20, 210, kWhite,
                       TextAlignX::Right);
  day.use_anchor = true;
  day.anchor = AnchorPoint::TopRight;
  day.anchor_offset_x = -24;
  day.anchor_offset_y = 18;
  day.safe_insets = safe_insets;
  day.style.padding = Edges::xy(12, 7);
  day.style.background = kPanel;
  day.style.corner_radius = 8;
  root.children.push_back(day);

  // Settings panel, middle-right: labels + real Slider nodes.
  Node panel;
  panel.id = "settings_panel";
  panel.kind = NodeKind::FlexColumn;
  panel.use_anchor = true;
  panel.anchor = AnchorPoint::MiddleRight;
  panel.anchor_offset_x = -24;
  panel.anchor_offset_y = -30;
  panel.safe_insets = safe_insets;
  panel.gap = 8;
  panel.style.width = 240;
  panel.style.padding = Edges::all(14);
  panel.style.background = kPanel;
  panel.style.corner_radius = 10;
  panel.style.border = 1;
  panel.style.border_color = {0.4f, 0.45f, 0.52f, 0.9f};
  panel.children.push_back(
      text_node("settings_title", "设置 Settings", 16, 212, kWhite));
  auto slider_row = [&](const char* label_id, const std::string& label,
                        const char* slider_id, float value) {
    panel.children.push_back(text_node(label_id, label, 14, 212, kMuted));
    Node s;
    s.id = slider_id;
    s.kind = NodeKind::Slider;
    s.style.width = 212;
    s.style.height = 22;
    s.slider.min_value = 0;
    s.slider.max_value = 1;
    s.slider.step = 0.05f;
    s.slider.set_value(value);
    s.a11y_label = label;
    panel.children.push_back(s);
  };
  slider_row("audio-lab (separate, not included)el", "音乐音量 Music 70%", "music_slider", 0.70f);
  slider_row("wind_label", "风声音量 Wind 40%", "wind_slider", 0.40f);
  Node toggle_row;
  toggle_row.id = "subtitle_toggle_row";
  toggle_row.kind = NodeKind::FlexRow;
  toggle_row.gap = 10;
  toggle_row.align = AlignCross::Center;
  toggle_row.children.push_back(
      text_node("subtitle_toggle_label", "显示字幕", 14, 120, kMuted));
  Node toggle;
  toggle.id = "subtitle_toggle";
  toggle.kind = NodeKind::Toggle;
  toggle.style.width = 52;
  toggle.style.height = 28;
  toggle.toggle.on = a11y.subtitles;
  toggle.a11y_label = "显示字幕";
  toggle_row.children.push_back(toggle);
  panel.children.push_back(toggle_row);
  root.children.push_back(panel);

  // Stamina, bottom-left: label over bar.
  Node stamina;
  stamina.id = "stamina_block";
  stamina.kind = NodeKind::FlexColumn;
  stamina.use_anchor = true;
  stamina.anchor = AnchorPoint::BottomLeft;
  stamina.anchor_offset_x = 24;
  stamina.anchor_offset_y = -20;
  stamina.safe_insets = safe_insets;
  stamina.gap = 6;
  stamina.style.width = 200;
  stamina.children.push_back(
      text_node("stamina_label", "体力 Stamina 65/100", 15, 200, kWhite));
  Node bar;
  bar.id = "stamina_bg";
  bar.kind = NodeKind::Box;
  bar.style.width = 200;
  bar.style.height = 16;
  bar.style.background = {0.05f, 0.06f, 0.07f, 0.8f};
  bar.style.corner_radius = 4;
  Node fill;
  fill.id = "stamina_fill";
  fill.kind = NodeKind::Box;
  fill.style.width = 200 * 0.65f;
  fill.style.height = 16;
  fill.style.background = {0.35f, 0.8f, 0.45f, 1};
  fill.style.corner_radius = 4;
  bar.children.push_back(fill);
  stamina.children.push_back(bar);
  root.children.push_back(stamina);

  // Hotbar, bottom-center: 9 slots, number + Chinese item name.
  static const char* kItems[9] = {"斧头", "钓竿", "水壶", "面包", "帐篷",
                                  "绳索", "火柴", "地图", "猎刀"};
  Node hotbar;
  hotbar.id = "hotbar_zh";
  hotbar.kind = NodeKind::FlexRow;
  hotbar.use_anchor = true;
  hotbar.anchor = AnchorPoint::BottomCenter;
  hotbar.anchor_offset_y = -18;
  hotbar.safe_insets = safe_insets;
  hotbar.gap = 6;
  hotbar.align = AlignCross::Center;
  const int kSelected = 1;  // 钓竿
  for (int i = 0; i < 9; ++i) {
    Node slot;
    slot.id = "slot_zh_" + std::to_string(i);
    slot.kind = NodeKind::Box;
    slot.style.width = 50;
    slot.style.height = 58;
    slot.style.background = {0.08f, 0.09f, 0.11f, 0.82f};
    slot.style.corner_radius = 6;
    slot.style.border = i == kSelected ? 3.0f : 1.0f;
    slot.style.border_color = i == kSelected
                                  ? UiColor{0.95f, 0.85f, 0.4f, 1}
                                  : UiColor{0.45f, 0.48f, 0.52f, 1};
    slot.a11y_label = std::string("快捷栏 ") + kItems[i];
    Node num = text_node(("slot_num_" + std::to_string(i)).c_str(),
                         std::to_string(i + 1), 11, 20, kMuted);
    num.use_anchor = true;
    num.anchor = AnchorPoint::TopLeft;
    num.anchor_offset_x = 5;
    num.anchor_offset_y = 3;
    slot.children.push_back(num);
    Node name = text_node(("slot_name_" + std::to_string(i)).c_str(),
                          kItems[i], 13, 46, kWhite, TextAlignX::Center);
    name.use_anchor = true;
    name.anchor = AnchorPoint::BottomCenter;
    name.anchor_offset_y = -5;
    slot.children.push_back(name);
    hotbar.children.push_back(slot);
  }
  root.children.push_back(hotbar);

  // Subtitle bar above the hotbar (a11y scale + background).
  if (a11y.subtitles) {
    Node sub = text_node("subtitle_zh",
                         "前方有河，慢点走。The river is calm tonight.",
                         19 * a11y.subtitle_scale,
                         std::min(540.0f, viewport_w * 0.8f), kWhite,
                         TextAlignX::Center);
    sub.use_anchor = true;
    sub.anchor = AnchorPoint::BottomCenter;
    sub.anchor_offset_y = -92;
    sub.safe_insets = safe_insets;
    sub.style.padding = Edges::xy(16, 8);
    sub.style.background = {0, 0, 0, a11y.subtitle_bg_opacity};
    sub.style.corner_radius = 6;
    root.children.push_back(sub);
  }

  // Key hint, bottom-right.
  Node hint = text_node("key_hint", "ESC 菜单 · Tab 背包", 13, 190, kMuted,
                        TextAlignX::Right);
  hint.use_anchor = true;
  hint.anchor = AnchorPoint::BottomRight;
  hint.anchor_offset_x = -24;
  hint.anchor_offset_y = -20;
  hint.safe_insets = safe_insets;
  root.children.push_back(hint);

  return root;
}

// ------------------------------------------------------- main menu
// Integration example (NOT formal menu art, NOT a finished game
// menu): fullscreen-menu composition data layer meant to be drawn
// over a software-rendered scene background by the caller. The
// "menu stage does not load the world" rule is game-side
// semantics; this builder only lays out title / announcement card
// / click-to-start hint / loading progress / version line with
// real layout + real font advances, sized for ~1280x720.
// Announcement card is a translucent rect ("frosted" look is
// approximated by alpha only; no backdrop blur exists here).
// Click hint alpha is the static mid-breath value; animation is
// caller-side and not verified here.
inline Node build_main_menu_example(float viewport_w, float viewport_h,
                                    float progress01 = 0.62f,
                                    const std::string& version_line =
                                        "v0.6.0 示例 · Shuttleforge Engine",
                                    Edges safe_insets = {}) {
  auto text_node = [](const char* id, const std::string& text, float fs,
                      float width, UiColor color,
                      TextAlignX align = TextAlignX::Left) {
    Node n;
    n.id = id;
    n.kind = NodeKind::Text;
    n.text = text;
    n.font_size = fs;
    n.style.width = width;
    n.text_color = color;
    n.text_align = align;
    n.a11y_label = text;
    return n;
  };
  const UiColor kWhite{0.97f, 0.98f, 0.99f, 1};
  const UiColor kMuted{0.82f, 0.86f, 0.90f, 1};
  const UiColor kCard{0.05f, 0.07f, 0.10f, 0.62f};
  const float progress = clampf(progress01, 0.0f, 1.0f);

  Node root;
  root.id = "main_menu_root";
  root.kind = NodeKind::Box;
  root.style.width = viewport_w;
  root.style.height = viewport_h;

  // Big title, top-left.
  Node title;
  title.id = "menu_title_block";
  title.kind = NodeKind::FlexColumn;
  title.use_anchor = true;
  title.anchor = AnchorPoint::TopLeft;
  title.anchor_offset_x = 64;
  title.anchor_offset_y = 56;
  title.safe_insets = safe_insets;
  title.gap = 8;
  title.style.width = 660;
  title.children.push_back(
      text_node("menu_title", "无忧无虑的自然生活", 54, 660, kWhite));
  title.children.push_back(text_node("menu_title_en",
                                     "A CAREFREE, NATURAL LIFE", 20, 660,
                                     kMuted));
  title.children.push_back(text_node(
      "menu_title_note", "Shuttleforge 主菜单合成示例 · 非正式菜单美术",
      15, 660, kMuted));
  root.children.push_back(title);

  // Announcement card, middle-right, body wraps for real.
  Node card;
  card.id = "menu_announce_card";
  card.kind = NodeKind::FlexColumn;
  card.use_anchor = true;
  card.anchor = AnchorPoint::MiddleRight;
  card.anchor_offset_x = -56;
  card.anchor_offset_y = -36;
  card.safe_insets = safe_insets;
  card.gap = 10;
  card.style.width = 340;
  card.style.padding = Edges::all(20);
  card.style.background = kCard;
  card.style.corner_radius = 14;
  card.style.border = 1;
  card.style.border_color = {0.55f, 0.62f, 0.70f, 0.55f};
  card.children.push_back(
      text_node("menu_announce_title", "公告", 20, 300, kWhite));
  card.children.push_back(text_node(
      "menu_announce_body",
      "欢迎来到盐碱滩边的慢生活。\n\n"
      "本画面由引擎软件渲染背景、UI 真布局与中文字形光栅合成；"
      "菜单阶段不加载世界，点击后才进入。\n\n"
      "公告内容为示例文本，正式内容以后续发布为准。",
      16, 300, kMuted));
  card.children.push_back(text_node("menu_announce_foot",
                                    "— 示例公告 · 非正式内容", 13, 300,
                                    kMuted));
  root.children.push_back(card);

  // Click-to-start hint, bottom-center, mid-breath alpha.
  Node hint;
  hint.id = "menu_click_hint";
  hint.kind = NodeKind::FlexColumn;
  hint.use_anchor = true;
  hint.anchor = AnchorPoint::BottomCenter;
  hint.anchor_offset_y = -112;
  hint.safe_insets = safe_insets;
  hint.gap = 2;
  hint.style.width = 400;
  hint.children.push_back(text_node(
      "menu_click_text", "点击进入游戏", 26, 400,
      UiColor{0.97f, 0.98f, 0.99f, 0.78f}, TextAlignX::Center));
  hint.children.push_back(text_node(
      "menu_click_en", "CLICK TO START", 13, 400,
      UiColor{0.82f, 0.86f, 0.90f, 0.70f}, TextAlignX::Center));
  root.children.push_back(hint);

  // Version / engine line, bottom-right above the progress bar.
  Node version = text_node("menu_version", version_line, 13, 340, kMuted,
                           TextAlignX::Right);
  version.use_anchor = true;
  version.anchor = AnchorPoint::BottomRight;
  version.anchor_offset_x = -64;
  version.anchor_offset_y = -80;
  version.safe_insets = safe_insets;
  root.children.push_back(version);

  // Full-width loading progress at the very bottom.
  const float bar_w = std::max(200.0f, viewport_w - 128.0f);
  Node loading;
  loading.id = "menu_loading";
  loading.kind = NodeKind::FlexColumn;
  loading.use_anchor = true;
  loading.anchor = AnchorPoint::BottomCenter;
  loading.anchor_offset_y = -30;
  loading.safe_insets = safe_insets;
  loading.gap = 8;
  loading.style.width = bar_w;
  Node label_row;
  label_row.id = "menu_loading_labels";
  label_row.kind = NodeKind::FlexRow;
  label_row.justify = Justify::SpaceBetween;
  label_row.style.width = bar_w;
  label_row.children.push_back(text_node(
      "menu_loading_text", "正在准备世界…（示例进度）", 14, 420, kMuted));
  char pct[16];
  std::snprintf(pct, sizeof(pct), "%d%%",
                static_cast<int>(std::lround(progress * 100.0f)));
  label_row.children.push_back(
      text_node("menu_loading_pct", pct, 14, 120, kWhite,
                TextAlignX::Right));
  loading.children.push_back(label_row);
  Node bar;
  bar.id = "menu_loading_bar";
  bar.kind = NodeKind::Box;
  bar.style.width = bar_w;
  bar.style.height = 8;
  bar.style.background = {0.04f, 0.05f, 0.07f, 0.75f};
  bar.style.corner_radius = 4;
  Node fill;
  fill.id = "menu_loading_fill";
  fill.kind = NodeKind::Box;
  fill.style.width = bar_w * progress;
  fill.style.height = 8;
  fill.style.background = {0.96f, 0.88f, 0.62f, 1};
  fill.style.corner_radius = 4;
  bar.children.push_back(fill);
  loading.children.push_back(bar);
  root.children.push_back(loading);

  return root;
}

// Menu scrim data layer: darken a background image toward the
// edges (vignette) and toward top/bottom (gradient) so overlaid
// text stays readable. Pure per-pixel multiply, deterministic;
// strengths are fractions of full black at the extremes.
inline void apply_menu_scrim(RgbImage& img, float vignette = 0.42f,
                             float top_gradient = 0.30f,
                             float bottom_gradient = 0.42f) {
  const int w = img.width, h = img.height;
  if (w <= 0 || h <= 0 ||
      img.rgb.size() != static_cast<std::size_t>(w) * h * 3)
    return;
  auto smooth = [](float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
  };
  const float aspect = static_cast<float>(w) / static_cast<float>(h);
  for (int y = 0; y < h; ++y) {
    const float v = (y + 0.5f) / static_cast<float>(h);
    const float grad = top_gradient * smooth(0.42f, 0.0f, v) +
                       bottom_gradient * smooth(0.58f, 1.0f, v);
    for (int x = 0; x < w; ++x) {
      const float u = (x + 0.5f) / static_cast<float>(w);
      const float dx = (u - 0.5f) * aspect;
      const float dy = v - 0.5f;
      const float dist = std::sqrt(dx * dx + dy * dy);
      const float vig = vignette * smooth(0.45f, 1.05f, dist);
      const float factor =
          clampf(1.0f - vig - grad * (1.0f - vig), 0.0f, 1.0f);
      std::size_t i = (static_cast<std::size_t>(y) * w + x) * 3;
      img.rgb[i] = static_cast<std::uint8_t>(img.rgb[i] * factor);
      img.rgb[i + 1] = static_cast<std::uint8_t>(img.rgb[i + 1] * factor);
      img.rgb[i + 2] = static_cast<std::uint8_t>(img.rgb[i + 2] * factor);
    }
  }
}

}  // namespace wf::ui
