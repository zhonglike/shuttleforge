#pragma once

#include <cstdint>
#include <vector>

namespace wf::runtime {

// Built-in 5x7 bitmap font for the game runtime UI (no editor or
// third-party font dependency in Shipping builds). Covers printable
// ASCII 32..126. Glyphs live in a 16x6 atlas of 6x8 texel cells;
// text is drawn with nearest filtering at integer-friendly scales.
inline constexpr std::uint32_t kFontCellWidth = 6;
inline constexpr std::uint32_t kFontCellHeight = 8;
inline constexpr std::uint32_t kFontAtlasColumns = 16;
inline constexpr std::uint32_t kFontAtlasRows = 6;
inline constexpr std::uint32_t kFontAtlasWidth = kFontCellWidth * kFontAtlasColumns;
inline constexpr std::uint32_t kFontAtlasHeight = kFontCellHeight * kFontAtlasRows;

struct FontAtlas {
  std::vector<std::uint8_t> rgba;  // white glyphs on transparent
  std::uint32_t width = kFontAtlasWidth;
  std::uint32_t height = kFontAtlasHeight;
};

FontAtlas build_font_atlas();

struct GlyphUv {
  float u0 = 0.0f;
  float v0 = 0.0f;
  float u1 = 0.0f;
  float v1 = 0.0f;
};

// UV rect of the glyph cell for `c` (non-printable maps to '?').
GlyphUv glyph_uv(char c);

}  // namespace wf::runtime
