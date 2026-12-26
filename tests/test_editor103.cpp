// 103rd cut B group: CJK cmap really read +
// glyf raster pipeline + ImGui atlas merge data
// layer. Real system fonts are opened read-only
// in place (Noto Sans CJK TTC: SC face selected
// by name, cmap format 12, CFF outlines refused
// by name; DejaVu Sans: glyf outlines rasterised
// to alpha bitmaps, deterministic). Coverage
// derived from the real cmap feeds the cut-102
// packer; merge plan UVs validated and tamper-
// checked. Malformed synthetic fonts are named
// refusals, never crashes. Real window / GPU
// upload NOT_VERIFIED. Own main, single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Werror tests/test_editor103.cpp
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cjk103.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool file_exists(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return in.good();
}

namespace cjk = wf::editor::cjk103;
namespace cjk102 = wf::editor::cjk102;

// ---- synthetic font builder ---------------------
void put16(std::vector<std::uint8_t>* b, std::size_t at,
           std::uint16_t v) {
  (*b)[at] = static_cast<std::uint8_t>(v >> 8);
  (*b)[at + 1] = static_cast<std::uint8_t>(v);
}
void put32(std::vector<std::uint8_t>* b, std::size_t at,
           std::uint32_t v) {
  put16(b, at, static_cast<std::uint16_t>(v >> 16));
  put16(b, at + 2, static_cast<std::uint16_t>(v));
}
void app16(std::vector<std::uint8_t>* b, std::uint16_t v) {
  b->push_back(static_cast<std::uint8_t>(v >> 8));
  b->push_back(static_cast<std::uint8_t>(v));
}
void app32(std::vector<std::uint8_t>* b, std::uint32_t v) {
  app16(b, static_cast<std::uint16_t>(v >> 16));
  app16(b, static_cast<std::uint16_t>(v));
}

// Minimal sfnt: cmap + head + maxp.
std::vector<std::uint8_t> make_font(
    const std::vector<std::uint8_t>& cmap,
    std::uint16_t num_glyphs = 64) {
  std::vector<std::uint8_t> head(54, 0);
  put16(&head, 18, 1000);  // unitsPerEm
  std::vector<std::uint8_t> maxp(32, 0);
  put32(&maxp, 0, 0x00010000);
  put16(&maxp, 4, num_glyphs);
  struct T {
    const char* tag;
    const std::vector<std::uint8_t>* bytes;
  };
  const T tables[] = {{"cmap", &cmap},
                      {"head", &head},
                      {"maxp", &maxp}};
  std::vector<std::uint8_t> out(12 + 16 * 3, 0);
  put32(&out, 0, 0x00010000);
  put16(&out, 4, 3);
  std::size_t at = out.size();
  for (int i = 0; i < 3; ++i) {
    const std::size_t rec = 12 + 16 * i;
    for (int k = 0; k < 4; ++k) out[rec + k] = tables[i].tag[k];
    put32(&out, rec + 8, static_cast<std::uint32_t>(at));
    put32(&out, rec + 12,
          static_cast<std::uint32_t>(tables[i].bytes->size()));
    out.insert(out.end(), tables[i].bytes->begin(),
               tables[i].bytes->end());
    at += tables[i].bytes->size();
    while (out.size() % 4) out.push_back(0);
    at = out.size();
  }
  return out;
}

std::vector<std::uint8_t> cmap12(
    const std::vector<cjk::CmapGroup12>& groups) {
  std::vector<std::uint8_t> sub;
  app16(&sub, 12);
  app16(&sub, 0);
  app32(&sub, static_cast<std::uint32_t>(16 + 12 * groups.size()));
  app32(&sub, 0);
  app32(&sub, static_cast<std::uint32_t>(groups.size()));
  for (const auto& g : groups) {
    app32(&sub, g.first);
    app32(&sub, g.last);
    app32(&sub, g.first_glyph);
  }
  std::vector<std::uint8_t> cmap;
  app16(&cmap, 0);
  app16(&cmap, 1);
  app16(&cmap, 3);
  app16(&cmap, 10);
  app32(&cmap, 12);
  cmap.insert(cmap.end(), sub.begin(), sub.end());
  return cmap;
}

// Format 4: seg0 0x41-0x43 via glyph array
// {5,0,7}; seg1 0x61-0x62 via delta; sentinel.
std::vector<std::uint8_t> cmap4(bool sentinel = true) {
  const std::uint16_t seg = 3;
  std::vector<std::uint8_t> sub;
  app16(&sub, 4);
  const std::size_t len_at = sub.size();
  app16(&sub, 0);            // length, patched below
  app16(&sub, 0);            // language
  app16(&sub, seg * 2);      // segCountX2
  app16(&sub, 4);            // searchRange
  app16(&sub, 1);            // entrySelector
  app16(&sub, 2);            // rangeShift
  app16(&sub, 0x43);         // endCode[0]
  app16(&sub, 0x62);         // endCode[1]
  app16(&sub, sentinel ? 0xFFFF : 0xFFFE);
  app16(&sub, 0);            // reservedPad
  app16(&sub, 0x41);         // startCode[0]
  app16(&sub, 0x61);
  app16(&sub, sentinel ? 0xFFFF : 0xFFFE);
  app16(&sub, 0);            // idDelta[0]
  app16(&sub, static_cast<std::uint16_t>(10 - 0x61));
  app16(&sub, 1);            // idDelta sentinel
  // idRangeOffset[0]: from its own position to the
  // glyph array right after the three offsets.
  app16(&sub, 6);
  app16(&sub, 0);
  app16(&sub, 0);
  app16(&sub, 5);
  app16(&sub, 0);
  app16(&sub, 7);
  put16(&sub, len_at, static_cast<std::uint16_t>(sub.size()));
  std::vector<std::uint8_t> cmap;
  app16(&cmap, 0);
  app16(&cmap, 1);
  app16(&cmap, 3);
  app16(&cmap, 1);
  app32(&cmap, 12);
  cmap.insert(cmap.end(), sub.begin(), sub.end());
  return cmap;
}
}  // namespace

int main() {
  // Caliber constants.
  check(!cjk::kRealWindowVerified, "real window not verified");
  check(!cjk::kRealGpuVerified, "real gpu not verified");
  check(!cjk::kGpuUploadVerified, "gpu upload not verified");
  check(!cjk::kImGuiAtlasTouched, "imgui atlas untouched");
  check(!cjk::kFontCopied && !cjk::kFontRedistributed &&
            !cjk::kFontBundled,
        "font never copied/bundled/redistributed");
  check(cjk::kGlyfRasterPipeline && !cjk::kCffRasterPipeline,
        "glyf pipeline yes, cff pipeline no");

  // ---- synthetic cmap format 12 -----------------
  {
    auto font = cjk::parse_font_bytes(
        make_font(cmap12({{0x41, 0x5A, 1},
                          {0x4E00, 0x4E02, 30},
                          {0x20000, 0x20001, 40}})),
        "synthetic12");
    check(font.ok(), "synthetic fmt12 parses");
    check(font.cmap_format == 12, "fmt12 chosen");
    check(font.glyph_id(0x41) == 1, "fmt12 A glyph");
    check(font.glyph_id(0x5A) == 26, "fmt12 Z glyph");
    check(font.glyph_id(0x5B) == 0, "fmt12 unmapped zero");
    check(font.glyph_id(0x4E01) == 31, "fmt12 CJK glyph");
    check(font.glyph_id(0x20001) == 41, "fmt12 astral glyph");
    check(font.glyph_id(0x10FFFF) == 0, "fmt12 max unmapped");
    check(font.mapped_codepoints == 26 + 3 + 2,
          "fmt12 mapped count");
    check(font.coverage_ranges.size() == 3,
          "fmt12 coverage ranges derived");
    check(font.face_count == 1 &&
              font.face_selection == "only_face",
          "single face recorded");
    check(!font.checksums_verified, "checksums not verified");
  }
  // ---- synthetic cmap format 4 ------------------
  {
    auto font = cjk::parse_font_bytes(make_font(cmap4()),
                                      "synthetic4");
    check(font.ok(), "synthetic fmt4 parses");
    check(font.cmap_format == 4, "fmt4 chosen");
    check(font.glyph_id(0x41) == 5, "fmt4 glyph array A");
    check(font.glyph_id(0x42) == 0, "fmt4 glyph array hole");
    check(font.glyph_id(0x43) == 7, "fmt4 glyph array C");
    check(font.glyph_id(0x61) == 10, "fmt4 delta a");
    check(font.glyph_id(0x62) == 11, "fmt4 delta b");
    check(font.glyph_id(0x63) == 0, "fmt4 unmapped");
    check(font.glyph_id(0x4E00) == 0, "fmt4 no CJK");
    check(font.mapped_codepoints == 4, "fmt4 mapped count");
  }
  // ---- malformed inputs: named, no crash --------
  {
    check(contains(cjk::parse_font_bytes({}, "x").error,
                   "Cjk103Truncated"),
          "empty refused");
    check(contains(
              cjk::parse_font_bytes({1, 2, 3}, "x").error,
              "Cjk103Truncated"),
          "tiny refused");
    std::vector<std::uint8_t> bad(64, 0xAB);
    check(contains(cjk::parse_font_bytes(bad, "x").error,
                   "Cjk103BadSfntVersion"),
          "bad magic refused");
    std::vector<std::uint8_t> ttc(16, 0);
    ttc[0] = 't'; ttc[1] = 't'; ttc[2] = 'c'; ttc[3] = 'f';
    put32(&ttc, 8, 9999);
    check(contains(cjk::parse_font_bytes(ttc, "x").error,
                   "Cjk103TtcFaceCountInvalid"),
          "ttc huge face count refused");
    auto overlap = cjk::parse_font_bytes(
        make_font(cmap12({{0x41, 0x50, 1}, {0x50, 0x60, 20}})),
        "x");
    check(contains(overlap.error,
                   "Cjk103Cmap12GroupsOverlapOrUnsorted"),
          "overlapping groups refused");
    auto glyph_oob = cjk::parse_font_bytes(
        make_font(cmap12({{0x41, 0x50, 60}})), "x");
    check(contains(glyph_oob.error,
                   "Cjk103Cmap12GlyphOutOfRange"),
          "glyph beyond numGlyphs refused");
    auto range_bad = cjk::parse_font_bytes(
        make_font(cmap12({{0x50, 0x41, 1}})), "x");
    check(contains(range_bad.error,
                   "Cjk103Cmap12GroupRangeInvalid"),
          "inverted group refused");
    auto no_sentinel = cjk::parse_font_bytes(
        make_font(cmap4(false)), "x");
    check(contains(no_sentinel.error,
                   "Cjk103Cmap4MissingSentinel"),
          "fmt4 missing sentinel refused");
    auto good = make_font(cmap12({{0x41, 0x5A, 1}}));
    good.resize(good.size() / 2);
    check(!cjk::parse_font_bytes(good, "x").ok(),
          "truncated font refused");
    // Path policy.
    check(contains(cjk::open_system_font_readonly(
                       "relative/font.ttf")
                       .error,
                   "Cjk103FontPathNotAbsolute"),
          "relative path refused");
    check(contains(cjk::open_system_font_readonly(
                       "/home/someone/font.ttf")
                       .error,
                   "Cjk103FontPathPersonalDirectoryRefused"),
          "personal directory refused");
    check(contains(cjk::open_system_font_readonly(
                       "/usr/share/fonts/nope-missing.ttf")
                       .error,
                   "Cjk103FontOpenFailed"),
          "missing system font named");
  }

  // ---- real Noto Sans CJK (system, read-only) ---
  const char* kNoto =
      "/usr/share/fonts/opentype/noto/"
      "NotoSansCJK-Regular.ttc";
  if (!file_exists(kNoto)) {
    std::printf("SKIP real Noto CJK not present\n");
  } else {
    auto font = cjk::open_system_font_readonly(kNoto);
    check(font.ok(), "real Noto parses");
    std::printf("%s\n", cjk::describe_font(font).c_str());
    check(font.is_ttc && font.face_count >= 2,
          "Noto is TTC with faces");
    check(contains(font.family, "SC"),
          "SC face selected by name");
    check(font.face_selection ==
              "simplified_chinese_name_match",
          "face selection recorded");
    check(font.cmap_format == 12, "Noto cmap format 12");
    check(font.has_cff && !font.has_glyf,
          "Noto is CFF, no glyf (honest)");
    check(font.mapped_codepoints > 40000,
          "Noto mapped codepoints from real cmap");
    check(font.coverage_ranges.size() > 1024,
          "full cmap ranges exceed 102 packer cap");
    // Common hanzi really mapped.
    const std::uint32_t common[] = {
        0x4E2D, 0x6587, 0x7684, 0x4E00, 0x662F, 0x4E86,
        0x7F16, 0x8F91, 0x89C6, 0x56FE, 0x7A97, 0x53E3,
        0x6587, 0x4EF6, 0x5B57, 0x4F53, 0x56FE, 0x96C6};
    for (std::uint32_t cp : common)
      check(font.glyph_id(cp) != 0, "common hanzi mapped");
    check(font.glyph_id(0x41) != 0, "Latin A mapped");
    check(font.glyph_id(0x3042) != 0, "hiragana mapped");
    check(font.glyph_id(0xAC00) != 0, "hangul mapped");
    // Unassigned / cold codepoints really unmapped.
    check(font.glyph_id(0x9FFF) == 0, "U+9FFF unmapped");
    check(font.glyph_id(0xE000) == 0, "private use unmapped");
    check(font.glyph_id(0x10FFFF) == 0, "max cp unmapped");
    check(font.glyph_id(0x0378) == 0, "unassigned unmapped");
    check(font.advance_units(font.glyph_id(0x4E2D)) > 0,
          "hmtx advance read");
    // CFF raster refusal is named, not faked.
    auto bmp = cjk::rasterize_glyph(font, 0x4E2D, 26.0f);
    check(!bmp.ok() &&
              contains(bmp.error,
                       "Cjk103CffOutlineUnsupported"),
          "CJK CFF raster refused by name");
    check(contains(bmp.error, "cjk_pixels=NOT_VERIFIED"),
          "refusal carries NOT_VERIFIED");
    auto unmapped = cjk::rasterize_glyph(font, 0x9FFF, 26.0f);
    check(contains(unmapped.error, "Cjk103CodepointUnmapped"),
          "unmapped raster refused");

    // Real coverage feeds the 102 packer.
    auto requested = cjk102::default_requested_codepoints();
    auto requests =
        cjk102::requests_for_codepoints(requested);
    cjk102::AtlasParams params;
    auto plan = cjk::pack_with_real_cmap(font, requests,
                                         params);
    check(plan.ok(), "pack with real cmap ok");
    check(cjk102::validate_plan(plan).empty(),
          "real-cmap plan validates");
    std::printf("%s\n", cjk102::describe_plan(plan).c_str());
    check(plan.covered() > requested.size() * 9 / 10,
          "most default set really covered");
    bool missing_truly_unmapped = true;
    for (const auto& m : plan.missing)
      if (m.reason ==
              cjk102::MissingReason::NoGlyphCoverage &&
          font.glyph_id(m.codepoint) != 0)
        missing_truly_unmapped = false;
    check(missing_truly_unmapped,
          "every no-coverage missing is really unmapped");
    bool placed_truly_mapped = true;
    for (const auto& p : plan.placements)
      if (font.glyph_id(p.codepoint) == 0)
        placed_truly_mapped = false;
    check(placed_truly_mapped,
          "every placement really mapped");

    // Merge plan with real glyph ids.
    auto merge = cjk::build_merge_plan(plan, &font);
    check(merge.ok(), "merge plan builds");
    check(cjk::validate_merge_plan(merge).empty(),
          "merge plan validates");
    std::printf("%s\n",
                cjk::describe_merge_plan(merge).c_str());
    check(merge.entries.size() == plan.placements.size(),
          "merge entries match placements");
    bool entries_real = true;
    bool uv_ok = true;
    for (const auto& e : merge.entries) {
      if (e.glyph_id == 0 ||
          e.glyph_id != font.glyph_id(e.codepoint) ||
          e.advance_units < 0)  // U+302A.. zero-width is real
        entries_real = false;
      if (!(e.u0 >= 0 && e.u1 <= 1 && e.u1 > e.u0 &&
            e.v0 >= 0 && e.v1 <= 1 && e.v1 > e.v0))
        uv_ok = false;
    }
    check(entries_real, "merge glyph ids/advances real");
    check(uv_ok, "merge UVs in range");
    check(!merge.imgui_atlas_touched && !merge.gpu_upload &&
              !merge.real_window,
          "merge caliber flags false");
    check(merge.planned_steps.size() == 5,
          "planned steps listed, not run");
    // Tamper detection.
    auto tampered = merge;
    tampered.entries[0].u1 += 0.01f;
    check(contains(cjk::validate_merge_plan(tampered),
                   "Cjk103UvMismatch"),
          "tampered UV caught");
    tampered = merge;
    tampered.entries[1].custom_rect_index = 99;
    check(contains(cjk::validate_merge_plan(tampered),
                   "Cjk103CustomRectIndexNotSequential"),
          "tampered rect index caught");
    tampered = merge;
    tampered.gpu_upload = true;
    check(contains(cjk::validate_merge_plan(tampered),
                   "Cjk103CaliberFlagSet"),
          "caliber flag tamper caught");
    // Placed-but-unmapped refusal: pack authored
    // coverage incl. U+9FFF, merge against real font.
    auto authored = cjk102::pack_atlas(
        cjk102::requests_for_codepoints({0x4E2D, 0x9FFF}),
        params, {{0x4E00, 0x9FFF}});
    auto bad_merge = cjk::build_merge_plan(authored, &font);
    check(contains(bad_merge.error,
                   "Cjk103PlacedGlyphUnmappedInFont"),
          "placed unmapped glyph refused in merge");
  }

  // ---- real DejaVu glyf raster pipeline ---------
  const char* kDejaVu =
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
  if (!file_exists(kDejaVu)) {
    std::printf("SKIP real DejaVu not present\n");
  } else {
    auto font = cjk::open_system_font_readonly(kDejaVu);
    check(font.ok(), "real DejaVu parses");
    std::printf("%s\n", cjk::describe_font(font).c_str());
    check(font.has_glyf && !font.has_cff,
          "DejaVu has glyf");
    check(font.glyph_id(0x4E2D) == 0,
          "DejaVu does not cover CJK (honest)");
    for (std::uint32_t cp :
         {0x41u, 0x52u, 0x67u, 0xE9u, 0x30u}) {
      auto bmp = cjk::rasterize_glyph(font, cp, 32.0f);
      check(bmp.ok(), "glyf raster ok");
      check(bmp.width > 0 && bmp.height > 0,
            "bitmap has size");
      check(bmp.ink_pixels > 0, "bitmap has ink");
      check(bmp.alpha.size() ==
                static_cast<std::size_t>(bmp.width) *
                    bmp.height,
            "alpha buffer size matches");
      check(bmp.advance_px > 0, "advance px positive");
      std::printf("%s\n", cjk::describe_bitmap(bmp).c_str());
    }
    // Determinism: same glyph, same bytes.
    auto a1 = cjk::rasterize_glyph(font, 0x41, 32.0f);
    auto a2 = cjk::rasterize_glyph(font, 0x41, 32.0f);
    check(a1.alpha == a2.alpha &&
              a1.checksum == a2.checksum,
          "raster deterministic");
    // Anti-aliasing: some partial-coverage pixels.
    bool partial = false;
    for (std::uint8_t v : a1.alpha)
      if (v > 0 && v < 255) partial = true;
    check(partial, "coverage AA partial pixels exist");
    // Scale: bigger pixel size, more ink.
    auto big = cjk::rasterize_glyph(font, 0x41, 64.0f);
    check(big.ok() && big.ink_pixels > a1.ink_pixels,
          "larger size more ink");
    // Space: empty outline, still ok + advance.
    auto space = cjk::rasterize_glyph(font, 0x20, 32.0f);
    check(space.ok() && space.is_empty &&
              space.ink_pixels == 0 && space.advance_px > 0,
          "space empty with advance");
    // Refusals.
    check(contains(
              cjk::rasterize_glyph(font, 0x4E2D, 32.0f).error,
              "Cjk103CodepointUnmapped"),
          "CJK in DejaVu refused unmapped");
    check(contains(
              cjk::rasterize_glyph(font, 0x41, 2.0f).error,
              "Cjk103PixelSizeInvalid"),
          "tiny pixel size refused");
    check(contains(
              cjk::rasterize_glyph(font, 0x41, 9999.0f).error,
              "Cjk103PixelSizeInvalid"),
          "huge pixel size refused");
  }

  std::printf("editor103 checks=%d fail=%d "
              "real_window=NOT_VERIFIED "
              "gpu_upload=NOT_VERIFIED\n",
              g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
