#pragma once

// Shuttleforge font parsing + CPU raster reference (2026-12-25,
// CFF/Type2 added same day). Clean-room, header-only, zero new
// dependencies. TrueType subset: sfnt/TTC container,
// head/maxp/hhea/hmtx, cmap format 4/12, loca/glyf simple +
// composite outlines (quadratic flattening), name family, kern
// format 0. OpenType/CFF subset: CFF v1 INDEX/DICT structures,
// charset format 0/1/2, custom Encoding format 0/1, CID-keyed
// ROS/FDArray/FDSelect (format 0/3), Private DICT widths and
// local/global subrs, Type2 charstring interpreter (stems and
// hintmask/cntrmask skipped, never hinted; cubic flattening)
// producing the same Outline interface as glyf. Raster:
// scanline nonzero-winding fill with supersampled coverage,
// signed-distance-field glyphs, skyline atlas packing.
//
// Honest scope: NO hinting execution (glyf bytecode and Type2
// stem/hintmask data parsed for structure, never applied),
// NO CFF2, NO predefined CFF charset/encoding tables (named
// rejection / recorded only), NO seac composite charstrings
// (named rejection), NO color fonts (COLR/CPAL/sbix), NO
// complex shaping (GSUB/GPOS not applied; GPOS kerning named
// unsupported, kern table only), NO variable-font instancing.
// CPU reference only; GPU text rendering NOT_VERIFIED. Font
// files are caller-supplied bytes; nothing here bundles or
// redistributes a font.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace wf::font {

enum class FontError {
  Ok,
  Truncated,           // file/table shorter than declared
  BadSfntVersion,      // not 0x00010000 / 'true' / 'OTTO' / 'ttcf'
  CffUnsupported,      // CFF2, or OTTO without a CFF v1 table
  BadCffData,          // malformed CFF INDEX/DICT/charset/FDSelect
  BadCharstring,       // malformed Type2 charstring / subr call
  SeacUnsupported,     // deprecated seac composite charstring
  TtcIndexOutOfRange,
  MissingTable,        // required table absent (detail = tag)
  TableOutOfBounds,    // table directory points outside file
  BadHeadMagic,
  BadUnitsPerEm,
  BadGlyphCount,
  NoUnicodeCmap,       // no format 4/12 unicode subtable
  GlyphOutOfRange,
  BadGlyphData,        // malformed glyf/loca
  CompositeTooDeep,
  PointMatchUnsupported,  // composite anchor-point matching
  BadKernData,
};

inline const char* font_error_name(FontError e) {
  switch (e) {
    case FontError::Ok: return "Ok";
    case FontError::Truncated: return "Truncated";
    case FontError::BadSfntVersion: return "BadSfntVersion";
    case FontError::CffUnsupported: return "CffUnsupported";
    case FontError::BadCffData: return "BadCffData";
    case FontError::BadCharstring: return "BadCharstring";
    case FontError::SeacUnsupported: return "SeacUnsupported";
    case FontError::TtcIndexOutOfRange: return "TtcIndexOutOfRange";
    case FontError::MissingTable: return "MissingTable";
    case FontError::TableOutOfBounds: return "TableOutOfBounds";
    case FontError::BadHeadMagic: return "BadHeadMagic";
    case FontError::BadUnitsPerEm: return "BadUnitsPerEm";
    case FontError::BadGlyphCount: return "BadGlyphCount";
    case FontError::NoUnicodeCmap: return "NoUnicodeCmap";
    case FontError::GlyphOutOfRange: return "GlyphOutOfRange";
    case FontError::BadGlyphData: return "BadGlyphData";
    case FontError::CompositeTooDeep: return "CompositeTooDeep";
    case FontError::PointMatchUnsupported: return "PointMatchUnsupported";
    case FontError::BadKernData: return "BadKernData";
  }
  return "Unknown";
}

struct PointF {
  float x = 0, y = 0;  // font units, y-up
};
struct Contour {
  std::vector<PointF> points;  // flattened polyline, implicitly closed
};
struct Outline {
  std::vector<Contour> contours;
  float x_min = 0, y_min = 0, x_max = 0, y_max = 0;  // font units
  bool empty() const { return contours.empty(); }
};

namespace detail {
struct Reader {
  const std::uint8_t* d = nullptr;
  std::size_t n = 0;
  bool ok(std::size_t off, std::size_t len) const {
    return off <= n && len <= n - off;
  }
  std::uint16_t u16(std::size_t off) const {
    return static_cast<std::uint16_t>((d[off] << 8) | d[off + 1]);
  }
  std::int16_t i16(std::size_t off) const {
    return static_cast<std::int16_t>(u16(off));
  }
  std::uint32_t u32(std::size_t off) const {
    return (static_cast<std::uint32_t>(d[off]) << 24) |
           (static_cast<std::uint32_t>(d[off + 1]) << 16) |
           (static_cast<std::uint32_t>(d[off + 2]) << 8) | d[off + 3];
  }
  std::int32_t i32(std::size_t off) const {
    return static_cast<std::int32_t>(u32(off));
  }
  std::uint32_t tag(std::size_t off) const { return u32(off); }
};
inline std::uint32_t make_tag(const char* s) {
  return (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[0])) << 24) |
         (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[1])) << 16) |
         (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[2])) << 8) |
         static_cast<std::uint8_t>(s[3]);
}
inline std::string tag_string(std::uint32_t t) {
  std::string s;
  for (int i = 3; i >= 0; --i)
    s += static_cast<char>((t >> (8 * i)) & 0xFF);
  return s;
}

// ---------------------------------------------------------- CFF/Type2
// CFF v1 structures + Type2 charstring interpreter. All offsets
// stored absolute into the font file bytes; parsing validates
// every INDEX/DICT/charset/FDSelect bound before use. Stem and
// hintmask data are consumed structurally (mask byte count from
// declared hints) and never applied as hinting.
struct CffIndexEntry {
  std::size_t off = 0, len = 0;  // absolute file offset
};
struct CffFontDict {
  std::vector<CffIndexEntry> local_subrs;
  double default_width = 0, nominal_width = 0;
  double scale = 1;  // FontMatrix[0] * units_per_em
  bool has_private = false;
};
struct CffData {
  std::string font_name;
  std::vector<std::string> strings;  // custom strings, SID >= 391
  std::vector<CffIndexEntry> charstrings, global_subrs;
  std::vector<CffFontDict> font_dicts;
  std::vector<std::uint8_t> fd_select;   // per glyph
  std::vector<std::uint16_t> charset;    // per glyph SID or CID
  int charset_format = -1;
  bool cid = false;
  std::string registry, ordering;  // ROS, custom strings only
  int supplement = 0;
  int encoding_kind = -1;  // 0 Standard, 1 Expert, 2 custom
  std::vector<std::pair<int, int>> encoding;  // custom code -> gid
};

inline bool cff_range_ok(std::size_t table_len, std::size_t rel,
                         std::size_t len) {
  return rel <= table_len && len <= table_len - rel;
}

// Parse one INDEX at table-relative offset. Entries returned with
// absolute offsets; total_size = bytes consumed by the INDEX.
inline FontError cff_parse_index(const Reader& r, std::size_t cff_off,
                                 std::size_t cff_len, std::size_t rel,
                                 std::vector<CffIndexEntry>& entries,
                                 std::size_t& total_size,
                                 std::string& detail) {
  entries.clear();
  total_size = 0;
  if (!cff_range_ok(cff_len, rel, 2)) {
    detail = "INDEX truncated";
    return FontError::BadCffData;
  }
  std::uint16_t count = r.u16(cff_off + rel);
  if (count == 0) {
    total_size = 2;
    return FontError::Ok;
  }
  if (!cff_range_ok(cff_len, rel, 3)) {
    detail = "INDEX truncated";
    return FontError::BadCffData;
  }
  int off_size = r.d[cff_off + rel + 2];
  if (off_size < 1 || off_size > 4) {
    detail = "INDEX offSize";
    return FontError::BadCffData;
  }
  std::size_t header = 3 + static_cast<std::size_t>(count + 1) * off_size;
  if (!cff_range_ok(cff_len, rel, header)) {
    detail = "INDEX offsets truncated";
    return FontError::BadCffData;
  }
  std::vector<std::size_t> offsets(count + 1);
  for (int i = 0; i <= count; ++i) {
    std::size_t v = 0;
    std::size_t p = cff_off + rel + 3 + static_cast<std::size_t>(i) * off_size;
    for (int k = 0; k < off_size; ++k) v = (v << 8) | r.d[p + k];
    offsets[i] = v;
  }
  if (offsets[0] != 1) {
    detail = "INDEX first offset";
    return FontError::BadCffData;
  }
  for (int i = 1; i <= count; ++i) {
    if (offsets[i] < offsets[i - 1]) {
      detail = "INDEX offsets not monotonic";
      return FontError::BadCffData;
    }
  }
  std::size_t data_len = offsets[count] - 1;
  if (!cff_range_ok(cff_len, rel, header + data_len)) {
    detail = "INDEX data truncated";
    return FontError::BadCffData;
  }
  entries.reserve(count);
  for (int i = 0; i < count; ++i) {
    entries.push_back({cff_off + rel + header + (offsets[i] - 1),
                       offsets[i + 1] - offsets[i]});
  }
  total_size = header + data_len;
  return FontError::Ok;
}

using CffDictOps = std::vector<std::pair<int, std::vector<double>>>;

// DICT operand/operator decoding. Operator codes: single byte as
// itself, escape 12 xx as 1200+xx.
inline FontError cff_parse_dict(const Reader& r, std::size_t off,
                                std::size_t len, CffDictOps& ops,
                                std::string& detail) {
  ops.clear();
  std::vector<double> stack;
  std::size_t p = off, end = off + len;
  auto push = [&](double v) -> bool {
    if (stack.size() >= 64 || !std::isfinite(v)) return false;
    stack.push_back(v);
    return true;
  };
  while (p < end) {
    std::uint8_t b = r.d[p++];
    if (b <= 27) {  // operator (28/29/30 are number introducers)
      int op = b;
      if (b == 12) {
        if (p >= end) {
          detail = "DICT escape truncated";
          return FontError::BadCffData;
        }
        op = 1200 + r.d[p++];
      }
      ops.push_back({op, stack});
      stack.clear();
    } else if (b == 28) {
      if (end - p < 2 || !push(r.i16(p))) {
        detail = "DICT shortint";
        return FontError::BadCffData;
      }
      p += 2;
    } else if (b == 29) {
      if (end - p < 4 || !push(r.i32(p))) {
        detail = "DICT longint";
        return FontError::BadCffData;
      }
      p += 4;
    } else if (b == 30) {  // real number, nibble encoded
      std::string text;
      bool done = false;
      while (p < end && !done) {
        std::uint8_t byte = r.d[p++];
        for (int shift : {4, 0}) {
          int nib = (byte >> shift) & 0xF;
          if (nib <= 9) text += static_cast<char>('0' + nib);
          else if (nib == 0xA) text += '.';
          else if (nib == 0xB) text += 'E';
          else if (nib == 0xC) text += "E-";
          else if (nib == 0xE) text += '-';
          else if (nib == 0xF) { done = true; break; }
          else {
            detail = "DICT real nibble";
            return FontError::BadCffData;
          }
        }
        if (text.size() > 64) {
          detail = "DICT real too long";
          return FontError::BadCffData;
        }
      }
      if (!done || text.empty()) {
        detail = "DICT real truncated";
        return FontError::BadCffData;
      }
      try {
        std::size_t used = 0;
        double v = std::stod(text, &used);
        if (used != text.size() || !push(v)) throw 0;
      } catch (...) {
        detail = "DICT real value";
        return FontError::BadCffData;
      }
    } else if (b >= 32 && b <= 246) {
      if (!push(b - 139)) {
        detail = "DICT operand stack";
        return FontError::BadCffData;
      }
    } else if (b >= 247 && b <= 250) {
      if (p >= end || !push((b - 247) * 256 + r.d[p] + 108)) {
        detail = "DICT number truncated";
        return FontError::BadCffData;
      }
      ++p;
    } else if (b >= 251 && b <= 254) {
      if (p >= end || !push(-(b - 251) * 256 - r.d[p] - 108)) {
        detail = "DICT number truncated";
        return FontError::BadCffData;
      }
      ++p;
    } else {  // 31, 255 reserved in DICT data
      detail = "DICT reserved byte";
      return FontError::BadCffData;
    }
  }
  if (!stack.empty()) {
    detail = "DICT operands without operator";
    return FontError::BadCffData;
  }
  return FontError::Ok;
}

inline const std::vector<double>* cff_find_op(const CffDictOps& ops,
                                              int code) {
  const std::vector<double>* found = nullptr;
  for (const auto& [op, operands] : ops)
    if (op == code) found = &operands;
  return found;
}
inline bool cff_operand_int(const std::vector<double>& operands,
                            std::size_t i, long long& out) {
  if (i >= operands.size()) return false;
  double v = operands[i];
  if (!std::isfinite(v) || v != std::floor(v) || v < -2147483648.0 ||
      v > 2147483647.0)
    return false;
  out = static_cast<long long>(v);
  return true;
}

// FontMatrix: only uniform, untranslated matrices supported;
// scale converts charstring units to font units.
inline FontError cff_apply_font_matrix(const CffDictOps& ops, int upem,
                                       CffFontDict& fd, std::string& detail) {
  const auto* m = cff_find_op(ops, 1207);
  if (!m) return FontError::Ok;
  if (m->size() != 6 || (*m)[0] <= 0 || (*m)[1] != 0 || (*m)[2] != 0 ||
      std::fabs((*m)[3] - (*m)[0]) > 1e-12 || (*m)[4] != 0 ||
      (*m)[5] != 0) {
    detail = "FontMatrix unsupported";
    return FontError::BadCffData;
  }
  fd.scale = (*m)[0] * upem;
  if (!(fd.scale > 0) || !std::isfinite(fd.scale)) {
    detail = "FontMatrix scale";
    return FontError::BadCffData;
  }
  return FontError::Ok;
}

inline FontError cff_parse_private(const Reader& r, std::size_t cff_off,
                                   std::size_t cff_len, std::size_t rel,
                                   std::size_t len, CffFontDict& fd,
                                   std::string& detail) {
  if (!cff_range_ok(cff_len, rel, len)) {
    detail = "Private DICT out of bounds";
    return FontError::BadCffData;
  }
  CffDictOps ops;
  FontError err = cff_parse_dict(r, cff_off + rel, len, ops, detail);
  if (err != FontError::Ok) return err;
  fd.has_private = true;
  if (const auto* v = cff_find_op(ops, 20)) {  // defaultWidthX
    if (v->size() != 1) { detail = "defaultWidthX"; return FontError::BadCffData; }
    fd.default_width = (*v)[0];
  }
  if (const auto* v = cff_find_op(ops, 21)) {  // nominalWidthX
    if (v->size() != 1) { detail = "nominalWidthX"; return FontError::BadCffData; }
    fd.nominal_width = (*v)[0];
  }
  if (const auto* v = cff_find_op(ops, 19)) {  // Subrs, rel. to Private
    long long subr_rel = 0;
    if (v->size() != 1 || !cff_operand_int(*v, 0, subr_rel) || subr_rel < 0) {
      detail = "Private Subrs offset";
      return FontError::BadCffData;
    }
    std::size_t total = 0;
    err = cff_parse_index(r, cff_off, cff_len,
                          rel + static_cast<std::size_t>(subr_rel),
                          fd.local_subrs, total, detail);
    if (err != FontError::Ok) return err;
  }
  return FontError::Ok;
}

struct CffParseOut {
  std::shared_ptr<CffData> data;
  FontError error = FontError::Ok;
  std::string detail;
};

inline CffParseOut cff_parse(const Reader& r, std::size_t cff_off,
                             std::size_t cff_len, int num_glyphs,
                             int upem) {
  CffParseOut out;
  auto fail = [&](FontError e, std::string d) {
    out.error = e;
    out.detail = std::move(d);
    return out;
  };
  if (cff_len < 4) return fail(FontError::BadCffData, "CFF header");
  int major = r.d[cff_off];
  if (major == 2) return fail(FontError::CffUnsupported, "CFF2");
  if (major != 1) return fail(FontError::BadCffData, "CFF major version");
  std::size_t hdr_size = r.d[cff_off + 2];
  int hdr_off_size = r.d[cff_off + 3];
  if (hdr_size < 4 || hdr_size > cff_len || hdr_off_size < 1 ||
      hdr_off_size > 4)
    return fail(FontError::BadCffData, "CFF header fields");
  auto data = std::make_shared<CffData>();
  std::size_t pos = hdr_size;
  std::size_t total = 0;
  std::string detail;
  std::vector<CffIndexEntry> entries;
  FontError err = cff_parse_index(r, cff_off, cff_len, pos, entries, total,
                                  detail);
  if (err != FontError::Ok) return fail(err, detail);
  if (!entries.empty())
    data->font_name.assign(
        reinterpret_cast<const char*>(r.d + entries[0].off),
        entries[0].len);
  pos += total;
  err = cff_parse_index(r, cff_off, cff_len, pos, entries, total, detail);
  if (err != FontError::Ok) return fail(err, detail);
  if (entries.size() != 1)
    return fail(FontError::BadCffData, "Top DICT count");
  CffDictOps top;
  err = cff_parse_dict(r, entries[0].off, entries[0].len, top, detail);
  if (err != FontError::Ok) return fail(err, detail);
  pos += total;
  err = cff_parse_index(r, cff_off, cff_len, pos, entries, total, detail);
  if (err != FontError::Ok) return fail(err, detail);
  for (const auto& e : entries)
    data->strings.emplace_back(reinterpret_cast<const char*>(r.d + e.off),
                               e.len);
  pos += total;
  err = cff_parse_index(r, cff_off, cff_len, pos, data->global_subrs, total,
                        detail);
  if (err != FontError::Ok) return fail(err, detail);

  auto top_offset = [&](int code, bool required, long long& value,
                        bool& present) -> FontError {
    present = false;
    value = 0;
    const auto* v = cff_find_op(top, code);
    if (!v) return required ? FontError::BadCffData : FontError::Ok;
    if (v->size() != 1 || !cff_operand_int(*v, 0, value) || value < 0 ||
        static_cast<std::size_t>(value) >= cff_len) {
      detail = "Top DICT offset";
      return FontError::BadCffData;
    }
    present = true;
    return FontError::Ok;
  };
  if (const auto* v = cff_find_op(top, 1206)) {  // CharstringType
    long long type = 0;
    if (v->size() != 1 || !cff_operand_int(*v, 0, type))
      return fail(FontError::BadCffData, "CharstringType");
    if (type != 2)
      return fail(FontError::CffUnsupported, "CharstringType != 2");
  }
  long long charstrings_off = 0, charset_off = 0, encoding_off = 0;
  long long fdarray_off = 0, fdselect_off = 0;
  bool has_charset = false, has_encoding = false;
  bool has_fdarray = false, has_fdselect = false, present = false;
  err = top_offset(17, true, charstrings_off, present);
  if (err != FontError::Ok)
    return fail(err, detail.empty() ? "CharStrings offset" : detail);
  if ((err = top_offset(15, false, charset_off, has_charset)) !=
          FontError::Ok ||
      (err = top_offset(16, false, encoding_off, has_encoding)) !=
          FontError::Ok ||
      (err = top_offset(1236, false, fdarray_off, has_fdarray)) !=
          FontError::Ok ||
      (err = top_offset(1237, false, fdselect_off, has_fdselect)) !=
          FontError::Ok)
    return fail(err, detail);

  // ROS: presence marks a CID-keyed font.
  if (const auto* v = cff_find_op(top, 1230)) {
    long long reg = 0, ord = 0, sup = 0;
    if (v->size() != 3 || !cff_operand_int(*v, 0, reg) ||
        !cff_operand_int(*v, 1, ord) || !cff_operand_int(*v, 2, sup) ||
        reg < 0 || ord < 0 || sup < 0 || sup > 65535)
      return fail(FontError::BadCffData, "ROS operands");
    data->cid = true;
    data->supplement = static_cast<int>(sup);
    auto resolve_sid = [&](long long sid, std::string& text) -> bool {
      if (sid < 391) {  // standard string, name not tabled here
        text.clear();
        return true;
      }
      std::size_t idx = static_cast<std::size_t>(sid - 391);
      if (idx >= data->strings.size()) return false;
      text = data->strings[idx];
      return true;
    };
    if (!resolve_sid(reg, data->registry) ||
        !resolve_sid(ord, data->ordering))
      return fail(FontError::BadCffData, "ROS string SID");
  }
  if (data->cid && !has_fdarray)
    return fail(FontError::BadCffData, "CID font without FDArray");

  err = cff_parse_index(r, cff_off, cff_len,
                        static_cast<std::size_t>(charstrings_off),
                        data->charstrings, total, detail);
  if (err != FontError::Ok) return fail(err, detail);
  if (static_cast<int>(data->charstrings.size()) != num_glyphs)
    return fail(FontError::BadCffData, "CharStrings count != numGlyphs");

  // Charset: format 0/1/2 at an explicit offset. Predefined
  // charsets (offset 0/1/2, or absent) are a named rejection:
  // their standard SID tables are not reproduced here.
  if (!has_charset || charset_off <= 2)
    return fail(FontError::BadCffData,
                "predefined charset unsupported");
  {
    std::size_t p = cff_off + static_cast<std::size_t>(charset_off);
    std::size_t limit = cff_off + cff_len;
    if (p >= limit) return fail(FontError::BadCffData, "charset truncated");
    int format = r.d[p++];
    data->charset_format = format;
    data->charset.assign(static_cast<std::size_t>(num_glyphs), 0);
    std::size_t gid = 1;
    if (format == 0) {
      if (limit - p < static_cast<std::size_t>(num_glyphs - 1) * 2)
        return fail(FontError::BadCffData, "charset format 0 truncated");
      for (; gid < static_cast<std::size_t>(num_glyphs); ++gid, p += 2)
        data->charset[gid] = r.u16(p);
    } else if (format == 1 || format == 2) {
      while (gid < static_cast<std::size_t>(num_glyphs)) {
        std::size_t rec = format == 1 ? 3 : 4;
        if (limit - p < rec)
          return fail(FontError::BadCffData, "charset range truncated");
        std::uint32_t first = r.u16(p);
        std::uint32_t n_left = format == 1 ? r.d[p + 2] : r.u16(p + 2);
        p += rec;
        if (gid + n_left + 1 > static_cast<std::size_t>(num_glyphs) ||
            first + n_left > 65535)
          return fail(FontError::BadCffData, "charset range overflow");
        for (std::uint32_t k = 0; k <= n_left; ++k)
          data->charset[gid++] = static_cast<std::uint16_t>(first + k);
      }
    } else {
      return fail(FontError::BadCffData, "charset format");
    }
  }

  // Encoding: predefined 0/1 recorded only; custom format 0/1
  // parsed into code -> gid (glyphs in charset order from 1).
  if (!has_encoding || encoding_off == 0) {
    data->encoding_kind = 0;
  } else if (encoding_off == 1) {
    data->encoding_kind = 1;
  } else {
    data->encoding_kind = 2;
    std::size_t p = cff_off + static_cast<std::size_t>(encoding_off);
    std::size_t limit = cff_off + cff_len;
    if (p >= limit) return fail(FontError::BadCffData, "encoding truncated");
    int format_byte = r.d[p++];
    int format = format_byte & 0x7F;
    std::size_t gid = 1;
    if (format == 0) {
      if (p >= limit) return fail(FontError::BadCffData, "encoding fmt0");
      int n = r.d[p++];
      if (limit - p < static_cast<std::size_t>(n) ||
          gid + static_cast<std::size_t>(n) >
              static_cast<std::size_t>(num_glyphs))
        return fail(FontError::BadCffData, "encoding fmt0 truncated");
      for (int i = 0; i < n; ++i)
        data->encoding.push_back({r.d[p++], static_cast<int>(gid++)});
    } else if (format == 1) {
      if (p >= limit) return fail(FontError::BadCffData, "encoding fmt1");
      int n_ranges = r.d[p++];
      for (int i = 0; i < n_ranges; ++i) {
        if (limit - p < 2)
          return fail(FontError::BadCffData, "encoding fmt1 truncated");
        int first = r.d[p], n_left = r.d[p + 1];
        p += 2;
        if (first + n_left > 255 ||
            gid + static_cast<std::size_t>(n_left) + 1 >
                static_cast<std::size_t>(num_glyphs))
          return fail(FontError::BadCffData, "encoding fmt1 overflow");
        for (int k = 0; k <= n_left; ++k)
          data->encoding.push_back({first + k, static_cast<int>(gid++)});
      }
    } else {
      return fail(FontError::BadCffData, "encoding format");
    }
    if (format_byte & 0x80) {  // supplementary encoding data
      if (p >= limit) return fail(FontError::BadCffData, "encoding suppl");
      int n_sups = r.d[p++];
      if (limit - p < static_cast<std::size_t>(n_sups) * 3)
        return fail(FontError::BadCffData, "encoding suppl truncated");
      // Supplementary code/SID pairs validated for bounds only;
      // glyph lookup goes through cmap in OpenType fonts.
    }
  }

  // Font dicts: FDArray for CID fonts, else the Top Private DICT.
  if (has_fdarray) {
    std::vector<CffIndexEntry> fd_entries;
    err = cff_parse_index(r, cff_off, cff_len,
                          static_cast<std::size_t>(fdarray_off), fd_entries,
                          total, detail);
    if (err != FontError::Ok) return fail(err, detail);
    if (fd_entries.empty() || fd_entries.size() > 256)
      return fail(FontError::BadCffData, "FDArray count");
    for (const auto& entry : fd_entries) {
      CffDictOps ops;
      err = cff_parse_dict(r, entry.off, entry.len, ops, detail);
      if (err != FontError::Ok) return fail(err, detail);
      CffFontDict fd;
      err = cff_apply_font_matrix(ops, upem, fd, detail);
      if (err != FontError::Ok) return fail(err, detail);
      if (const auto* v = cff_find_op(ops, 18)) {
        long long size = 0, off = 0;
        if (v->size() != 2 || !cff_operand_int(*v, 0, size) ||
            !cff_operand_int(*v, 1, off) || size < 0 || off < 0)
          return fail(FontError::BadCffData, "FD Private operands");
        err = cff_parse_private(r, cff_off, cff_len,
                                static_cast<std::size_t>(off),
                                static_cast<std::size_t>(size), fd, detail);
        if (err != FontError::Ok) return fail(err, detail);
      }
      data->font_dicts.push_back(std::move(fd));
    }
  } else {
    CffFontDict fd;
    err = cff_apply_font_matrix(top, upem, fd, detail);
    if (err != FontError::Ok) return fail(err, detail);
    if (const auto* v = cff_find_op(top, 18)) {
      long long size = 0, off = 0;
      if (v->size() != 2 || !cff_operand_int(*v, 0, size) ||
          !cff_operand_int(*v, 1, off) || size < 0 || off < 0)
        return fail(FontError::BadCffData, "Private operands");
      err = cff_parse_private(r, cff_off, cff_len,
                              static_cast<std::size_t>(off),
                              static_cast<std::size_t>(size), fd, detail);
      if (err != FontError::Ok) return fail(err, detail);
    }
    data->font_dicts.push_back(std::move(fd));
  }

  // FDSelect format 0/3; absent only valid with a single FD.
  data->fd_select.assign(static_cast<std::size_t>(num_glyphs), 0);
  if (has_fdselect) {
    std::size_t p = cff_off + static_cast<std::size_t>(fdselect_off);
    std::size_t limit = cff_off + cff_len;
    if (p >= limit) return fail(FontError::BadCffData, "FDSelect truncated");
    int format = r.d[p++];
    if (format == 0) {
      if (limit - p < static_cast<std::size_t>(num_glyphs))
        return fail(FontError::BadCffData, "FDSelect fmt0 truncated");
      for (int i = 0; i < num_glyphs; ++i) {
        std::uint8_t fd = r.d[p++];
        if (fd >= data->font_dicts.size())
          return fail(FontError::BadCffData, "FDSelect fd index");
        data->fd_select[static_cast<std::size_t>(i)] = fd;
      }
    } else if (format == 3) {
      if (limit - p < 2)
        return fail(FontError::BadCffData, "FDSelect fmt3 truncated");
      int n_ranges = r.u16(p);
      p += 2;
      if (limit - p < static_cast<std::size_t>(n_ranges) * 3 + 2)
        return fail(FontError::BadCffData, "FDSelect fmt3 truncated");
      int expect_first = 0;
      for (int i = 0; i < n_ranges; ++i) {
        int first = r.u16(p);
        std::uint8_t fd = r.d[p + 2];
        p += 3;
        int next_first = (i + 1 < n_ranges) ? r.u16(p) : r.u16(p);
        if (first != expect_first || next_first <= first ||
            next_first > num_glyphs || fd >= data->font_dicts.size())
          return fail(FontError::BadCffData, "FDSelect fmt3 ranges");
        for (int g = first; g < next_first; ++g)
          data->fd_select[static_cast<std::size_t>(g)] = fd;
        expect_first = next_first;
      }
      if (n_ranges == 0 || expect_first != num_glyphs)
        return fail(FontError::BadCffData, "FDSelect fmt3 coverage");
    } else {
      return fail(FontError::BadCffData, "FDSelect format");
    }
  } else if (data->font_dicts.size() > 1) {
    return fail(FontError::BadCffData, "multiple FDs without FDSelect");
  }
  out.data = std::move(data);
  return out;
}

// Type2 charstring interpreter. Resource caps are deliberately
// above spec minima (operand stack 256 vs spec 48, subr depth
// 16 vs spec 10) so real fonts are never rejected for exceeding
// a limit their compilers already respect; caps exist to bound
// malformed input, and exceeding one is a named BadCharstring.
struct Type2Interpreter {
  const Reader& r;
  const CffData& cff;
  const CffFontDict& fd;
  Outline& out;
  std::vector<double> stack{};
  double transient[32] = {};
  double x = 0, y = 0;
  bool have_point = false;
  std::vector<PointF> contour{};
  double width = 0;
  bool width_done = false;
  int hints = 0;
  bool ended = false;
  long executed = 0;
  std::size_t total_points = 0;
  std::string detail{};

  FontError fail(const char* what) {
    detail = what;
    return FontError::BadCharstring;
  }
  FontError push(double v) {
    if (stack.size() >= 256 || !std::isfinite(v))
      return fail("operand stack limit");
    stack.push_back(v);
    return FontError::Ok;
  }
  static int subr_bias(std::size_t count) {
    if (count < 1240) return 107;
    if (count < 33900) return 1131;
    return 32768;
  }
  PointF scaled(double px, double py) const {
    return {static_cast<float>(px * fd.scale),
            static_cast<float>(py * fd.scale)};
  }
  FontError append_point(double px, double py) {
    if (++total_points > 300000) return fail("outline point limit");
    PointF pt = scaled(px, py);
    if (!contour.empty() && contour.back().x == pt.x &&
        contour.back().y == pt.y)
      return FontError::Ok;
    contour.push_back(pt);
    return FontError::Ok;
  }
  FontError close_contour() {
    if (contour.size() > 1 && contour.back().x == contour.front().x &&
        contour.back().y == contour.front().y)
      contour.pop_back();
    if (contour.size() >= 2) {
      if (out.contours.size() >= 4096) return fail("contour limit");
      Contour c;
      c.points = std::move(contour);
      out.contours.push_back(std::move(c));
    }
    contour.clear();
    return FontError::Ok;
  }
  FontError move_to(double dx, double dy) {
    FontError err = close_contour();
    if (err != FontError::Ok) return err;
    x += dx;
    y += dy;
    have_point = true;
    return append_point(x, y);
  }
  FontError line_to(double dx, double dy) {
    if (!have_point) return fail("line without moveto");
    x += dx;
    y += dy;
    return append_point(x, y);
  }
  FontError flatten_cubic(PointF p0, PointF p1, PointF p2, PointF p3,
                          int depth) {
    // Flatness: control-point distance from the chord.
    float dx = p3.x - p0.x, dy = p3.y - p0.y;
    float chord = std::hypot(dx, dy);
    auto dist = [&](PointF p) {
      if (chord < 1e-6f) return std::hypot(p.x - p0.x, p.y - p0.y);
      return std::fabs((p.x - p0.x) * dy - (p.y - p0.y) * dx) / chord;
    };
    if (depth >= 12 || (dist(p1) < 0.5f && dist(p2) < 0.5f)) {
      if (++total_points > 300000) return fail("outline point limit");
      if (contour.empty() || contour.back().x != p3.x ||
          contour.back().y != p3.y)
        contour.push_back(p3);
      return FontError::Ok;
    }
    auto mid = [](PointF a, PointF b) {
      return PointF{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f};
    };
    PointF a = mid(p0, p1), b = mid(p1, p2), c = mid(p2, p3);
    PointF d = mid(a, b), e = mid(b, c), m = mid(d, e);
    FontError err = flatten_cubic(p0, a, d, m, depth + 1);
    if (err != FontError::Ok) return err;
    return flatten_cubic(m, e, c, p3, depth + 1);
  }
  // One cubic segment from relative control/end deltas.
  FontError curve_to(double dx1, double dy1, double dx2, double dy2,
                     double dx3, double dy3) {
    if (!have_point) return fail("curve without moveto");
    PointF p0 = scaled(x, y);
    PointF p1 = scaled(x + dx1, y + dy1);
    PointF p2 = scaled(x + dx1 + dx2, y + dy1 + dy2);
    x += dx1 + dx2 + dx3;
    y += dy1 + dy2 + dy3;
    PointF p3 = scaled(x, y);
    return flatten_cubic(p0, p1, p2, p3, 0);
  }
  // Stem operands: pairs, with optional leading width operand
  // (odd count) before width is determined.
  FontError consume_stems() {
    if (!width_done) {
      if (stack.size() % 2 == 1) {
        width = fd.nominal_width + stack[0];
        stack.erase(stack.begin());
      } else {
        width = fd.default_width;
      }
      width_done = true;
    }
    if (stack.size() % 2 != 0) return fail("stem operand count");
    hints += static_cast<int>(stack.size() / 2);
    if (hints > 4096) return fail("hint count limit");
    stack.clear();
    return FontError::Ok;
  }
  // Moveto arity check with optional leading width operand.
  FontError take_moveto_args(std::size_t args) {
    if (!width_done) {
      if (stack.size() == args + 1) {
        width = fd.nominal_width + stack[0];
        stack.erase(stack.begin());
      } else if (stack.size() == args) {
        width = fd.default_width;
      } else {
        return fail("moveto operand count");
      }
      width_done = true;
    } else if (stack.size() != args) {
      return fail("moveto operand count");
    }
    return FontError::Ok;
  }
  FontError require_path_args(bool ok, const char* what) {
    if (!ok) return fail(what);
    if (!width_done) {  // path before any width-bearing operator
      width = fd.default_width;
      width_done = true;
    }
    return FontError::Ok;
  }

  FontError execute(const CffIndexEntry& entry, int depth) {
    if (depth > 16) return fail("subr depth limit");
    std::size_t p = entry.off, end = entry.off + entry.len;
    while (p < end && !ended) {
      if (++executed > 2000000) return fail("instruction limit");
      std::uint8_t b = r.d[p++];
      FontError err = FontError::Ok;
      if (b >= 32 && b <= 246) {
        err = push(b - 139);
      } else if (b >= 247 && b <= 250) {
        if (p >= end) return fail("number truncated");
        err = push((b - 247) * 256 + r.d[p++] + 108);
      } else if (b >= 251 && b <= 254) {
        if (p >= end) return fail("number truncated");
        err = push(-(b - 251) * 256 - r.d[p++] - 108);
      } else if (b == 28) {
        if (end - p < 2) return fail("shortint truncated");
        err = push(r.i16(p));
        p += 2;
      } else if (b == 255) {  // 16.16 fixed
        if (end - p < 4) return fail("fixed truncated");
        err = push(r.i32(p) / 65536.0);
        p += 4;
      } else if (b == 12) {
        if (p >= end) return fail("escape truncated");
        err = escape_op(r.d[p++]);
      } else {
        err = single_op(b, depth, p, end);
        if (err == FontError::Ok && b == 11) return FontError::Ok;
      }
      if (err != FontError::Ok) return err;
    }
    if (depth == 0 && !ended) return fail("missing endchar");
    return FontError::Ok;
  }

  FontError call_subr(bool global, int depth) {
    if (stack.empty()) return fail("callsubr stack underflow");
    double v = stack.back();
    stack.pop_back();
    if (v != std::floor(v)) return fail("subr index not integer");
    const auto& subrs = global ? cff.global_subrs : fd.local_subrs;
    long long idx = static_cast<long long>(v) + subr_bias(subrs.size());
    if (idx < 0 || idx >= static_cast<long long>(subrs.size()))
      return fail(global ? "callgsubr index" : "callsubr index");
    return execute(subrs[static_cast<std::size_t>(idx)], depth + 1);
  }

  FontError single_op(std::uint8_t b, int depth, std::size_t& p,
                      std::size_t end) {
    const std::vector<double>& s = stack;
    switch (b) {
      case 1: case 3: case 18: case 23:  // hstem/vstem/hstemhm/vstemhm
        return consume_stems();
      case 19: case 20: {  // hintmask / cntrmask
        if (!stack.empty()) {
          FontError err = consume_stems();
          if (err != FontError::Ok) return err;
        } else if (!width_done) {
          width = fd.default_width;
          width_done = true;
        }
        if (hints <= 0) return fail("hintmask without hints");
        std::size_t mask_bytes = static_cast<std::size_t>((hints + 7) / 8);
        if (end - p < mask_bytes) return fail("hintmask truncated");
        p += mask_bytes;  // mask parsed, hinting never applied
        return FontError::Ok;
      }
      case 21: {  // rmoveto
        FontError err = take_moveto_args(2);
        if (err != FontError::Ok) return err;
        double dx = s[0], dy = s[1];
        stack.clear();
        return move_to(dx, dy);
      }
      case 22: {  // hmoveto
        FontError err = take_moveto_args(1);
        if (err != FontError::Ok) return err;
        double dx = s[0];
        stack.clear();
        return move_to(dx, 0);
      }
      case 4: {  // vmoveto
        FontError err = take_moveto_args(1);
        if (err != FontError::Ok) return err;
        double dy = s[0];
        stack.clear();
        return move_to(0, dy);
      }
      case 5: {  // rlineto
        FontError err = require_path_args(
            s.size() >= 2 && s.size() % 2 == 0, "rlineto operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        for (std::size_t i = 0; i < a.size(); i += 2) {
          err = line_to(a[i], a[i + 1]);
          if (err != FontError::Ok) return err;
        }
        return FontError::Ok;
      }
      case 6: case 7: {  // hlineto / vlineto, alternating
        FontError err =
            require_path_args(!s.empty(), "hlineto/vlineto operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        bool horizontal = b == 6;
        for (double v : a) {
          err = horizontal ? line_to(v, 0) : line_to(0, v);
          if (err != FontError::Ok) return err;
          horizontal = !horizontal;
        }
        return FontError::Ok;
      }
      case 8: {  // rrcurveto
        FontError err = require_path_args(
            s.size() >= 6 && s.size() % 6 == 0, "rrcurveto operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        for (std::size_t i = 0; i < a.size(); i += 6) {
          err = curve_to(a[i], a[i + 1], a[i + 2], a[i + 3], a[i + 4],
                         a[i + 5]);
          if (err != FontError::Ok) return err;
        }
        return FontError::Ok;
      }
      case 24: {  // rcurveline
        FontError err = require_path_args(
            s.size() >= 8 && s.size() % 6 == 2, "rcurveline operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        std::size_t i = 0;
        for (; i + 6 < a.size(); i += 6) {
          err = curve_to(a[i], a[i + 1], a[i + 2], a[i + 3], a[i + 4],
                         a[i + 5]);
          if (err != FontError::Ok) return err;
        }
        return line_to(a[i], a[i + 1]);
      }
      case 25: {  // rlinecurve
        FontError err = require_path_args(
            s.size() >= 8 && s.size() % 2 == 0, "rlinecurve operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        std::size_t i = 0;
        for (; i + 6 < a.size(); i += 2) {
          err = line_to(a[i], a[i + 1]);
          if (err != FontError::Ok) return err;
        }
        return curve_to(a[i], a[i + 1], a[i + 2], a[i + 3], a[i + 4],
                        a[i + 5]);
      }
      case 26: case 27: {  // vvcurveto / hhcurveto
        FontError err = require_path_args(
            s.size() >= 4 && (s.size() % 4 == 0 || s.size() % 4 == 1),
            "vv/hhcurveto operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        std::size_t i = 0;
        double first = 0;
        if (a.size() % 4 == 1) first = a[i++];
        bool first_seg = true;
        for (; i < a.size(); i += 4) {
          double lead = first_seg ? first : 0;
          first_seg = false;
          if (b == 26)  // vv: [dx1] dy1 dx2 dy2 dy3
            err = curve_to(lead, a[i], a[i + 1], a[i + 2], 0, a[i + 3]);
          else          // hh: [dy1] dx1 dx2 dy2 dx3
            err = curve_to(a[i], lead, a[i + 1], a[i + 2], a[i + 3], 0);
          if (err != FontError::Ok) return err;
        }
        return FontError::Ok;
      }
      case 30: case 31: {  // vhcurveto / hvcurveto, alternating
        FontError err = require_path_args(
            s.size() >= 4 && (s.size() % 4 == 0 || s.size() % 4 == 1),
            "vh/hvcurveto operands");
        if (err != FontError::Ok) return err;
        std::vector<double> a = s;
        stack.clear();
        bool horizontal_first = b == 31;  // hv starts horizontal
        std::size_t segments = a.size() / 4;
        for (std::size_t seg = 0; seg < segments; ++seg) {
          std::size_t i = seg * 4;
          bool horiz = (seg % 2 == 0) == horizontal_first;
          double extra = (seg + 1 == segments && a.size() % 4 == 1)
                             ? a.back()
                             : 0;
          if (horiz)  // dx1 dx2 dy2 dy3 [dx4]
            err = curve_to(a[i], 0, a[i + 1], a[i + 2], extra, a[i + 3]);
          else        // dy1 dx2 dy2 dx3 [dy4]
            err = curve_to(0, a[i], a[i + 1], a[i + 2], a[i + 3], extra);
          if (err != FontError::Ok) return err;
        }
        return FontError::Ok;
      }
      case 10: return call_subr(false, depth);
      case 29: return call_subr(true, depth);
      case 11:  // return
        if (depth == 0) return fail("return outside subr");
        return FontError::Ok;
      case 14: {  // endchar (whole-glyph subrs may contain it;
                  // ended unwinds every caller frame)
        (void)depth;
        if (s.size() == 4 || (s.size() == 5 && !width_done)) {
          detail = "seac";
          return FontError::SeacUnsupported;
        }
        if (s.empty()) {
          if (!width_done) width = fd.default_width;
        } else if (s.size() == 1 && !width_done) {
          width = fd.nominal_width + s[0];
        } else {
          return fail("endchar operands");
        }
        width_done = true;
        stack.clear();
        FontError err = close_contour();
        if (err != FontError::Ok) return err;
        ended = true;
        return FontError::Ok;
      }
      default:
        return fail("unknown/reserved Type2 operator");
    }
  }

  FontError escape_op(std::uint8_t op) {
    auto need = [&](std::size_t n) { return stack.size() >= n; };
    auto pop = [&]() {
      double v = stack.back();
      stack.pop_back();
      return v;
    };
    switch (op) {
      case 34: {  // hflex: dx1 dx2 dy2 dx3 dx4 dx5 dx6
        if (stack.size() != 7) return fail("hflex operands");
        FontError err = require_path_args(true, "hflex");
        if (err != FontError::Ok) return err;
        std::vector<double> a = stack;
        stack.clear();
        err = curve_to(a[0], 0, a[1], a[2], a[3], 0);
        if (err != FontError::Ok) return err;
        return curve_to(a[4], 0, a[5], -a[2], a[6], 0);
      }
      case 35: {  // flex: 12 deltas + flex depth (ignored)
        if (stack.size() != 13) return fail("flex operands");
        FontError err = require_path_args(true, "flex");
        if (err != FontError::Ok) return err;
        std::vector<double> a = stack;
        stack.clear();
        err = curve_to(a[0], a[1], a[2], a[3], a[4], a[5]);
        if (err != FontError::Ok) return err;
        return curve_to(a[6], a[7], a[8], a[9], a[10], a[11]);
      }
      case 36: {  // hflex1: dx1 dy1 dx2 dy2 dx3 dx4 dx5 dy5 dx6
        if (stack.size() != 9) return fail("hflex1 operands");
        FontError err = require_path_args(true, "hflex1");
        if (err != FontError::Ok) return err;
        std::vector<double> a = stack;
        stack.clear();
        err = curve_to(a[0], a[1], a[2], a[3], a[4], 0);
        if (err != FontError::Ok) return err;
        return curve_to(a[5], 0, a[6], a[7], a[8],
                        -(a[1] + a[3] + a[7]));
      }
      case 37: {  // flex1: dx1 dy1 ... dx5 dy5 d6
        if (stack.size() != 11) return fail("flex1 operands");
        FontError err = require_path_args(true, "flex1");
        if (err != FontError::Ok) return err;
        std::vector<double> a = stack;
        stack.clear();
        err = curve_to(a[0], a[1], a[2], a[3], a[4], a[5]);
        if (err != FontError::Ok) return err;
        double sum_dx = a[0] + a[2] + a[4] + a[6] + a[8];
        double sum_dy = a[1] + a[3] + a[5] + a[7] + a[9];
        double last_dx = std::fabs(sum_dx) > std::fabs(sum_dy) ? a[10]
                                                                : -sum_dx;
        double last_dy = std::fabs(sum_dx) > std::fabs(sum_dy) ? -sum_dy
                                                                : a[10];
        return curve_to(a[6], a[7], a[8], a[9], last_dx, last_dy);
      }
      case 3: case 4: {  // and / or
        if (!need(2)) return fail("logic underflow");
        double b2 = pop(), a2 = pop();
        bool v = op == 3 ? (a2 != 0 && b2 != 0) : (a2 != 0 || b2 != 0);
        return push(v ? 1 : 0);
      }
      case 5:  // not
        if (!need(1)) return fail("not underflow");
        return push(pop() == 0 ? 1 : 0);
      case 9:  // abs
        if (!need(1)) return fail("abs underflow");
        return push(std::fabs(pop()));
      case 10: case 11: case 12: case 24: {  // add/sub/div/mul
        if (!need(2)) return fail("arithmetic underflow");
        double b2 = pop(), a2 = pop();
        if (op == 10) return push(a2 + b2);
        if (op == 11) return push(a2 - b2);
        if (op == 24) return push(a2 * b2);
        if (b2 == 0) return fail("division by zero");
        return push(a2 / b2);
      }
      case 14:  // neg
        if (!need(1)) return fail("neg underflow");
        return push(-pop());
      case 15: {  // eq
        if (!need(2)) return fail("eq underflow");
        double b2 = pop(), a2 = pop();
        return push(a2 == b2 ? 1 : 0);
      }
      case 18:  // drop
        if (!need(1)) return fail("drop underflow");
        pop();
        return FontError::Ok;
      case 20: {  // put: value index put
        if (!need(2)) return fail("put underflow");
        double idx = pop(), val = pop();
        if (idx != std::floor(idx) || idx < 0 || idx > 31)
          return fail("put index");
        transient[static_cast<int>(idx)] = val;
        return FontError::Ok;
      }
      case 21: {  // get
        if (!need(1)) return fail("get underflow");
        double idx = pop();
        if (idx != std::floor(idx) || idx < 0 || idx > 31)
          return fail("get index");
        return push(transient[static_cast<int>(idx)]);
      }
      case 22: {  // ifelse: s1 s2 v1 v2 -> v1<=v2 ? s1 : s2
        if (!need(4)) return fail("ifelse underflow");
        double v2 = pop(), v1 = pop(), s2 = pop(), s1 = pop();
        return push(v1 <= v2 ? s1 : s2);
      }
      case 23:  // random: deterministic 0.5 (no entropy source)
        return push(0.5);
      case 26: {  // sqrt
        if (!need(1)) return fail("sqrt underflow");
        double v = pop();
        if (v < 0) return fail("sqrt of negative");
        return push(std::sqrt(v));
      }
      case 27:  // dup
        if (!need(1)) return fail("dup underflow");
        return push(stack.back());
      case 28: {  // exch
        if (!need(2)) return fail("exch underflow");
        std::swap(stack[stack.size() - 1], stack[stack.size() - 2]);
        return FontError::Ok;
      }
      case 29: {  // index
        if (!need(1)) return fail("index underflow");
        double v = pop();
        if (v != std::floor(v) || v < 0 ||
            v >= static_cast<double>(stack.size()))
          return fail("index out of range");
        return push(stack[stack.size() - 1 - static_cast<std::size_t>(v)]);
      }
      case 30: {  // roll: n j roll (PostScript semantics)
        if (!need(2)) return fail("roll underflow");
        double jv = pop(), nv = pop();
        if (nv != std::floor(nv) || jv != std::floor(jv) || nv < 0 ||
            nv > static_cast<double>(stack.size()))
          return fail("roll operands");
        std::size_t n = static_cast<std::size_t>(nv);
        if (n <= 1) return FontError::Ok;
        long long j = static_cast<long long>(jv) %
                      static_cast<long long>(n);
        if (j < 0) j += static_cast<long long>(n);
        auto first = stack.end() - static_cast<std::ptrdiff_t>(n);
        std::rotate(first, stack.end() - static_cast<std::ptrdiff_t>(j),
                    stack.end());
        return FontError::Ok;
      }
      default:
        return fail("unknown/reserved Type2 escape operator");
    }
  }
};

inline FontError cff_outline(const Reader& r, const CffData& cff,
                             std::uint16_t gid, Outline& out,
                             float& width_units, std::string& detail) {
  out = Outline{};
  width_units = 0;
  if (gid >= cff.charstrings.size()) return FontError::GlyphOutOfRange;
  const CffFontDict& fd = cff.font_dicts[cff.fd_select[gid]];
  Type2Interpreter interp{r, cff, fd, out};
  FontError err = interp.execute(cff.charstrings[gid], 0);
  detail = interp.detail;
  if (err != FontError::Ok) {
    out = Outline{};
    return err;
  }
  width_units = static_cast<float>(interp.width * fd.scale);
  bool first = true;
  for (const auto& ct : out.contours)
    for (PointF pt : ct.points) {
      if (first) {
        out.x_min = out.x_max = pt.x;
        out.y_min = out.y_max = pt.y;
        first = false;
      } else {
        out.x_min = std::min(out.x_min, pt.x);
        out.x_max = std::max(out.x_max, pt.x);
        out.y_min = std::min(out.y_min, pt.y);
        out.y_max = std::max(out.y_max, pt.y);
      }
    }
  if (first) out.x_min = out.y_min = out.x_max = out.y_max = 0;
  return FontError::Ok;
}

}  // namespace detail

class Font {
 public:
  int units_per_em() const { return upem_; }
  int num_glyphs() const { return num_glyphs_; }
  int ascender_units() const { return ascender_; }
  int descender_units() const { return descender_; }
  int line_gap_units() const { return line_gap_; }
  const std::string& family_name() const { return family_; }
  bool has_gpos() const { return has_gpos_; }
  bool has_kern_table() const { return !kern_.empty(); }
  // Kerning source actually applied: legacy kern table only.
  const char* kerning_source() const {
    if (!kern_.empty()) return "kern-format0";
    if (has_gpos_) return "none (GPOS kerning unsupported)";
    return "none";
  }
  // CFF/Type2 identity (all false/empty/-1 for glyf fonts).
  bool is_cff() const { return cff_ != nullptr; }
  bool is_cid_keyed() const { return cff_ && cff_->cid; }
  const std::string& cff_font_name() const {
    static const std::string kEmpty;
    return cff_ ? cff_->font_name : kEmpty;
  }
  const std::string& cff_registry() const {
    static const std::string kEmpty;
    return cff_ ? cff_->registry : kEmpty;
  }
  const std::string& cff_ordering() const {
    static const std::string kEmpty;
    return cff_ ? cff_->ordering : kEmpty;
  }
  int cff_supplement() const { return cff_ ? cff_->supplement : 0; }
  int cff_charset_format() const {
    return cff_ ? cff_->charset_format : -1;
  }
  int cff_encoding_kind() const {
    return cff_ ? cff_->encoding_kind : -1;
  }
  std::size_t cff_font_dict_count() const {
    return cff_ ? cff_->font_dicts.size() : 0;
  }
  // Charset id for a glyph: CID for CID-keyed fonts, SID
  // otherwise. nullopt for glyf fonts / out-of-range glyphs.
  std::optional<std::uint16_t> glyph_charset_id(std::uint16_t gid) const {
    if (!cff_ || gid >= cff_->charset.size()) return std::nullopt;
    return cff_->charset[gid];
  }
  // Glyph name from the custom String INDEX. Empty for CID
  // fonts, standard-string SIDs (< 391, names not tabled), and
  // glyf fonts.
  std::string glyph_name(std::uint16_t gid) const {
    auto id = glyph_charset_id(gid);
    if (!id || cff_->cid || *id < 391) return "";
    std::size_t idx = *id - 391;
    return idx < cff_->strings.size() ? cff_->strings[idx] : "";
  }
  // Custom Encoding code -> glyph id. nullopt when the encoding
  // is predefined/absent or the code is unmapped; cmap remains
  // the primary lookup in OpenType fonts.
  std::optional<std::uint16_t> cff_encoding_glyph(int code) const {
    if (!cff_ || cff_->encoding_kind != 2) return std::nullopt;
    for (const auto& [c, gid] : cff_->encoding)
      if (c == code) return static_cast<std::uint16_t>(gid);
    return std::nullopt;
  }

  // Codepoint -> glyph id, 0 (.notdef) when unmapped.
  std::uint16_t glyph_id(std::uint32_t cp) const {
    detail::Reader r{data_->data(), data_->size()};
    if (cmap_format_ == 12) {
      if (!r.ok(cmap_off_, 16)) return 0;
      std::uint32_t groups = r.u32(cmap_off_ + 12);
      std::size_t lo = 0, hi = groups;
      while (lo < hi) {
        std::size_t mid = (lo + hi) / 2;
        std::size_t g = cmap_off_ + 16 + mid * 12;
        if (!r.ok(g, 12)) return 0;
        std::uint32_t start = r.u32(g), end = r.u32(g + 4);
        if (cp < start) hi = mid;
        else if (cp > end) lo = mid + 1;
        else {
          std::uint32_t gid = r.u32(g + 8) + (cp - start);
          return gid < static_cast<std::uint32_t>(num_glyphs_)
                     ? static_cast<std::uint16_t>(gid)
                     : 0;
        }
      }
      return 0;
    }
    // format 4
    if (cp > 0xFFFF || !r.ok(cmap_off_, 14)) return 0;
    std::uint16_t seg_x2 = r.u16(cmap_off_ + 6);
    std::size_t seg = seg_x2 / 2;
    std::size_t end_off = cmap_off_ + 14;
    std::size_t start_off = end_off + seg_x2 + 2;
    std::size_t delta_off = start_off + seg_x2;
    std::size_t range_off = delta_off + seg_x2;
    if (!r.ok(range_off, seg_x2)) return 0;
    std::size_t lo = 0, hi = seg;
    while (lo < hi) {
      std::size_t mid = (lo + hi) / 2;
      if (cp > r.u16(end_off + mid * 2)) lo = mid + 1;
      else hi = mid;
    }
    if (lo >= seg) return 0;
    std::uint16_t start = r.u16(start_off + lo * 2);
    if (cp < start) return 0;
    std::int16_t delta = r.i16(delta_off + lo * 2);
    std::uint16_t ro = r.u16(range_off + lo * 2);
    std::uint32_t gid;
    if (ro == 0) {
      gid = (cp + delta) & 0xFFFF;
    } else {
      std::size_t addr = range_off + lo * 2 + ro + (cp - start) * 2;
      if (!r.ok(addr, 2)) return 0;
      std::uint16_t g = r.u16(addr);
      gid = g == 0 ? 0 : (g + delta) & 0xFFFF;
    }
    return gid < static_cast<std::uint32_t>(num_glyphs_)
               ? static_cast<std::uint16_t>(gid)
               : 0;
  }

  int advance_units(std::uint16_t gid) const {
    if (gid >= num_glyphs_) return 0;
    detail::Reader r{data_->data(), data_->size()};
    std::size_t idx = std::min<std::size_t>(gid, num_h_metrics_ - 1);
    std::size_t off = table_off(detail::make_tag("hmtx")) + idx * 4;
    if (!r.ok(off, 2)) return 0;
    return r.u16(off);
  }
  int left_side_bearing_units(std::uint16_t gid) const {
    if (gid >= num_glyphs_) return 0;
    detail::Reader r{data_->data(), data_->size()};
    std::size_t base = table_off(detail::make_tag("hmtx"));
    std::size_t off;
    if (gid < num_h_metrics_) off = base + gid * 4 + 2;
    else off = base + num_h_metrics_ * 4 + (gid - num_h_metrics_) * 2;
    if (!r.ok(off, 2)) return 0;
    return r.i16(off);
  }
  int kerning_units(std::uint16_t left, std::uint16_t right) const {
    auto it = kern_.find((static_cast<std::uint32_t>(left) << 16) | right);
    return it == kern_.end() ? 0 : it->second;
  }
  float advance_px(std::uint32_t cp, float font_size) const {
    if (upem_ <= 0 || !(font_size > 0)) return 0;
    return advance_units(glyph_id(cp)) * font_size / upem_;
  }

  // Flattened outline in font units. Empty outline (space) is
  // Ok. When width_units is given it receives the charstring
  // width for CFF fonts (nominal/default width logic applied)
  // or the hmtx advance for glyf fonts; layout should use
  // advance_units() either way.
  FontError outline(std::uint16_t gid, Outline& out,
                    float* width_units = nullptr) const {
    out = Outline{};
    if (width_units) *width_units = 0;
    if (cff_) {
      if (gid >= num_glyphs_) return FontError::GlyphOutOfRange;
      detail::Reader r{data_->data(), data_->size()};
      float width = 0;
      std::string detail_text;
      FontError err =
          detail::cff_outline(r, *cff_, gid, out, width, detail_text);
      if (err == FontError::Ok && width_units) *width_units = width;
      return err;
    }
    FontError err = outline_rec(gid, 0, 1, 0, 0, 1, 0, 0, out, true);
    if (err == FontError::Ok && width_units)
      *width_units = static_cast<float>(advance_units(gid));
    return err;
  }

 private:
  friend struct FontParser;
  std::shared_ptr<const std::vector<std::uint8_t>> data_;
  std::map<std::uint32_t, std::pair<std::size_t, std::size_t>> tables_;
  int upem_ = 0, num_glyphs_ = 0, num_h_metrics_ = 0;
  int ascender_ = 0, descender_ = 0, line_gap_ = 0;
  int index_to_loc_ = 0;
  std::size_t cmap_off_ = 0;
  int cmap_format_ = 0;
  std::string family_;
  bool has_gpos_ = false;
  std::map<std::uint32_t, std::int16_t> kern_;
  std::shared_ptr<const detail::CffData> cff_;  // null: glyf outlines

  std::size_t table_off(std::uint32_t tag) const {
    auto it = tables_.find(tag);
    return it == tables_.end() ? 0 : it->second.first;
  }
  std::size_t table_len(std::uint32_t tag) const {
    auto it = tables_.find(tag);
    return it == tables_.end() ? 0 : it->second.second;
  }

  FontError glyph_range(std::uint16_t gid, std::size_t& begin,
                        std::size_t& end) const {
    detail::Reader r{data_->data(), data_->size()};
    std::size_t loca = table_off(detail::make_tag("loca"));
    auto entry = [&](std::size_t i, std::size_t& v) -> bool {
      if (index_to_loc_ == 0) {
        if (!r.ok(loca + i * 2, 2)) return false;
        v = static_cast<std::size_t>(r.u16(loca + i * 2)) * 2;
      } else {
        if (!r.ok(loca + i * 4, 4)) return false;
        v = r.u32(loca + i * 4);
      }
      return true;
    };
    std::size_t b = 0, e = 0;
    if (!entry(gid, b) || !entry(gid + 1, e)) return FontError::BadGlyphData;
    std::size_t glyf = table_off(detail::make_tag("glyf"));
    std::size_t glyf_len = table_len(detail::make_tag("glyf"));
    if (b > e || e > glyf_len) return FontError::BadGlyphData;
    begin = glyf + b;
    end = glyf + e;
    return FontError::Ok;
  }

  // Transform: x' = a*x + b*y + dx ; y' = c*x + d*y + dy
  FontError outline_rec(std::uint16_t gid, int depth, float a, float b,
                        float c, float d, float dx, float dy, Outline& out,
                        bool top) const {
    if (gid >= num_glyphs_) return FontError::GlyphOutOfRange;
    if (depth > 4) return FontError::CompositeTooDeep;
    std::size_t begin = 0, end = 0;
    FontError err = glyph_range(gid, begin, end);
    if (err != FontError::Ok) return err;
    if (begin == end) return FontError::Ok;  // empty glyph (space)
    detail::Reader r{data_->data(), data_->size()};
    if (!r.ok(begin, 10) || end - begin < 10) return FontError::BadGlyphData;
    std::int16_t n_contours = r.i16(begin);
    if (top) {
      // Header bbox is untransformed at top level; recomputed below
      // from points anyway, so only used as a sanity cross-check.
      out.x_min = r.i16(begin + 2);
      out.y_min = r.i16(begin + 4);
      out.x_max = r.i16(begin + 6);
      out.y_max = r.i16(begin + 8);
    }
    if (n_contours >= 0)
      return simple_outline(begin, end, n_contours, a, b, c, d, dx, dy, out);
    // Composite.
    std::size_t p = begin + 10;
    bool more = true;
    while (more) {
      if (!r.ok(p, 4) || p + 4 > end) return FontError::BadGlyphData;
      std::uint16_t flags = r.u16(p);
      std::uint16_t comp = r.u16(p + 2);
      p += 4;
      float arg1 = 0, arg2 = 0;
      bool args_are_xy = (flags & 0x0002) != 0;
      if (flags & 0x0001) {  // ARG_1_AND_2_ARE_WORDS
        if (!r.ok(p, 4) || p + 4 > end) return FontError::BadGlyphData;
        arg1 = r.i16(p);
        arg2 = r.i16(p + 2);
        p += 4;
      } else {
        if (!r.ok(p, 2) || p + 2 > end) return FontError::BadGlyphData;
        arg1 = static_cast<std::int8_t>(r.d[p]);
        arg2 = static_cast<std::int8_t>(r.d[p + 1]);
        p += 2;
      }
      if (!args_are_xy) return FontError::PointMatchUnsupported;
      float ca = 1, cb = 0, cc = 0, cd = 1;
      auto f2dot14 = [&](std::size_t off) {
        return r.i16(off) / 16384.0f;
      };
      if (flags & 0x0008) {  // WE_HAVE_A_SCALE
        if (!r.ok(p, 2) || p + 2 > end) return FontError::BadGlyphData;
        ca = cd = f2dot14(p);
        p += 2;
      } else if (flags & 0x0040) {  // X_AND_Y_SCALE
        if (!r.ok(p, 4) || p + 4 > end) return FontError::BadGlyphData;
        ca = f2dot14(p);
        cd = f2dot14(p + 2);
        p += 4;
      } else if (flags & 0x0080) {  // TWO_BY_TWO
        if (!r.ok(p, 8) || p + 8 > end) return FontError::BadGlyphData;
        ca = f2dot14(p);
        cb = f2dot14(p + 2);
        cc = f2dot14(p + 4);
        cd = f2dot14(p + 6);
        p += 8;
      }
      // Compose: outer ∘ component, offset in outer space.
      float na = a * ca + b * cc, nb = a * cb + b * cd;
      float nc = c * ca + d * cc, nd = c * cb + d * cd;
      float ndx = a * arg1 + b * arg2 + dx;
      float ndy = c * arg1 + d * arg2 + dy;
      err = outline_rec(comp, depth + 1, na, nb, nc, nd, ndx, ndy, out,
                        false);
      if (err != FontError::Ok) return err;
      more = (flags & 0x0020) != 0;  // MORE_COMPONENTS
    }
    if (top) recompute_bbox(out);
    return FontError::Ok;
  }

  static void recompute_bbox(Outline& out) {
    bool first = true;
    for (const auto& ct : out.contours)
      for (PointF pt : ct.points) {
        if (first) {
          out.x_min = out.x_max = pt.x;
          out.y_min = out.y_max = pt.y;
          first = false;
        } else {
          out.x_min = std::min(out.x_min, pt.x);
          out.x_max = std::max(out.x_max, pt.x);
          out.y_min = std::min(out.y_min, pt.y);
          out.y_max = std::max(out.y_max, pt.y);
        }
      }
    if (first) out.x_min = out.y_min = out.x_max = out.y_max = 0;
  }

  FontError simple_outline(std::size_t begin, std::size_t end,
                           int n_contours, float a, float b, float c,
                           float d, float dx, float dy, Outline& out) const {
    detail::Reader r{data_->data(), data_->size()};
    std::size_t p = begin + 10;
    if (n_contours == 0) return FontError::Ok;
    if (!r.ok(p, static_cast<std::size_t>(n_contours) * 2 + 2) ||
        p + n_contours * 2 + 2 > end)
      return FontError::BadGlyphData;
    std::vector<int> end_pts(n_contours);
    for (int i = 0; i < n_contours; ++i) end_pts[i] = r.u16(p + i * 2);
    p += n_contours * 2;
    int n_points = end_pts.back() + 1;
    if (n_points <= 0 || n_points > 100000) return FontError::BadGlyphData;
    for (int i = 1; i < n_contours; ++i)
      if (end_pts[i] <= end_pts[i - 1]) return FontError::BadGlyphData;
    std::uint16_t instr_len = r.u16(p);
    p += 2 + instr_len;  // hinting bytecode: skipped, never executed
    if (p > end) return FontError::BadGlyphData;
    std::vector<std::uint8_t> flags;
    flags.reserve(n_points);
    while (static_cast<int>(flags.size()) < n_points) {
      if (p >= end) return FontError::BadGlyphData;
      std::uint8_t f = r.d[p++];
      flags.push_back(f);
      if (f & 0x08) {  // REPEAT
        if (p >= end) return FontError::BadGlyphData;
        int rep = r.d[p++];
        for (int i = 0; i < rep; ++i) flags.push_back(f);
      }
    }
    if (static_cast<int>(flags.size()) != n_points)
      return FontError::BadGlyphData;
    std::vector<float> xs(n_points), ys(n_points);
    float x = 0;
    for (int i = 0; i < n_points; ++i) {
      std::uint8_t f = flags[i];
      if (f & 0x02) {  // x-short
        if (p >= end) return FontError::BadGlyphData;
        int v = r.d[p++];
        x += (f & 0x10) ? v : -v;
      } else if (!(f & 0x10)) {  // x delta int16
        if (!r.ok(p, 2) || p + 2 > end) return FontError::BadGlyphData;
        x += r.i16(p);
        p += 2;
      }
      xs[i] = x;
    }
    float y = 0;
    for (int i = 0; i < n_points; ++i) {
      std::uint8_t f = flags[i];
      if (f & 0x04) {  // y-short
        if (p >= end) return FontError::BadGlyphData;
        int v = r.d[p++];
        y += (f & 0x20) ? v : -v;
      } else if (!(f & 0x20)) {
        if (!r.ok(p, 2) || p + 2 > end) return FontError::BadGlyphData;
        y += r.i16(p);
        p += 2;
      }
      ys[i] = y;
    }
    auto xf = [&](float px, float py) {
      return PointF{a * px + b * py + dx, c * px + d * py + dy};
    };
    int start = 0;
    for (int ci = 0; ci < n_contours; ++ci) {
      int cnt = end_pts[ci] - start + 1;
      std::vector<PointF> pts;
      std::vector<bool> on;
      for (int i = 0; i < cnt; ++i) {
        pts.push_back(xf(xs[start + i], ys[start + i]));
        on.push_back((flags[start + i] & 0x01) != 0);
      }
      Contour contour;
      flatten_contour(pts, on, contour.points);
      if (contour.points.size() >= 2) out.contours.push_back(std::move(contour));
      start = end_pts[ci] + 1;
    }
    recompute_bbox(out);
    return FontError::Ok;
  }

  // Quadratic contour -> polyline with implied on-curve midpoints.
  static void flatten_contour(const std::vector<PointF>& pts,
                              const std::vector<bool>& on,
                              std::vector<PointF>& out) {
    int n = static_cast<int>(pts.size());
    if (n == 0) return;
    auto mid = [](PointF p, PointF q) {
      return PointF{(p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f};
    };
    // Establish start on-curve point and rotation.
    PointF start_pt;
    int start_idx;
    if (on[0]) {
      start_pt = pts[0];
      start_idx = 1;
    } else if (on[n - 1]) {
      start_pt = pts[n - 1];
      start_idx = 0;
    } else {
      start_pt = mid(pts[n - 1], pts[0]);
      start_idx = 0;
    }
    out.push_back(start_pt);
    PointF cur = start_pt;
    std::optional<PointF> ctrl;
    for (int k = 0; k < n; ++k) {
      int i = (start_idx + k) % n;
      if (on[i]) {
        if (ctrl) {
          subdivide(cur, *ctrl, pts[i], out, 0);
          ctrl.reset();
        } else if (!(pts[i].x == cur.x && pts[i].y == cur.y)) {
          out.push_back(pts[i]);
        }
        cur = pts[i];
      } else {
        if (ctrl) {
          PointF implied = mid(*ctrl, pts[i]);
          subdivide(cur, *ctrl, implied, out, 0);
          cur = implied;
        }
        ctrl = pts[i];
      }
    }
    if (ctrl) subdivide(cur, *ctrl, start_pt, out, 0);
    if (out.size() > 1 && out.back().x == out.front().x &&
        out.back().y == out.front().y)
      out.pop_back();
  }
  static void subdivide(PointF p0, PointF p1, PointF p2,
                        std::vector<PointF>& out, int depth) {
    // Flatness: distance of control point from chord.
    float mx = (p0.x + p2.x) * 0.5f, my = (p0.y + p2.y) * 0.5f;
    float qx = (mx + p1.x) * 0.5f, qy = (my + p1.y) * 0.5f;
    float dev = std::hypot(qx - mx, qy - my);
    if (depth >= 10 || dev < 0.5f) {  // 0.5 font-unit tolerance
      out.push_back(p2);
      return;
    }
    PointF a{(p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f};
    PointF b{(p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f};
    PointF m{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f};
    subdivide(p0, a, m, out, depth + 1);
    subdivide(m, b, p2, out, depth + 1);
  }
};

struct ParseResult {
  std::optional<Font> font;
  FontError error = FontError::Ok;
  std::string detail;  // e.g. missing table tag
  bool ok() const { return font.has_value(); }
};

struct FontParser {
  static ParseResult parse(std::vector<std::uint8_t> bytes,
                           std::size_t ttc_index = 0) {
    ParseResult res;
    auto fail = [&](FontError e, std::string d = "") {
      res.error = e;
      res.detail = std::move(d);
      return res;
    };
    if (bytes.size() < 12) return fail(FontError::Truncated);
    detail::Reader r{bytes.data(), bytes.size()};
    std::size_t base = 0;
    std::uint32_t version = r.u32(0);
    if (version == detail::make_tag("ttcf")) {
      if (!r.ok(0, 12)) return fail(FontError::Truncated);
      std::uint32_t num = r.u32(8);
      if (ttc_index >= num) return fail(FontError::TtcIndexOutOfRange);
      if (!r.ok(12 + ttc_index * 4, 4)) return fail(FontError::Truncated);
      base = r.u32(12 + ttc_index * 4);
      if (!r.ok(base, 12)) return fail(FontError::Truncated);
      version = r.u32(base);
    }
    bool is_otto = version == detail::make_tag("OTTO");
    if (!is_otto && version != 0x00010000 &&
        version != detail::make_tag("true"))
      return fail(FontError::BadSfntVersion);
    std::uint16_t num_tables = r.u16(base + 4);
    if (!r.ok(base + 12, static_cast<std::size_t>(num_tables) * 16))
      return fail(FontError::Truncated);
    Font font;
    for (int i = 0; i < num_tables; ++i) {
      std::size_t rec = base + 12 + i * 16;
      std::uint32_t tag = r.tag(rec);
      std::size_t off = r.u32(rec + 8);
      std::size_t len = r.u32(rec + 12);
      if (!r.ok(off, len))
        return fail(FontError::TableOutOfBounds, detail::tag_string(tag));
      font.tables_[tag] = {off, len};
    }
    for (const char* req : {"head", "maxp", "hhea", "hmtx", "cmap"}) {
      if (!font.tables_.count(detail::make_tag(req)))
        return fail(FontError::MissingTable, req);
    }
    bool has_cff = font.tables_.count(detail::make_tag("CFF ")) > 0;
    if (is_otto && !has_cff) {
      if (font.tables_.count(detail::make_tag("CFF2")))
        return fail(FontError::CffUnsupported, "CFF2");
      return fail(FontError::MissingTable, "CFF ");
    }
    if (!is_otto) {
      for (const char* req : {"loca", "glyf"}) {
        if (!font.tables_.count(detail::make_tag(req)))
          return fail(FontError::MissingTable, req);
      }
    }
    std::size_t head = font.table_off(detail::make_tag("head"));
    if (font.table_len(detail::make_tag("head")) < 54)
      return fail(FontError::Truncated, "head");
    if (r.u32(head + 12) != 0x5F0F3CF5u) return fail(FontError::BadHeadMagic);
    font.upem_ = r.u16(head + 18);
    if (font.upem_ < 16 || font.upem_ > 16384)
      return fail(FontError::BadUnitsPerEm);
    font.index_to_loc_ = r.i16(head + 50);
    if (!is_otto && font.index_to_loc_ != 0 && font.index_to_loc_ != 1)
      return fail(FontError::BadGlyphData, "indexToLocFormat");
    std::size_t maxp = font.table_off(detail::make_tag("maxp"));
    if (font.table_len(detail::make_tag("maxp")) < 6)
      return fail(FontError::Truncated, "maxp");
    font.num_glyphs_ = r.u16(maxp + 4);
    if (font.num_glyphs_ <= 0) return fail(FontError::BadGlyphCount);
    std::size_t hhea = font.table_off(detail::make_tag("hhea"));
    if (font.table_len(detail::make_tag("hhea")) < 36)
      return fail(FontError::Truncated, "hhea");
    font.ascender_ = r.i16(hhea + 4);
    font.descender_ = r.i16(hhea + 6);
    font.line_gap_ = r.i16(hhea + 8);
    font.num_h_metrics_ = r.u16(hhea + 34);
    if (font.num_h_metrics_ <= 0 || font.num_h_metrics_ > font.num_glyphs_)
      return fail(FontError::BadGlyphCount, "numberOfHMetrics");
    font.has_gpos_ = font.tables_.count(detail::make_tag("GPOS")) > 0;

    // cmap: prefer (3,10) fmt12, then any fmt12, then fmt4 unicode.
    std::size_t cmap = font.table_off(detail::make_tag("cmap"));
    std::size_t cmap_len = font.table_len(detail::make_tag("cmap"));
    if (cmap_len < 4) return fail(FontError::Truncated, "cmap");
    std::uint16_t n_sub = r.u16(cmap + 2);
    if (!r.ok(cmap + 4, static_cast<std::size_t>(n_sub) * 8))
      return fail(FontError::Truncated, "cmap records");
    int best_score = -1;
    for (int i = 0; i < n_sub; ++i) {
      std::size_t rec = cmap + 4 + i * 8;
      std::uint16_t platform = r.u16(rec);
      std::uint16_t encoding = r.u16(rec + 2);
      std::size_t sub = cmap + r.u32(rec + 4);
      if (!r.ok(sub, 2)) continue;
      std::uint16_t format = r.u16(sub);
      if (format != 4 && format != 12) continue;
      bool unicode = platform == 0 || (platform == 3 &&
                                       (encoding == 1 || encoding == 10));
      if (!unicode) continue;
      int score = (format == 12 ? 4 : 0) +
                  (platform == 3 && encoding == 10 ? 2 : 0) +
                  (platform == 0 ? 1 : 0);
      if (score > best_score) {
        best_score = score;
        font.cmap_off_ = sub;
        font.cmap_format_ = format;
      }
    }
    if (best_score < 0) return fail(FontError::NoUnicodeCmap);

    // name: family (nameID 1), prefer Windows UTF-16BE, else Mac ASCII.
    if (font.tables_.count(detail::make_tag("name"))) {
      std::size_t name = font.table_off(detail::make_tag("name"));
      std::size_t name_len = font.table_len(detail::make_tag("name"));
      if (name_len >= 6 && r.ok(name, 6)) {
        std::uint16_t count = r.u16(name + 2);
        std::size_t storage = name + r.u16(name + 4);
        std::string mac;
        for (int i = 0; i < count; ++i) {
          std::size_t rec = name + 6 + i * 12;
          if (!r.ok(rec, 12) || rec + 12 > name + name_len) break;
          std::uint16_t platform = r.u16(rec);
          std::uint16_t name_id = r.u16(rec + 6);
          std::uint16_t len = r.u16(rec + 8);
          std::size_t off = storage + r.u16(rec + 10);
          if (name_id != 1 || !r.ok(off, len)) continue;
          if (platform == 3 || platform == 0) {
            std::string s;
            for (std::size_t k = 0; k + 1 < len; k += 2) {
              std::uint16_t ch = r.u16(off + k);
              s += ch < 128 ? static_cast<char>(ch) : '?';
            }
            if (!s.empty()) { font.family_ = s; break; }
          } else if (platform == 1 && mac.empty()) {
            mac.assign(reinterpret_cast<const char*>(r.d + off), len);
          }
        }
        if (font.family_.empty()) font.family_ = mac;
      }
    }

    // kern format 0 subtables (horizontal only).
    if (font.tables_.count(detail::make_tag("kern"))) {
      std::size_t kern = font.table_off(detail::make_tag("kern"));
      std::size_t kern_len = font.table_len(detail::make_tag("kern"));
      if (kern_len >= 4 && r.ok(kern, 4)) {
        std::uint16_t n_tables = r.u16(kern + 2);
        std::size_t p = kern + 4;
        for (int i = 0; i < n_tables; ++i) {
          if (!r.ok(p, 6) || p + 6 > kern + kern_len)
            return fail(FontError::BadKernData);
          std::uint16_t sub_len = r.u16(p + 2);
          std::uint16_t coverage = r.u16(p + 4);
          std::uint16_t format = coverage >> 8;
          bool horizontal = (coverage & 0x0001) != 0;
          if (sub_len < 6 || p + sub_len > kern + kern_len)
            return fail(FontError::BadKernData);
          if (format == 0 && horizontal && sub_len >= 14) {
            std::uint16_t pairs = r.u16(p + 6);
            if (14 + static_cast<std::size_t>(pairs) * 6 > sub_len)
              return fail(FontError::BadKernData);
            for (int k = 0; k < pairs; ++k) {
              std::size_t rec = p + 14 + k * 6;
              std::uint32_t key =
                  (static_cast<std::uint32_t>(r.u16(rec)) << 16) |
                  r.u16(rec + 2);
              font.kern_[key] = r.i16(rec + 4);
            }
          }
          p += sub_len;
        }
      }
    }

    if (is_otto) {
      std::size_t cff_off = font.table_off(detail::make_tag("CFF "));
      std::size_t cff_len = font.table_len(detail::make_tag("CFF "));
      detail::CffParseOut cff = detail::cff_parse(
          r, cff_off, cff_len, font.num_glyphs_, font.upem_);
      if (cff.error != FontError::Ok) return fail(cff.error, cff.detail);
      font.cff_ = std::move(cff.data);
    }

    font.data_ =
        std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes));
    res.font = std::move(font);
    return res;
  }
};

// ------------------------------------------------------------- raster
struct GlyphBitmap {
  int width = 0, height = 0;
  int bearing_x = 0;  // px from pen x to bitmap left
  int bearing_y = 0;  // px from baseline up to bitmap top
  float advance_px = 0;
  std::vector<std::uint8_t> coverage;  // row-major, top row first
  bool empty() const { return width <= 0 || height <= 0; }
};

namespace detail {
struct Edge {
  float x0, y0, x1, y1;
};
inline std::vector<Edge> outline_edges(const Outline& o, float scale) {
  std::vector<Edge> edges;
  for (const auto& ct : o.contours) {
    std::size_t n = ct.points.size();
    for (std::size_t i = 0; i < n; ++i) {
      PointF p = ct.points[i], q = ct.points[(i + 1) % n];
      edges.push_back({p.x * scale, p.y * scale, q.x * scale, q.y * scale});
    }
  }
  return edges;
}
inline int winding_number(const std::vector<Edge>& edges, float x, float y) {
  int wn = 0;
  for (const Edge& e : edges) {
    if (e.y0 <= y) {
      if (e.y1 > y) {
        float cross = (e.x1 - e.x0) * (y - e.y0) - (x - e.x0) * (e.y1 - e.y0);
        if (cross > 0) ++wn;
      }
    } else {
      if (e.y1 <= y) {
        float cross = (e.x1 - e.x0) * (y - e.y0) - (x - e.x0) * (e.y1 - e.y0);
        if (cross < 0) --wn;
      }
    }
  }
  return wn;
}
}  // namespace detail

// Coverage raster at px_size (em size in px). Supersample grid per
// axis (1..8). Bitmap origin: bearing_x from pen, bearing_y above
// baseline. Empty glyph -> empty bitmap with advance set.
inline GlyphBitmap rasterize_glyph(const Font& font, std::uint16_t gid,
                                   float px_size, int supersample = 4) {
  GlyphBitmap bmp;
  if (font.units_per_em() <= 0 || !(px_size > 0)) return bmp;
  float scale = px_size / font.units_per_em();
  bmp.advance_px = font.advance_units(gid) * scale;
  Outline o;
  if (font.outline(gid, o) != FontError::Ok || o.empty()) return bmp;
  int ss = std::clamp(supersample, 1, 8);
  int x0 = static_cast<int>(std::floor(o.x_min * scale));
  int x1 = static_cast<int>(std::ceil(o.x_max * scale));
  int y_top = static_cast<int>(std::ceil(o.y_max * scale));
  int y_bot = static_cast<int>(std::floor(o.y_min * scale));
  bmp.width = std::max(0, x1 - x0);
  bmp.height = std::max(0, y_top - y_bot);
  bmp.bearing_x = x0;
  bmp.bearing_y = y_top;
  if (bmp.empty()) return bmp;
  bmp.coverage.assign(static_cast<std::size_t>(bmp.width) * bmp.height, 0);
  auto edges = detail::outline_edges(o, scale);
  std::vector<std::pair<float, int>> crossings;
  for (int row = 0; row < bmp.height; ++row) {
    for (int sy = 0; sy < ss; ++sy) {
      // Sample y in glyph space (y-up), pixel row from top.
      float y = (y_top - row) - (sy + 0.5f) / ss;
      crossings.clear();
      for (const auto& e : edges) {
        if (e.y0 == e.y1) continue;
        float lo = std::min(e.y0, e.y1), hi = std::max(e.y0, e.y1);
        if (y < lo || y >= hi) continue;
        float t = (y - e.y0) / (e.y1 - e.y0);
        float x = e.x0 + t * (e.x1 - e.x0);
        int dir = e.y1 > e.y0 ? 1 : -1;
        crossings.push_back({x, dir});
      }
      std::sort(crossings.begin(), crossings.end());
      int winding = 0;
      std::size_t ci = 0;
      for (int col = 0; col < bmp.width; ++col) {
        for (int sx = 0; sx < ss; ++sx) {
          float x = (x0 + col) + (sx + 0.5f) / ss;
          while (ci < crossings.size() && crossings[ci].first <= x) {
            winding += crossings[ci].second;
            ++ci;
          }
          if (winding != 0) {
            std::uint8_t& c =
                bmp.coverage[static_cast<std::size_t>(row) * bmp.width + col];
            int v = c + 255 / (ss * ss) + (255 % (ss * ss) ? 1 : 0);
            c = static_cast<std::uint8_t>(std::min(255, v));
          }
        }
      }
    }
  }
  return bmp;
}

// Signed distance field glyph: value 128 ~= outline edge,
// >128 inside, <128 outside, spread_px maps to [0,255] ramp.
// Bitmap padded by spread_px on every side.
inline GlyphBitmap sdf_glyph(const Font& font, std::uint16_t gid,
                             float px_size, int spread_px = 4) {
  GlyphBitmap bmp;
  if (font.units_per_em() <= 0 || !(px_size > 0) || spread_px <= 0)
    return bmp;
  float scale = px_size / font.units_per_em();
  bmp.advance_px = font.advance_units(gid) * scale;
  Outline o;
  if (font.outline(gid, o) != FontError::Ok || o.empty()) return bmp;
  int x0 = static_cast<int>(std::floor(o.x_min * scale)) - spread_px;
  int x1 = static_cast<int>(std::ceil(o.x_max * scale)) + spread_px;
  int y_top = static_cast<int>(std::ceil(o.y_max * scale)) + spread_px;
  int y_bot = static_cast<int>(std::floor(o.y_min * scale)) - spread_px;
  bmp.width = std::max(0, x1 - x0);
  bmp.height = std::max(0, y_top - y_bot);
  bmp.bearing_x = x0;
  bmp.bearing_y = y_top;
  if (bmp.empty()) return bmp;
  bmp.coverage.assign(static_cast<std::size_t>(bmp.width) * bmp.height, 0);
  auto edges = detail::outline_edges(o, scale);
  auto seg_dist = [](float px, float py, const detail::Edge& e) {
    float dx = e.x1 - e.x0, dy = e.y1 - e.y0;
    float len2 = dx * dx + dy * dy;
    float t = len2 > 0 ? ((px - e.x0) * dx + (py - e.y0) * dy) / len2 : 0;
    t = std::clamp(t, 0.0f, 1.0f);
    return std::hypot(px - (e.x0 + t * dx), py - (e.y0 + t * dy));
  };
  for (int row = 0; row < bmp.height; ++row) {
    float y = (y_top - row) - 0.5f;
    for (int col = 0; col < bmp.width; ++col) {
      float x = (x0 + col) + 0.5f;
      float dist = 1e30f;
      for (const auto& e : edges) dist = std::min(dist, seg_dist(x, y, e));
      bool inside = detail::winding_number(edges, x, y) != 0;
      float signed_dist = inside ? dist : -dist;
      float v = 0.5f + signed_dist / (2.0f * spread_px);
      bmp.coverage[static_cast<std::size_t>(row) * bmp.width + col] =
          static_cast<std::uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f);
    }
  }
  return bmp;
}

// ------------------------------------------------------------- atlas
struct AtlasRect {
  int x = 0, y = 0, w = 0, h = 0;
};
struct PackResult {
  std::vector<AtlasRect> rects;  // parallel to input sizes
  int used_height = 0;
  bool ok = false;  // false: some rect wider than atlas
};

// Skyline bottom-left packing. Padding included in footprint so
// neighbouring glyphs never bleed into each other.
inline PackResult pack_skyline(
    const std::vector<std::pair<int, int>>& sizes, int atlas_width,
    int padding = 1) {
  PackResult res;
  res.rects.assign(sizes.size(), {});
  if (atlas_width <= 0) return res;
  struct Node { int x, y, w; };
  std::vector<Node> sky{{0, 0, atlas_width}};
  auto sky_height = [&](int x, int w, int& y_out) -> bool {
    int y = 0, remaining = w, cx = x;
    for (const Node& nd : sky) {
      if (nd.x + nd.w <= cx) continue;
      if (nd.x >= x + w) break;
      y = std::max(y, nd.y);
      remaining -= std::min(nd.x + nd.w, x + w) - std::max(nd.x, cx);
      cx = nd.x + nd.w;
      if (remaining <= 0) break;
    }
    y_out = y;
    return remaining <= 0;
  };
  res.ok = true;
  for (std::size_t i = 0; i < sizes.size(); ++i) {
    int w = sizes[i].first + padding * 2;
    int h = sizes[i].second + padding * 2;
    if (sizes[i].first <= 0 || sizes[i].second <= 0) {
      res.rects[i] = {0, 0, 0, 0};
      continue;
    }
    if (w > atlas_width) { res.ok = false; continue; }
    int best_x = -1, best_y = 0, best_waste = 0;
    for (const Node& nd : sky) {
      int x = nd.x;
      if (x + w > atlas_width) continue;
      int y = 0;
      if (!sky_height(x, w, y)) continue;
      int waste = y;  // lowest placement wins; ties: leftmost
      if (best_x < 0 || y < best_y || (y == best_y && waste < best_waste)) {
        best_x = x; best_y = y; best_waste = waste;
      }
    }
    if (best_x < 0) { res.ok = false; continue; }
    res.rects[i] = {best_x + padding, best_y + padding, sizes[i].first,
                    sizes[i].second};
    res.used_height = std::max(res.used_height, best_y + h);
    // Insert raised segment, then merge/prune skyline.
    std::vector<Node> next;
    int nx0 = best_x, nx1 = best_x + w, ny = best_y + h;
    for (const Node& nd : sky) {
      int a = nd.x, b = nd.x + nd.w;
      if (b <= nx0 || a >= nx1) { next.push_back(nd); continue; }
      if (a < nx0) next.push_back({a, nd.y, nx0 - a});
      if (b > nx1) next.push_back({nx1, nd.y, b - nx1});
    }
    next.push_back({nx0, ny, w});
    std::sort(next.begin(), next.end(),
              [](const Node& p, const Node& q) { return p.x < q.x; });
    sky.clear();
    for (const Node& nd : next) {
      if (nd.w <= 0) continue;
      if (!sky.empty() && sky.back().y == nd.y &&
          sky.back().x + sky.back().w == nd.x)
        sky.back().w += nd.w;
      else
        sky.push_back(nd);
    }
  }
  return res;
}

struct AtlasEntry {
  AtlasRect rect;
  int bearing_x = 0, bearing_y = 0;
  float advance_px = 0;
  bool missing = false;  // codepoint unmapped, .notdef substituted
};
struct GlyphAtlas {
  int width = 0, height = 0;
  std::vector<std::uint8_t> pixels;  // grayscale coverage/SDF
  std::map<std::uint32_t, AtlasEntry> entries;
  bool sdf = false;
  int spread_px = 0;
};

// Rasterize (or SDF) a codepoint set into one atlas page.
inline GlyphAtlas build_atlas(const Font& font,
                              const std::vector<std::uint32_t>& codepoints,
                              float px_size, int atlas_width = 512,
                              int padding = 1, int sdf_spread_px = 0) {
  GlyphAtlas atlas;
  atlas.width = atlas_width;
  atlas.sdf = sdf_spread_px > 0;
  atlas.spread_px = sdf_spread_px;
  std::vector<GlyphBitmap> bitmaps;
  std::vector<std::pair<int, int>> sizes;
  for (std::uint32_t cp : codepoints) {
    std::uint16_t gid = font.glyph_id(cp);
    GlyphBitmap bmp = atlas.sdf
                          ? sdf_glyph(font, gid, px_size, sdf_spread_px)
                          : rasterize_glyph(font, gid, px_size);
    sizes.push_back({bmp.width, bmp.height});
    bitmaps.push_back(std::move(bmp));
    AtlasEntry e;
    e.missing = gid == 0 && cp != 0;
    atlas.entries[cp] = e;
  }
  PackResult pack = pack_skyline(sizes, atlas_width, padding);
  atlas.height = pack.used_height;
  atlas.pixels.assign(
      static_cast<std::size_t>(atlas.width) * std::max(0, atlas.height), 0);
  for (std::size_t i = 0; i < codepoints.size(); ++i) {
    AtlasEntry& e = atlas.entries[codepoints[i]];
    e.rect = pack.rects[i];
    e.bearing_x = bitmaps[i].bearing_x;
    e.bearing_y = bitmaps[i].bearing_y;
    e.advance_px = bitmaps[i].advance_px;
    for (int row = 0; row < bitmaps[i].height; ++row)
      for (int col = 0; col < bitmaps[i].width; ++col)
        atlas.pixels[static_cast<std::size_t>(e.rect.y + row) * atlas.width +
                     e.rect.x + col] =
            bitmaps[i].coverage[static_cast<std::size_t>(row) *
                                    bitmaps[i].width +
                                col];
  }
  return atlas;
}

}  // namespace wf::font
