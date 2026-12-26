#pragma once

// Shuttleforge editor, 103rd cut B group
// (2026-12-27): CJK cmap really read + glyph
// rasterisation pipeline + ImGui atlas merge
// data layer. Cut 102 probed a system font by
// stat only and packed authored coverage. This
// cut opens the system font READ-ONLY, in place,
// and really parses it:
//
//   1. sfnt / TTC directory + cmap. TTC faces are
//      enumerated and the Simplified-Chinese face
//      is selected when its name table says so
//      (otherwise face 0, and the choice is
//      recorded, never silently assumed). cmap
//      format 12 is preferred, format 4 accepted;
//      codepoint -> glyph id is a real table read.
//      Coverage ranges are DERIVED from the real
//      cmap (nonzero glyph runs, surrogates and
//      U+0000 excluded) and fed to the cut-102
//      packer intersected with the requested set
//      (a full CJK cmap merges to more ranges
//      than the 102 packer's range cap; the
//      intersection is exact for the request and
//      the full range count is reported, not
//      hidden). Malformed / truncated input is a
//      named refusal, never a crash: every read
//      is bounds-checked. The font is never
//      copied, bundled, redistributed or written
//      into the repo; only absolute system paths
//      are opened (personal directories refused).
//      Table checksums are NOT verified.
//
//   2. Glyph rasterisation. TrueType `glyf`
//      outlines are really parsed: simple and
//      composite glyphs (xy offsets, scale,
//      xy-scale, 2x2; point-matching refused by
//      name), quadratic Bezier contours flattened
//      adaptively, then scanline coverage by
//      4x4 supersampling with nonzero winding
//      into an alpha bitmap. Honest limit: the
//      system Noto Sans CJK is CFF-flavoured
//      OpenType (no glyf table), so CJK glyph
//      rasterisation from THAT face is refused by
//      name -- the pipeline is verified on the
//      system DejaVu Sans glyf outlines instead,
//      and CFF charstring interpretation is the
//      named remaining gap. No CJK pixel is
//      claimed from a Latin glyph.
//
//   3. ImGui atlas merge plan (data layer only).
//      Cut-102 placements become custom-rect /
//      UV entries (with real glyph ids and hmtx
//      advances when a parsed font is supplied),
//      independently validated (UV recomputation,
//      bounds, uniqueness, sequential rect
//      indices). No ImFontAtlas is touched, no
//      texture is uploaded, no window is opened:
//      real_window / gpu_upload NOT_VERIFIED.
//
// Header-only, no ImGui or platform headers.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_cjk102.h"

namespace wf::editor::cjk103 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kImGuiAtlasTouched = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontRedistributed = false;
// True only for glyf outlines (verified on system
// DejaVu); CFF CJK outlines are refused by name.
inline constexpr bool kGlyfRasterPipeline = true;
inline constexpr bool kCffRasterPipeline = false;

inline constexpr std::size_t kMaxFontBytes = 64u << 20;
inline constexpr std::size_t kMaxTtcFaces = 64;
inline constexpr std::size_t kMaxTables = 256;
inline constexpr std::size_t kMaxCmapGroups = 200000;
inline constexpr int kSupersample = 4;
inline constexpr int kMaxBitmapDim = 512;
inline constexpr float kMinPixelSize = 6.0f;
inline constexpr float kMaxPixelSize = 256.0f;

namespace detail {

struct Reader {
  const std::vector<std::uint8_t>* data = nullptr;
  bool ok(std::size_t off, std::size_t len) const {
    return data != nullptr && off <= data->size() &&
           len <= data->size() - off;
  }
  std::uint16_t u16(std::size_t off) const {
    return static_cast<std::uint16_t>(
        ((*data)[off] << 8) | (*data)[off + 1]);
  }
  std::int16_t i16(std::size_t off) const {
    return static_cast<std::int16_t>(u16(off));
  }
  std::uint32_t u32(std::size_t off) const {
    return (static_cast<std::uint32_t>((*data)[off]) << 24) |
           (static_cast<std::uint32_t>((*data)[off + 1]) << 16) |
           (static_cast<std::uint32_t>((*data)[off + 2]) << 8) |
           static_cast<std::uint32_t>((*data)[off + 3]);
  }
  std::string tag(std::size_t off) const {
    return std::string(
        reinterpret_cast<const char*>(data->data() + off), 4);
  }
};

inline std::string err(const char* name,
                       const std::string& detail_text) {
  return std::string("Cjk103") + name + ":" + detail_text;
}

struct TableDir {
  std::string tag;
  std::uint32_t offset = 0;
  std::uint32_t length = 0;
};

inline const TableDir* find_table(
    const std::vector<TableDir>& tables, const char* tag) {
  for (const TableDir& t : tables)
    if (t.tag == tag) return &t;
  return nullptr;
}

// Parse one sfnt directory at `base`. Returns ""
// or a named refusal.
inline std::string parse_directory(
    const Reader& r, std::size_t base, std::string* sfnt_tag,
    std::vector<TableDir>* tables) {
  if (!r.ok(base, 12))
    return err("Truncated", "sfnt_header_at=" +
                                std::to_string(base));
  const std::uint32_t version = r.u32(base);
  if (version == 0x00010000u)
    *sfnt_tag = "TrueType";
  else if (r.tag(base) == "OTTO")
    *sfnt_tag = "OTTO";
  else if (r.tag(base) == "true")
    *sfnt_tag = "true";
  else
    return err("BadSfntVersion",
               "tag=" + r.tag(base) + ":at=" +
                   std::to_string(base));
  const std::uint16_t count = r.u16(base + 4);
  if (count == 0 || count > kMaxTables)
    return err("TableCountInvalid",
               "count=" + std::to_string(count));
  if (!r.ok(base + 12, static_cast<std::size_t>(count) * 16))
    return err("Truncated", "table_directory");
  tables->clear();
  for (std::uint16_t i = 0; i < count; ++i) {
    const std::size_t rec = base + 12 + i * 16;
    TableDir t;
    t.tag = r.tag(rec);
    t.offset = r.u32(rec + 8);
    t.length = r.u32(rec + 12);
    if (!r.ok(t.offset, t.length))
      return err("TableOutOfBounds",
                 "tag=" + t.tag + ":offset=" +
                     std::to_string(t.offset) + ":length=" +
                     std::to_string(t.length) + ":file=" +
                     std::to_string(r.data->size()));
    if (find_table(*tables, t.tag.c_str()) != nullptr)
      return err("DuplicateTable", "tag=" + t.tag);
    tables->push_back(t);
  }
  return "";
}

// Best-effort family name from the `name` table.
// Malformed records are skipped, never fatal:
// the name only guides TTC face selection.
inline std::string read_family_name(
    const Reader& r, const std::vector<TableDir>& tables) {
  const TableDir* name = find_table(tables, "name");
  if (name == nullptr || name->length < 6) return "";
  const std::size_t base = name->offset;
  const std::uint16_t count = r.u16(base + 2);
  const std::uint16_t storage = r.u16(base + 4);
  if (!r.ok(base + 6, static_cast<std::size_t>(count) * 12))
    return "";
  std::string best;
  int best_score = -1;
  for (std::uint16_t i = 0; i < count; ++i) {
    const std::size_t rec = base + 6 + i * 12;
    const std::uint16_t platform = r.u16(rec);
    const std::uint16_t name_id = r.u16(rec + 6);
    const std::uint16_t len = r.u16(rec + 8);
    const std::uint16_t off = r.u16(rec + 10);
    if (name_id != 1 && name_id != 16) continue;
    const std::size_t at =
        base + storage + off;
    if (at < base || at + len > base + name->length ||
        !r.ok(at, len))
      continue;
    std::string text;
    if (platform == 3 || platform == 0) {
      if (len % 2 != 0) continue;
      for (std::uint16_t k = 0; k + 1 < len; k += 2) {
        const std::uint16_t ch = r.u16(at + k);
        text += ch < 0x80 ? static_cast<char>(ch) : '?';
      }
    } else if (platform == 1) {
      for (std::uint16_t k = 0; k < len; ++k) {
        const std::uint8_t ch = (*r.data)[at + k];
        text += ch < 0x80 ? static_cast<char>(ch) : '?';
      }
    } else {
      continue;
    }
    if (text.empty()) continue;
    int score = name_id == 16 ? 2 : 0;
    if (platform == 3) score += 1;
    if (score > best_score) {
      best_score = score;
      best = text;
    }
  }
  return best;
}

inline bool looks_simplified_chinese(const std::string& family) {
  return family.find(" SC") != std::string::npos ||
         family.find("Simplified") != std::string::npos ||
         family.find("PingFang SC") != std::string::npos ||
         family.find("YaHei") != std::string::npos ||
         family.find("SimSun") != std::string::npos ||
         family.find("SimHei") != std::string::npos;
}

}  // namespace detail

struct CmapGroup12 {
  std::uint32_t first = 0;
  std::uint32_t last = 0;
  std::uint32_t first_glyph = 0;
};

struct ParsedFont {
  std::string error;  // "" when parsed
  std::string path;   // label only; bytes held in memory
  bool is_ttc = false;
  std::size_t face_count = 0;
  std::size_t face_index = 0;
  std::vector<std::string> face_families;
  std::string family;
  std::string face_selection;  // how face_index was chosen
  std::string sfnt_tag;
  std::uint16_t units_per_em = 0;
  std::uint16_t num_glyphs = 0;
  int cmap_format = 0;  // 12 or 4
  std::uint16_t cmap_platform = 0;
  std::uint16_t cmap_encoding = 0;
  bool has_glyf = false;
  bool has_cff = false;
  bool checksums_verified = false;
  bool font_copied = false;
  bool font_redistributed = false;
  // Derived from the real cmap: nonzero-glyph runs.
  std::vector<cjk102::CodepointRange> coverage_ranges;
  std::uint64_t mapped_codepoints = 0;

  // In-memory bytes + table locations (never
  // written back to disk by this layer).
  std::vector<std::uint8_t> data;
  std::vector<detail::TableDir> tables;
  std::size_t cmap_subtable = 0;  // absolute offset
  std::uint32_t cmap_subtable_length = 0;
  std::vector<CmapGroup12> groups12;  // format 12 only

  bool ok() const { return error.empty(); }

  // Real cmap read. 0 = unmapped (.notdef).
  std::uint32_t glyph_id(std::uint32_t cp) const {
    if (!ok() || cp > cjk102::kMaxCodepoint) return 0;
    detail::Reader r{&data};
    if (cmap_format == 12) {
      std::size_t lo = 0, hi = groups12.size();
      while (lo < hi) {
        const std::size_t mid = (lo + hi) / 2;
        if (cp < groups12[mid].first)
          hi = mid;
        else if (cp > groups12[mid].last)
          lo = mid + 1;
        else
          return groups12[mid].first_glyph +
                 (cp - groups12[mid].first);
      }
      return 0;
    }
    if (cmap_format == 4 && cp <= 0xFFFF) {
      const std::size_t base = cmap_subtable;
      const std::uint16_t seg_count = r.u16(base + 6) / 2;
      const std::size_t end_codes = base + 14;
      const std::size_t start_codes =
          end_codes + 2 * seg_count + 2;
      const std::size_t id_deltas =
          start_codes + 2 * seg_count;
      const std::size_t id_range_offsets =
          id_deltas + 2 * seg_count;
      for (std::uint16_t i = 0; i < seg_count; ++i) {
        if (cp > r.u16(end_codes + 2 * i)) continue;
        if (cp < r.u16(start_codes + 2 * i)) return 0;
        const std::uint16_t range_offset =
            r.u16(id_range_offsets + 2 * i);
        if (range_offset == 0) {
          return static_cast<std::uint16_t>(
              cp + r.i16(id_deltas + 2 * i));
        }
        const std::size_t at = id_range_offsets + 2 * i +
                               range_offset +
                               2 * (cp - r.u16(start_codes +
                                               2 * i));
        if (!r.ok(at, 2) ||
            at + 2 > base + cmap_subtable_length)
          return 0;
        const std::uint16_t glyph = r.u16(at);
        if (glyph == 0) return 0;
        return static_cast<std::uint16_t>(
            glyph + r.i16(id_deltas + 2 * i));
      }
      return 0;
    }
    return 0;
  }

  // hmtx advance in font units; -1 when the font
  // carries no usable hmtx (named by caller).
  int advance_units(std::uint32_t glyph) const {
    if (!ok() || glyph >= num_glyphs) return -1;
    const detail::TableDir* hhea =
        detail::find_table(tables, "hhea");
    const detail::TableDir* hmtx =
        detail::find_table(tables, "hmtx");
    if (hhea == nullptr || hmtx == nullptr ||
        hhea->length < 36)
      return -1;
    detail::Reader r{&data};
    const std::uint16_t metrics = r.u16(hhea->offset + 34);
    if (metrics == 0) return -1;
    const std::uint32_t index =
        std::min<std::uint32_t>(glyph, metrics - 1);
    if (4ull * index + 2 > hmtx->length) return -1;
    return r.u16(hmtx->offset + 4 * index);
  }
};

namespace detail {

// Validate + load the chosen cmap subtable and
// derive coverage. Fills font fields; named
// refusal on any malformation.
inline std::string load_cmap(ParsedFont* font) {
  Reader r{&font->data};
  const TableDir* cmap = find_table(font->tables, "cmap");
  if (cmap == nullptr)
    return err("NoCmapTable", "family=" + font->family);
  if (cmap->length < 4)
    return err("Truncated", "cmap_header");
  const std::size_t base = cmap->offset;
  if (r.u16(base) != 0)
    return err("CmapVersionInvalid",
               "version=" + std::to_string(r.u16(base)));
  const std::uint16_t count = r.u16(base + 2);
  if (count == 0 || count > 64 ||
      4ull + 8ull * count > cmap->length)
    return err("CmapSubtableCountInvalid",
               "count=" + std::to_string(count));
  // Preference: (3,10)/12, (0,4)/12, (3,1)/4,
  // (0,3)/4, then any 12, then any 4.
  struct Cand {
    int score;
    std::uint16_t platform, encoding;
    std::uint32_t offset;
    int format;
  };
  std::vector<Cand> cands;
  for (std::uint16_t i = 0; i < count; ++i) {
    const std::size_t rec = base + 4 + 8 * i;
    Cand c;
    c.platform = r.u16(rec);
    c.encoding = r.u16(rec + 2);
    c.offset = r.u32(rec + 4);
    if (c.offset + 2 > cmap->length) continue;
    c.format = r.u16(base + c.offset);
    if (c.format != 12 && c.format != 4) continue;
    c.score = c.format == 12 ? 10 : 0;
    if (c.platform == 3 && c.encoding == 10) c.score += 4;
    if (c.platform == 0 && c.encoding == 4) c.score += 3;
    if (c.platform == 3 && c.encoding == 1) c.score += 2;
    if (c.platform == 0 && c.encoding == 3) c.score += 1;
    cands.push_back(c);
  }
  if (cands.empty())
    return err("NoSupportedCmap",
               "subtables=" + std::to_string(count) +
                   ":supported=format12,format4");
  std::sort(cands.begin(), cands.end(),
            [](const Cand& a, const Cand& b) {
              return a.score > b.score;
            });
  const Cand chosen = cands.front();
  font->cmap_format = chosen.format;
  font->cmap_platform = chosen.platform;
  font->cmap_encoding = chosen.encoding;
  font->cmap_subtable = base + chosen.offset;

  std::vector<cjk102::CodepointRange> ranges;
  const std::function<void(std::uint32_t, std::uint32_t)>
      add_run = [&ranges, &add_run](std::uint32_t first,
                                    std::uint32_t last) {
    // Exclude U+0000 and surrogates (the 102
    // packer refuses ranges containing them).
    if (first == 0) {
      if (last == 0) return;
      first = 1;
    }
    if (first <= cjk102::kSurrogateLast &&
        last >= cjk102::kSurrogateFirst) {
      if (first < cjk102::kSurrogateFirst)
        add_run(first, cjk102::kSurrogateFirst - 1);
      if (last > cjk102::kSurrogateLast)
        add_run(cjk102::kSurrogateLast + 1, last);
      return;
    }
    if (!ranges.empty() &&
        static_cast<std::uint64_t>(first) <=
            static_cast<std::uint64_t>(ranges.back().last) + 1) {
      ranges.back().last = std::max(ranges.back().last, last);
    } else {
      ranges.push_back({first, last});
    }
  };

  if (chosen.format == 12) {
    if (chosen.offset + 16 > cmap->length)
      return err("Truncated", "cmap12_header");
    const std::uint32_t length =
        r.u32(font->cmap_subtable + 4);
    const std::uint32_t groups =
        r.u32(font->cmap_subtable + 12);
    if (length < 16 || chosen.offset + length > cmap->length)
      return err("Cmap12LengthInvalid",
                 "length=" + std::to_string(length));
    if (groups > kMaxCmapGroups ||
        16ull + 12ull * groups > length)
      return err("Cmap12GroupCountInvalid",
                 "groups=" + std::to_string(groups));
    font->cmap_subtable_length = length;
    std::uint32_t prev_last = 0;
    bool have_prev = false;
    for (std::uint32_t i = 0; i < groups; ++i) {
      const std::size_t rec =
          font->cmap_subtable + 16 + 12ull * i;
      CmapGroup12 g;
      g.first = r.u32(rec);
      g.last = r.u32(rec + 4);
      g.first_glyph = r.u32(rec + 8);
      if (g.first > g.last ||
          g.last > cjk102::kMaxCodepoint)
        return err("Cmap12GroupRangeInvalid",
                   "group=" + std::to_string(i) + ":first=" +
                       cjk102::hex_cp(g.first) + ":last=" +
                       cjk102::hex_cp(g.last));
      if (have_prev && g.first <= prev_last)
        return err("Cmap12GroupsOverlapOrUnsorted",
                   "group=" + std::to_string(i));
      if (static_cast<std::uint64_t>(g.first_glyph) +
              (g.last - g.first) >=
          font->num_glyphs)
        return err("Cmap12GlyphOutOfRange",
                   "group=" + std::to_string(i) +
                       ":first_glyph=" +
                       std::to_string(g.first_glyph) +
                       ":num_glyphs=" +
                       std::to_string(font->num_glyphs));
      prev_last = g.last;
      have_prev = true;
      font->groups12.push_back(g);
      std::uint32_t first = g.first;
      std::uint64_t mapped = g.last - g.first + 1;
      if (g.first_glyph == 0) {  // first cp -> .notdef
        ++first;
        --mapped;
      }
      font->mapped_codepoints += mapped;
      if (first <= g.last) add_run(first, g.last);
    }
  } else {  // format 4
    if (chosen.offset + 14 > cmap->length)
      return err("Truncated", "cmap4_header");
    const std::uint16_t length =
        r.u16(font->cmap_subtable + 2);
    const std::uint16_t seg_count_x2 =
        r.u16(font->cmap_subtable + 6);
    if (length < 16 || chosen.offset + length > cmap->length)
      return err("Cmap4LengthInvalid",
                 "length=" + std::to_string(length));
    if (seg_count_x2 == 0 || seg_count_x2 % 2 != 0)
      return err("Cmap4SegCountInvalid",
                 "seg_count_x2=" +
                     std::to_string(seg_count_x2));
    const std::uint16_t seg_count = seg_count_x2 / 2;
    if (16ull + 8ull * seg_count > length)
      return err("Cmap4SegmentsTruncated",
                 "seg_count=" + std::to_string(seg_count));
    font->cmap_subtable_length = length;
    const std::size_t base4 = font->cmap_subtable;
    const std::size_t end_codes = base4 + 14;
    const std::size_t start_codes =
        end_codes + 2 * seg_count + 2;
    const std::size_t id_range_offsets =
        start_codes + 4 * seg_count;
    if (r.u16(end_codes + 2 * seg_count) != 0)
      return err("Cmap4ReservedPadNonzero", "pad_must_be_0");
    std::uint16_t prev_end = 0;
    for (std::uint16_t i = 0; i < seg_count; ++i) {
      const std::uint16_t end = r.u16(end_codes + 2 * i);
      const std::uint16_t start =
          r.u16(start_codes + 2 * i);
      if (start > end)
        return err("Cmap4SegmentRangeInvalid",
                   "segment=" + std::to_string(i));
      if (i > 0 && end <= prev_end)
        return err("Cmap4SegmentsUnsorted",
                   "segment=" + std::to_string(i));
      prev_end = end;
      const std::uint16_t range_offset =
          r.u16(id_range_offsets + 2 * i);
      if (range_offset != 0) {
        const std::size_t last_at =
            id_range_offsets + 2 * i + range_offset +
            2ull * (end - start);
        if (last_at + 2 > base4 + length)
          return err("Cmap4GlyphArrayOutOfBounds",
                     "segment=" + std::to_string(i));
      }
    }
    if (r.u16(end_codes + 2 * (seg_count - 1)) != 0xFFFF)
      return err("Cmap4MissingSentinel",
                 "last_end_code_must_be_0xFFFF");
    // Coverage by real per-codepoint lookup over
    // the segments (BMP only, bounded by 65536).
    font->mapped_codepoints = 0;
    for (std::uint16_t i = 0; i < seg_count; ++i) {
      const std::uint32_t start =
          r.u16(start_codes + 2 * i);
      const std::uint32_t end = r.u16(end_codes + 2 * i);
      std::uint32_t run_first = 0;
      bool in_run = false;
      for (std::uint32_t cp = start; cp <= end; ++cp) {
        const bool mapped =
            cp != 0xFFFF && font->glyph_id(cp) != 0;
        if (mapped) {
          ++font->mapped_codepoints;
          if (!in_run) {
            run_first = cp;
            in_run = true;
          }
        } else if (in_run) {
          add_run(run_first, cp - 1);
          in_run = false;
        }
      }
      if (in_run) add_run(run_first, end);
    }
  }
  font->coverage_ranges = ranges;
  return "";
}

}  // namespace detail

// Parse font bytes already in memory (tests craft
// malformed variants this way; real use goes
// through open_system_font_readonly). Selects the
// Simplified-Chinese TTC face when named, else
// face 0; the choice is recorded either way.
inline ParsedFont parse_font_bytes(
    std::vector<std::uint8_t> bytes, std::string label) {
  ParsedFont font;
  font.path = label;
  font.data = std::move(bytes);
  detail::Reader r{&font.data};
  if (font.data.size() > kMaxFontBytes) {
    font.error = detail::err(
        "FontTooLarge",
        "bytes=" + std::to_string(font.data.size()) +
            ":max=" + std::to_string(kMaxFontBytes));
    return font;
  }
  if (!r.ok(0, 12)) {
    font.error = detail::err(
        "Truncated",
        "bytes=" + std::to_string(font.data.size()));
    return font;
  }
  std::vector<std::size_t> face_offsets;
  if (r.tag(0) == "ttcf") {
    font.is_ttc = true;
    const std::uint32_t count = r.u32(8);
    if (count == 0 || count > kMaxTtcFaces ||
        !r.ok(12, 4ull * count)) {
      font.error = detail::err(
          "TtcFaceCountInvalid",
          "count=" + std::to_string(count));
      return font;
    }
    for (std::uint32_t i = 0; i < count; ++i)
      face_offsets.push_back(r.u32(12 + 4ull * i));
  } else {
    face_offsets.push_back(0);
  }
  font.face_count = face_offsets.size();

  // Enumerate faces (directory + family) before
  // choosing, so the SC choice is evidence-based.
  struct FaceInfo {
    std::string sfnt_tag;
    std::vector<detail::TableDir> tables;
    std::string family;
  };
  std::vector<FaceInfo> faces;
  for (std::size_t i = 0; i < face_offsets.size(); ++i) {
    FaceInfo info;
    std::string e = detail::parse_directory(
        r, face_offsets[i], &info.sfnt_tag, &info.tables);
    if (!e.empty()) {
      font.error = e + ":face=" + std::to_string(i);
      return font;
    }
    info.family = detail::read_family_name(r, info.tables);
    font.face_families.push_back(info.family);
    faces.push_back(std::move(info));
  }
  std::size_t chosen = 0;
  font.face_selection = "first_face";
  for (std::size_t i = 0; i < faces.size(); ++i) {
    if (detail::looks_simplified_chinese(faces[i].family)) {
      chosen = i;
      font.face_selection = "simplified_chinese_name_match";
      break;
    }
  }
  if (faces.size() == 1) font.face_selection = "only_face";
  font.face_index = chosen;
  font.family = faces[chosen].family;
  font.sfnt_tag = faces[chosen].sfnt_tag;
  font.tables = faces[chosen].tables;
  font.has_glyf =
      detail::find_table(font.tables, "glyf") != nullptr;
  font.has_cff =
      detail::find_table(font.tables, "CFF ") != nullptr;

  const detail::TableDir* head =
      detail::find_table(font.tables, "head");
  const detail::TableDir* maxp =
      detail::find_table(font.tables, "maxp");
  if (head == nullptr || head->length < 54) {
    font.error = detail::err("NoUsableHeadTable",
                             "family=" + font.family);
    return font;
  }
  if (maxp == nullptr || maxp->length < 6) {
    font.error = detail::err("NoUsableMaxpTable",
                             "family=" + font.family);
    return font;
  }
  font.units_per_em = r.u16(head->offset + 18);
  if (font.units_per_em < 16 || font.units_per_em > 16384) {
    font.error = detail::err(
        "UnitsPerEmInvalid",
        "units_per_em=" + std::to_string(font.units_per_em));
    return font;
  }
  font.num_glyphs = r.u16(maxp->offset + 4);
  if (font.num_glyphs == 0) {
    font.error = detail::err("NumGlyphsZero",
                             "family=" + font.family);
    return font;
  }
  font.error = detail::load_cmap(&font);
  return font;
}

// Open a system font read-only, in place. Only
// absolute system paths: relative paths and
// personal directories are refused by name, so
// this layer can never become a font-copying or
// personal-file-reading path. Bytes live in
// memory only; nothing is written anywhere.
inline ParsedFont open_system_font_readonly(
    const std::string& path) {
  ParsedFont font;
  font.path = path;
  const bool absolute =
      (!path.empty() && path[0] == '/') ||
      (path.size() >= 3 && path[1] == ':' &&
       (path[2] == '\\' || path[2] == '/'));
  if (!absolute) {
    font.error = detail::err("FontPathNotAbsolute",
                             "path=" + path);
    return font;
  }
  const auto contains = [&path](const char* needle) {
    return path.find(needle) != std::string::npos;
  };
  if (contains("/home/") || contains("/Users/") ||
      contains("\\Users\\") || contains("/root/")) {
    font.error = detail::err(
        "FontPathPersonalDirectoryRefused", "path=" + path);
    return font;
  }
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) {
    font.error =
        detail::err("FontOpenFailed", "path=" + path);
    return font;
  }
  const std::streamoff size = in.tellg();
  if (size <= 0 ||
      static_cast<std::uint64_t>(size) > kMaxFontBytes) {
    font.error = detail::err(
        "FontSizeInvalid",
        "path=" + path + ":bytes=" + std::to_string(size));
    return font;
  }
  std::vector<std::uint8_t> bytes(
      static_cast<std::size_t>(size));
  in.seekg(0);
  if (!in.read(reinterpret_cast<char*>(bytes.data()), size)) {
    font.error =
        detail::err("FontReadFailed", "path=" + path);
    return font;
  }
  return parse_font_bytes(std::move(bytes), path);
}

inline std::string describe_font(const ParsedFont& font) {
  if (!font.ok())
    return "Cjk103Font error=" + font.error +
           " font_copied=false font_redistributed=false";
  return "Cjk103Font family=" + font.family +
         " face=" + std::to_string(font.face_index) + "/" +
         std::to_string(font.face_count) +
         " selection=" + font.face_selection +
         " sfnt=" + font.sfnt_tag +
         " cmap_format=" + std::to_string(font.cmap_format) +
         " units_per_em=" +
         std::to_string(font.units_per_em) +
         " num_glyphs=" + std::to_string(font.num_glyphs) +
         " mapped_codepoints=" +
         std::to_string(font.mapped_codepoints) +
         " coverage_ranges=" +
         std::to_string(font.coverage_ranges.size()) +
         " glyf=" + (font.has_glyf ? "true" : "false") +
         " cff=" + (font.has_cff ? "true" : "false") +
         " checksums_verified=false"
         " font_copied=false font_redistributed=false"
         " real_window=NOT_VERIFIED";
}

// Coverage of the real cmap intersected with a
// requested set, as ranges the 102 packer accepts
// (its range cap is below a full CJK cmap's merged
// range count; the intersection is exact for the
// request). Unmapped requests stay unmapped and
// are named missing by the packer.
inline std::vector<cjk102::CodepointRange>
coverage_ranges_for_requests(
    const ParsedFont& font,
    const std::vector<std::uint32_t>& requested) {
  std::vector<std::uint32_t> sorted = requested;
  std::sort(sorted.begin(), sorted.end());
  sorted.erase(std::unique(sorted.begin(), sorted.end()),
               sorted.end());
  std::vector<cjk102::CodepointRange> out;
  for (std::uint32_t cp : sorted) {
    if (!cjk102::valid_codepoint(cp)) continue;
    if (font.glyph_id(cp) == 0) continue;
    if (!out.empty() && cp == out.back().last + 1)
      out.back().last = cp;
    else
      out.push_back({cp, cp});
  }
  return out;
}

// Pack with REAL cmap coverage (not authored).
inline cjk102::AtlasPlan pack_with_real_cmap(
    const ParsedFont& font,
    const std::vector<cjk102::GlyphRequest>& requests,
    const cjk102::AtlasParams& params) {
  std::vector<std::uint32_t> cps;
  cps.reserve(requests.size());
  for (const cjk102::GlyphRequest& req : requests)
    cps.push_back(req.codepoint);
  return cjk102::pack_atlas(
      requests, params,
      coverage_ranges_for_requests(font, cps));
}

// ---- 2. glyf outline rasterisation -----------------

struct PointD {
  double x = 0;
  double y = 0;
};

struct GlyphBitmap {
  std::string error;  // "" when rasterised (or empty)
  std::uint32_t codepoint = 0;
  std::uint32_t glyph_id = 0;
  float pixel_size = 0;
  int width = 0;
  int height = 0;
  int bitmap_left = 0;  // px, from glyph origin
  int bitmap_top = 0;   // px, above baseline
  double advance_px = 0;
  bool is_empty = false;  // e.g. space: no outline
  std::vector<std::uint8_t> alpha;  // width*height, row-major
  std::size_t ink_pixels = 0;       // alpha > 0
  std::uint64_t alpha_sum = 0;
  std::uint64_t checksum = 0;  // FNV-1a over alpha
  bool cjk_outline = false;    // set by caller context
  bool ok() const { return error.empty(); }
};

namespace detail {

struct RawPoint {
  double x, y;
  bool on_curve;
};
using Contour = std::vector<PointD>;  // flattened polygon

inline std::uint32_t glyph_offset(
    const Reader& r, const ParsedFont& font,
    std::uint32_t glyph, std::string* error) {
  const TableDir* loca = find_table(font.tables, "loca");
  const TableDir* glyf = find_table(font.tables, "glyf");
  const TableDir* head = find_table(font.tables, "head");
  if (loca == nullptr || glyf == nullptr ||
      head == nullptr || head->length < 54) {
    *error = err("NoGlyfTables", "loca/glyf/head_required");
    return 0;
  }
  const std::int16_t format = r.i16(head->offset + 50);
  std::uint32_t offset = 0;
  if (format == 0) {  // short: stored /2
    if (2ull * glyph + 2 > loca->length) {
      *error = err("LocaOutOfBounds",
                   "glyph=" + std::to_string(glyph));
      return 0;
    }
    offset = 2u * r.u16(loca->offset + 2ull * glyph);
  } else if (format == 1) {
    if (4ull * glyph + 4 > loca->length) {
      *error = err("LocaOutOfBounds",
                   "glyph=" + std::to_string(glyph));
      return 0;
    }
    offset = r.u32(loca->offset + 4ull * glyph);
  } else {
    *error = err("LocaFormatInvalid",
                 "format=" + std::to_string(format));
    return 0;
  }
  if (offset > glyf->length) {
    *error = err("GlyphOffsetOutOfBounds",
                 "glyph=" + std::to_string(glyph));
    return 0;
  }
  return glyf->offset + offset;
}

inline std::uint32_t glyph_length(
    const Reader& r, const ParsedFont& font,
    std::uint32_t glyph, std::string* error) {
  std::string e1, e2;
  const std::uint32_t begin =
      glyph_offset(r, font, glyph, &e1);
  if (!e1.empty()) {
    *error = e1;
    return 0;
  }
  if (glyph + 1 > font.num_glyphs) {
    *error = err("GlyphOutOfRange",
                 "glyph=" + std::to_string(glyph));
    return 0;
  }
  const std::uint32_t end =
      glyph_offset(r, font, glyph + 1, &e2);
  if (!e2.empty()) {
    *error = e2;
    return 0;
  }
  if (end < begin) {
    *error = err("LocaNotMonotonic",
                 "glyph=" + std::to_string(glyph));
    return 0;
  }
  return end - begin;
}

struct Transform {
  double xx = 1, xy = 0, yx = 0, yy = 1, dx = 0, dy = 0;
  PointD apply(PointD p) const {
    return {xx * p.x + xy * p.y + dx,
            yx * p.x + yy * p.y + dy};
  }
};
inline Transform compose(const Transform& outer,
                         const Transform& inner) {
  Transform t;
  t.xx = outer.xx * inner.xx + outer.xy * inner.yx;
  t.xy = outer.xx * inner.xy + outer.xy * inner.yy;
  t.yx = outer.yx * inner.xx + outer.yy * inner.yx;
  t.yy = outer.yx * inner.xy + outer.yy * inner.yy;
  const PointD d = outer.apply({inner.dx, inner.dy});
  t.dx = d.x;
  t.dy = d.y;
  return t;
}

// Flatten one raw contour (quadratic segments,
// implied on-curve midpoints) into a polygon.
inline void flatten_quad(PointD p0, PointD c, PointD p1,
                         double tol, int depth,
                         Contour* out) {
  const double mx = (p0.x + 2 * c.x + p1.x) / 4;
  const double my = (p0.y + 2 * c.y + p1.y) / 4;
  const double cx = (p0.x + p1.x) / 2;
  const double cy = (p0.y + p1.y) / 2;
  const double dist = std::hypot(mx - cx, my - cy);
  if (dist <= tol || depth >= 10 ||
      out->size() > 20000) {
    out->push_back(p1);
    return;
  }
  const PointD a{(p0.x + c.x) / 2, (p0.y + c.y) / 2};
  const PointD b{(c.x + p1.x) / 2, (c.y + p1.y) / 2};
  const PointD m{(a.x + b.x) / 2, (a.y + b.y) / 2};
  flatten_quad(p0, a, m, tol, depth + 1, out);
  flatten_quad(m, b, p1, tol, depth + 1, out);
}

inline Contour flatten_contour(
    const std::vector<RawPoint>& raw, double tol) {
  Contour out;
  if (raw.empty()) return out;
  // Choose a starting on-curve point.
  std::vector<RawPoint> pts = raw;
  PointD start;
  std::size_t first = 0;
  if (pts.front().on_curve) {
    start = {pts.front().x, pts.front().y};
    first = 1;
  } else if (pts.back().on_curve) {
    start = {pts.back().x, pts.back().y};
    pts.pop_back();
  } else {
    start = {(pts.front().x + pts.back().x) / 2,
             (pts.front().y + pts.back().y) / 2};
  }
  out.push_back(start);
  PointD current = start;
  std::size_t i = first;
  const std::size_t n = pts.size();
  std::size_t guard = 0;
  while (i < n && guard++ < 4 * n + 8) {
    const RawPoint& p = pts[i % n];
    if (p.on_curve) {
      out.push_back({p.x, p.y});
      current = {p.x, p.y};
      ++i;
    } else {
      const RawPoint& next = pts[(i + 1) % n];
      PointD end;
      if (next.on_curve) {
        end = {next.x, next.y};
        i += 2;
      } else {
        end = {(p.x + next.x) / 2, (p.y + next.y) / 2};
        i += 1;
      }
      flatten_quad(current, {p.x, p.y}, end, tol, 0, &out);
      current = end;
    }
    if (i >= n) break;
  }
  if (out.size() > 1 && out.back().x == out.front().x &&
      out.back().y == out.front().y)
    out.pop_back();
  return out;
}

// Collect flattened contours for a glyph, applying
// `transform`. Composite glyphs recurse (depth
// capped); point-matching composites are refused.
inline std::string collect_contours(
    const Reader& r, const ParsedFont& font,
    std::uint32_t glyph, const Transform& transform,
    double tol, int depth, std::vector<Contour>* out) {
  if (depth > 4)
    return err("CompositeDepthExceeded",
               "glyph=" + std::to_string(glyph));
  if (glyph >= font.num_glyphs)
    return err("GlyphOutOfRange",
               "glyph=" + std::to_string(glyph) +
                   ":num_glyphs=" +
                   std::to_string(font.num_glyphs));
  std::string e;
  const std::uint32_t length = glyph_length(r, font, glyph, &e);
  if (!e.empty()) return e;
  if (length == 0) return "";  // empty glyph (space)
  const std::uint32_t base = glyph_offset(r, font, glyph, &e);
  if (!e.empty()) return e;
  if (length < 10)
    return err("GlyphTruncated",
               "glyph=" + std::to_string(glyph));
  const std::int16_t contours = r.i16(base);
  if (contours >= 0) {
    if (contours > 256)
      return err("ContourCountInvalid",
                 "glyph=" + std::to_string(glyph));
    if (10ull + 2ull * contours + 2 > length)
      return err("GlyphTruncated",
                 "glyph=" + std::to_string(glyph) +
                     ":end_points");
    std::vector<std::uint16_t> end_pts(contours);
    for (std::int16_t i = 0; i < contours; ++i)
      end_pts[i] = r.u16(base + 10 + 2 * i);
    for (std::int16_t i = 1; i < contours; ++i)
      if (end_pts[i] <= end_pts[i - 1])
        return err("ContourEndPointsUnsorted",
                   "glyph=" + std::to_string(glyph));
    const std::size_t instr_at = base + 10 + 2 * contours;
    const std::uint16_t instr_len = r.u16(instr_at);
    std::size_t at = instr_at + 2 + instr_len;
    if (at > base + length)
      return err("GlyphTruncated",
                 "glyph=" + std::to_string(glyph) +
                     ":instructions");
    const std::size_t point_count =
        contours == 0 ? 0 : end_pts.back() + 1;
    if (point_count > 10000)
      return err("GlyphPointCountInvalid",
                 "glyph=" + std::to_string(glyph));
    std::vector<std::uint8_t> flags;
    flags.reserve(point_count);
    while (flags.size() < point_count) {
      if (at >= base + length)
        return err("GlyphTruncated",
                   "glyph=" + std::to_string(glyph) +
                       ":flags");
      const std::uint8_t flag = font.data[at++];
      flags.push_back(flag);
      if (flag & 0x08) {  // repeat
        if (at >= base + length)
          return err("GlyphTruncated",
                     "glyph=" + std::to_string(glyph) +
                         ":flag_repeat");
        const std::uint8_t repeat = font.data[at++];
        for (int k = 0; k < repeat; ++k)
          flags.push_back(flag);
      }
    }
    if (flags.size() != point_count)
      return err("GlyphFlagCountMismatch",
                 "glyph=" + std::to_string(glyph));
    std::vector<RawPoint> points(point_count);
    int x = 0;
    for (std::size_t i = 0; i < point_count; ++i) {
      const std::uint8_t flag = flags[i];
      if (flag & 0x02) {  // x-short
        if (at >= base + length)
          return err("GlyphTruncated", "x_coords");
        const int v = font.data[at++];
        x += (flag & 0x10) ? v : -v;
      } else if (!(flag & 0x10)) {  // int16 delta
        if (at + 2 > base + length)
          return err("GlyphTruncated", "x_coords");
        x += r.i16(at);
        at += 2;
      }
      points[i].x = x;
      points[i].on_curve = (flag & 0x01) != 0;
    }
    int y = 0;
    for (std::size_t i = 0; i < point_count; ++i) {
      const std::uint8_t flag = flags[i];
      if (flag & 0x04) {  // y-short
        if (at >= base + length)
          return err("GlyphTruncated", "y_coords");
        const int v = font.data[at++];
        y += (flag & 0x20) ? v : -v;
      } else if (!(flag & 0x20)) {
        if (at + 2 > base + length)
          return err("GlyphTruncated", "y_coords");
        y += r.i16(at);
        at += 2;
      }
      points[i].y = y;
    }
    std::size_t begin = 0;
    for (std::int16_t c = 0; c < contours; ++c) {
      std::vector<RawPoint> raw(
          points.begin() + static_cast<std::ptrdiff_t>(begin),
          points.begin() +
              static_cast<std::ptrdiff_t>(end_pts[c] + 1));
      Contour flat = flatten_contour(raw, tol);
      for (PointD& p : flat) p = transform.apply(p);
      if (flat.size() >= 3) out->push_back(std::move(flat));
      begin = end_pts[c] + 1;
    }
    return "";
  }
  // Composite glyph.
  std::size_t at = base + 10;
  int components = 0;
  while (true) {
    if (++components > 32 || at + 4 > base + length)
      return err("CompositeTruncated",
                 "glyph=" + std::to_string(glyph));
    const std::uint16_t flags = r.u16(at);
    const std::uint16_t component = r.u16(at + 2);
    at += 4;
    if (!(flags & 0x0002))
      return err("CompositePointMatchingUnsupported",
                 "glyph=" + std::to_string(glyph) +
                     ":component=" +
                     std::to_string(component));
    Transform inner;
    if (flags & 0x0001) {  // word args
      if (at + 4 > base + length)
        return err("CompositeTruncated", "args");
      inner.dx = r.i16(at);
      inner.dy = r.i16(at + 2);
      at += 4;
    } else {
      if (at + 2 > base + length)
        return err("CompositeTruncated", "args");
      inner.dx = static_cast<std::int8_t>(font.data[at]);
      inner.dy =
          static_cast<std::int8_t>(font.data[at + 1]);
      at += 2;
    }
    const auto f2dot14 = [&r](std::size_t pos) {
      return r.i16(pos) / 16384.0;
    };
    if (flags & 0x0008) {  // uniform scale
      if (at + 2 > base + length)
        return err("CompositeTruncated", "scale");
      inner.xx = inner.yy = f2dot14(at);
      at += 2;
    } else if (flags & 0x0040) {  // xy scale
      if (at + 4 > base + length)
        return err("CompositeTruncated", "xy_scale");
      inner.xx = f2dot14(at);
      inner.yy = f2dot14(at + 2);
      at += 4;
    } else if (flags & 0x0080) {  // 2x2
      if (at + 8 > base + length)
        return err("CompositeTruncated", "two_by_two");
      inner.xx = f2dot14(at);
      inner.xy = f2dot14(at + 2);
      inner.yx = f2dot14(at + 4);
      inner.yy = f2dot14(at + 6);
      at += 8;
    }
    std::string e2 = collect_contours(
        r, font, component, compose(transform, inner), tol,
        depth + 1, out);
    if (!e2.empty()) return e2;
    if (!(flags & 0x0020)) break;  // MORE_COMPONENTS
  }
  return "";
}

inline int winding_number(const std::vector<Contour>& contours,
                          PointD p) {
  int winding = 0;
  for (const Contour& c : contours) {
    const std::size_t n = c.size();
    for (std::size_t i = 0; i < n; ++i) {
      const PointD a = c[i];
      const PointD b = c[(i + 1) % n];
      if (a.y <= p.y) {
        if (b.y > p.y &&
            (b.x - a.x) * (p.y - a.y) -
                    (p.x - a.x) * (b.y - a.y) >
                0)
          ++winding;
      } else {
        if (b.y <= p.y &&
            (b.x - a.x) * (p.y - a.y) -
                    (p.x - a.x) * (b.y - a.y) <
                0)
          --winding;
      }
    }
  }
  return winding;
}

}  // namespace detail

// Rasterise one glyph by codepoint. glyf faces
// only: a CFF face (the system Noto Sans CJK) is
// refused by name -- that refusal IS the current
// CJK state, not a silent fallback.
inline GlyphBitmap rasterize_glyph(const ParsedFont& font,
                                   std::uint32_t cp,
                                   float pixel_size) {
  GlyphBitmap out;
  out.codepoint = cp;
  out.pixel_size = pixel_size;
  if (!font.ok()) {
    out.error = detail::err("FontNotParsed", font.error);
    return out;
  }
  if (!std::isfinite(pixel_size) ||
      pixel_size < kMinPixelSize ||
      pixel_size > kMaxPixelSize) {
    out.error = detail::err(
        "PixelSizeInvalid",
        "pixel_size=" + std::to_string(pixel_size));
    return out;
  }
  out.glyph_id = font.glyph_id(cp);
  if (out.glyph_id == 0) {
    out.error = detail::err(
        "CodepointUnmapped",
        cjk102::hex_cp(cp) + ":family=" + font.family);
    return out;
  }
  if (!font.has_glyf) {
    out.error = detail::err(
        font.has_cff ? "CffOutlineUnsupported"
                     : "NoOutlineTable",
        cjk102::hex_cp(cp) + ":glyph=" +
            std::to_string(out.glyph_id) +
            ":family=" + font.family +
            ":cff_charstring_interpretation_not_implemented"
            ":cjk_pixels=NOT_VERIFIED");
    return out;
  }
  const double scale =
      static_cast<double>(pixel_size) / font.units_per_em;
  const int advance = font.advance_units(out.glyph_id);
  out.advance_px = advance < 0 ? 0 : advance * scale;
  detail::Reader r{&font.data};
  std::vector<detail::Contour> contours;
  const double tol =
      std::max(0.5, font.units_per_em /
                        static_cast<double>(pixel_size) * 0.2);
  out.error = detail::collect_contours(
      r, font, out.glyph_id, detail::Transform{}, tol, 0,
      &contours);
  if (!out.error.empty()) return out;
  if (contours.empty()) {
    out.is_empty = true;
    out.checksum = 1469598103934665603ull;
    return out;
  }
  double min_x = 1e30, min_y = 1e30, max_x = -1e30,
         max_y = -1e30;
  for (const detail::Contour& c : contours)
    for (const PointD& p : c) {
      min_x = std::min(min_x, p.x);
      min_y = std::min(min_y, p.y);
      max_x = std::max(max_x, p.x);
      max_y = std::max(max_y, p.y);
    }
  out.bitmap_left =
      static_cast<int>(std::floor(min_x * scale));
  out.bitmap_top =
      static_cast<int>(std::ceil(max_y * scale));
  out.width = static_cast<int>(std::ceil(max_x * scale)) -
              out.bitmap_left;
  out.height = out.bitmap_top -
               static_cast<int>(std::floor(min_y * scale));
  if (out.width <= 0 || out.height <= 0 ||
      out.width > kMaxBitmapDim ||
      out.height > kMaxBitmapDim) {
    out.error = detail::err(
        "BitmapSizeInvalid",
        "width=" + std::to_string(out.width) + ":height=" +
            std::to_string(out.height));
    return out;
  }
  out.alpha.assign(
      static_cast<std::size_t>(out.width) * out.height, 0);
  for (int j = 0; j < out.height; ++j) {
    for (int i = 0; i < out.width; ++i) {
      int covered = 0;
      for (int sy = 0; sy < kSupersample; ++sy) {
        for (int sx = 0; sx < kSupersample; ++sx) {
          const PointD p{
              (out.bitmap_left +
               (i + (sx + 0.5) / kSupersample)) /
                  scale,
              (out.bitmap_top -
               (j + (sy + 0.5) / kSupersample)) /
                  scale};
          if (detail::winding_number(contours, p) != 0)
            ++covered;
        }
      }
      const std::uint8_t alpha = static_cast<std::uint8_t>(
          covered * 255 / (kSupersample * kSupersample));
      out.alpha[static_cast<std::size_t>(j) * out.width + i] =
          alpha;
      if (alpha > 0) ++out.ink_pixels;
      out.alpha_sum += alpha;
    }
  }
  std::uint64_t hash = 1469598103934665603ull;
  for (std::uint8_t a : out.alpha) {
    hash ^= a;
    hash *= 1099511628211ull;
  }
  out.checksum = hash;
  return out;
}

inline std::string describe_bitmap(const GlyphBitmap& bmp) {
  if (!bmp.ok())
    return "Cjk103GlyphBitmap error=" + bmp.error;
  return "Cjk103GlyphBitmap cp=" +
         cjk102::hex_cp(bmp.codepoint) +
         " glyph=" + std::to_string(bmp.glyph_id) +
         " size=" + std::to_string(bmp.width) + "x" +
         std::to_string(bmp.height) +
         " left=" + std::to_string(bmp.bitmap_left) +
         " top=" + std::to_string(bmp.bitmap_top) +
         " ink_pixels=" + std::to_string(bmp.ink_pixels) +
         " empty=" + (bmp.is_empty ? "true" : "false") +
         " coverage=supersample4x4_nonzero_winding"
         " gpu_upload=NOT_VERIFIED"
         " real_window=NOT_VERIFIED";
}

// ---- 3. ImGui atlas merge plan (data layer) --------

struct MergeEntry {
  std::uint32_t codepoint = 0;
  std::uint32_t glyph_id = 0;   // 0 when no font supplied
  int advance_units = -1;       // -1 when unknown
  int page = 0;
  int x = 0, y = 0, width = 0, height = 0;
  int custom_rect_index = -1;   // ImFontAtlas AddCustomRect order
  float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
  bool operator==(const MergeEntry& o) const {
    return codepoint == o.codepoint &&
           glyph_id == o.glyph_id &&
           advance_units == o.advance_units &&
           page == o.page && x == o.x && y == o.y &&
           width == o.width && height == o.height &&
           custom_rect_index == o.custom_rect_index &&
           u0 == o.u0 && v0 == o.v0 && u1 == o.u1 &&
           v1 == o.v1;
  }
};

struct MergePlan {
  std::string error;
  int page_width = 0;
  int page_height = 0;
  int page_count = 0;
  std::vector<MergeEntry> entries;  // sorted by codepoint
  std::size_t missing_count = 0;
  // The steps a real-window integration WOULD run;
  // none of them run in this layer.
  std::vector<std::string> planned_steps;
  bool imgui_atlas_touched = false;
  bool gpu_upload = false;
  bool real_window = false;
  bool ok() const { return error.empty(); }
};

// Build the merge plan from a validated 102 plan.
// When `font` is non-null and parsed, entries
// carry real glyph ids / advances, and a placed
// codepoint the font does not map is a named
// refusal (placement without a glyph is a lie).
inline MergePlan build_merge_plan(
    const cjk102::AtlasPlan& plan,
    const ParsedFont* font = nullptr) {
  MergePlan out;
  out.error = cjk102::validate_plan(plan);
  if (!out.error.empty()) return out;
  if (font != nullptr && !font->ok()) {
    out.error = detail::err("FontNotParsed", font->error);
    return out;
  }
  out.page_width = plan.params.page_width;
  out.page_height = plan.params.page_height;
  out.page_count = plan.page_count;
  out.missing_count = plan.missing.size();
  int rect_index = 0;
  for (const cjk102::Placement& p : plan.placements) {
    MergeEntry e;
    e.codepoint = p.codepoint;
    e.page = p.page;
    e.x = p.x;
    e.y = p.y;
    e.width = p.width;
    e.height = p.height;
    e.custom_rect_index = rect_index++;
    e.u0 = static_cast<float>(p.x) / out.page_width;
    e.v0 = static_cast<float>(p.y) / out.page_height;
    e.u1 = static_cast<float>(p.x + p.width) / out.page_width;
    e.v1 =
        static_cast<float>(p.y + p.height) / out.page_height;
    if (font != nullptr) {
      e.glyph_id = font->glyph_id(p.codepoint);
      if (e.glyph_id == 0) {
        out.error = detail::err(
            "PlacedGlyphUnmappedInFont",
            cjk102::hex_cp(p.codepoint) +
                ":family=" + font->family);
        out.entries.clear();
        return out;
      }
      e.advance_units = font->advance_units(e.glyph_id);
    }
    out.entries.push_back(e);
  }
  out.planned_steps = {
      "ImFontAtlas::AddCustomRectRegular per entry "
      "(custom_rect_index order) -- NOT RUN",
      "rasterise glyph alpha into atlas pixels "
      "(glyf pipeline ready; CFF CJK refused) -- NOT RUN",
      "ImFontAtlas::Build + GetCustomRectUV cross-check "
      "against planned UVs -- NOT RUN",
      "GPU texture upload of atlas pages -- NOT RUN",
      "real-window CJK text draw + visual check -- NOT RUN",
  };
  return out;
}

// Independent validation: UVs recomputed from
// rects, bounds, uniqueness, sequential indices,
// caliber flags. Tampering with any field that
// matters is caught here.
inline std::string validate_merge_plan(const MergePlan& plan) {
  if (!plan.error.empty()) return plan.error;
  if (plan.imgui_atlas_touched || plan.gpu_upload ||
      plan.real_window)
    return detail::err("CaliberFlagSet",
                       "expected_all_false");
  if (plan.page_width <= 0 || plan.page_height <= 0 ||
      plan.page_count < 0)
    return detail::err("PageGeometryInvalid",
                       "page=" +
                           std::to_string(plan.page_width) +
                           "x" +
                           std::to_string(plan.page_height));
  for (std::size_t i = 0; i < plan.entries.size(); ++i) {
    const MergeEntry& e = plan.entries[i];
    if (i > 0 && e.codepoint <= plan.entries[i - 1].codepoint)
      return detail::err("EntriesNotSortedUnique",
                         cjk102::hex_cp(e.codepoint));
    if (e.custom_rect_index != static_cast<int>(i))
      return detail::err("CustomRectIndexNotSequential",
                         cjk102::hex_cp(e.codepoint));
    if (e.page < 0 || e.page >= std::max(1, plan.page_count) ||
        e.x < 0 || e.y < 0 || e.width <= 0 || e.height <= 0 ||
        e.x + e.width > plan.page_width ||
        e.y + e.height > plan.page_height)
      return detail::err("EntryOutOfPage",
                         cjk102::hex_cp(e.codepoint));
    const float u0 =
        static_cast<float>(e.x) / plan.page_width;
    const float v0 =
        static_cast<float>(e.y) / plan.page_height;
    const float u1 = static_cast<float>(e.x + e.width) /
                     plan.page_width;
    const float v1 = static_cast<float>(e.y + e.height) /
                     plan.page_height;
    const auto near = [](float a, float b) {
      return std::fabs(a - b) <= 1e-6f;
    };
    if (!near(e.u0, u0) || !near(e.v0, v0) ||
        !near(e.u1, u1) || !near(e.v1, v1) || !(e.u1 > e.u0) ||
        !(e.v1 > e.v0) || e.u0 < 0 || e.v0 < 0 || e.u1 > 1 ||
        e.v1 > 1)
      return detail::err("UvMismatch",
                         cjk102::hex_cp(e.codepoint));
  }
  return "";
}

inline std::string describe_merge_plan(const MergePlan& plan) {
  if (!plan.ok())
    return "Cjk103MergePlan error=" + plan.error +
           " imgui_atlas_touched=false"
           " gpu_upload=NOT_VERIFIED"
           " real_window=NOT_VERIFIED";
  return "Cjk103MergePlan entries=" +
         std::to_string(plan.entries.size()) +
         " missing=" + std::to_string(plan.missing_count) +
         " pages=" + std::to_string(plan.page_count) +
         " page=" + std::to_string(plan.page_width) + "x" +
         std::to_string(plan.page_height) +
         " planned_steps=" +
         std::to_string(plan.planned_steps.size()) +
         " imgui_atlas_touched=false"
         " gpu_upload=NOT_VERIFIED"
         " real_window=NOT_VERIFIED"
         " real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::cjk103
