// 113th cut B group: glyf outlines into the
// UiContext font atlas (editor_cjk113.h) -- the
// Windows YaHei / macOS PingFang route cut 112
// refused by name. Covers:
//   - outline-kind probe + route split on real
//     system faces (DejaVu/Liberation glyf, Noto
//     Sans CJK CFF), candidate-table hints for
//     the Windows/macOS/Linux walks;
//   - glyf simple + composite glyphs (classified
//     from the real glyf header) rasterised by
//     cut 103 and merged through the SAME cut-112
//     atlas core: custom rects, AddGlyph, lookup,
//     Alpha8/RGBA32 pixel-exact readback, hash
//     determinism, CalcTextSize advances;
//   - candidate walk with named attempts (absent
//     then glyf-opened; all-absent refusal);
//   - named refusals: malformed / truncated /
//     no-outline-table bytes, duplicate / ASCII /
//     above-BMP / empty / already-built / null /
//     unmapped (incl. a zh codepoint in the glyf
//     face), invalid codepoint, bad pixel size,
//     personal / relative font paths;
//   - UiContext itself on the routed opener:
//     init merges the full zh set, route named in
//     status, DPI rebuild re-merges;
//   - headless evidence: glyf glyph sheet drawn
//     through the ImGui text path on the merged
//     atlas + glyf atlas PNG, and the zh whole
//     window on the UiContext atlas.
// Honest gap: this host has no CJK glyf face
// (no WenQuanYi; DejaVu/Liberation carry no CJK),
// so glyf verification here is pipeline-level on
// non-CJK outlines. CJK pixels from a glyf face
// and real Windows YaHei / macOS PingFang zh
// rendering are NOT_VERIFIED, as are real
// window / click / GPU upload. A3 unauthorized
// (a3_online_authorized=false). Own main, single
// TU plus UiContext and vendored ImGui sources.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Werror tests/test_editor113.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance113-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk113.h"
#include "weftforge/editor/ui_context.h"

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
std::string utf8_of(std::uint32_t cp) {
  std::string out;
  if (cp < 0x80) {
    out += static_cast<char>(cp);
  } else if (cp < 0x800) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
  return out;
}

namespace c102 = wf::editor::cjk102;
namespace c112 = wf::editor::cjk112;
namespace c113 = wf::editor::cjk113;
namespace s111 = wf::editor::settings111;
namespace s110 = wf::editor::settings110;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

// Host glyf faces for the route probe (was Linux-
// only DejaVu/Liberation/Noto paths: reverify7
// editor113 on Windows). The CFF face exists on
// Linux hosts; elsewhere its absence must refuse
// by name, gap disclosed, never silently passed.
#if defined(_WIN32)
const char* kGlyfPath = "C:\\Windows\\Fonts\\arial.ttf";
const char* kGlyfFamily = "Arial";
const char* kGlyf2Path = "C:\\Windows\\Fonts\\times.ttf";
#elif defined(__APPLE__)
const char* kGlyfPath =
    "/System/Library/Fonts/Supplemental/Arial.ttf";
const char* kGlyfFamily = "Arial";
const char* kGlyf2Path =
    "/System/Library/Fonts/Supplemental/"
    "Times New Roman.ttf";
#else
const char* kGlyfPath =
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
const char* kGlyfFamily = "DejaVu";
const char* kGlyf2Path =
    "/usr/share/fonts/truetype/liberation/"
    "LiberationSans-Regular.ttf";
#endif
const char* kNotoCjkPath =
    "/usr/share/fonts/opentype/noto/"
    "NotoSansCJK-Regular.ttc";

c113::RoutedFont113 g_glyf;
std::vector<std::uint32_t> g_merge_set;
std::size_t g_simple_in_set = 0;
std::size_t g_composite_in_set = 0;

void test_flags_and_hints() {
  check(c113::kGlyfRouteIntoUiContextAtlas &&
            !c113::kRealWindowVerified &&
            !c113::kRealClickVerified &&
            !c113::kGpuUploadVerified &&
            !c113::kWinYaHeiZhVerified &&
            !c113::kMacPingFangZhVerified &&
            !c113::kCjkGlyfPixelsVerifiedOnThisHost &&
            !c113::kFontCopied && !c113::kFontBundled &&
            !c113::kA3Authorized &&
            !c113::kBeyondUeClaimed,
        "113 honesty flags");

  const auto win = c102::system_font_candidates(
      c102::FontPlatform::Windows);
  check(!win.empty() &&
            contains(win[0].path, "msyh.ttc") &&
            win[0].family == "Microsoft YaHei",
        "windows walk starts at YaHei");
  bool win_glyf = !win.empty();
  for (const c102::FontCandidate& c : win)
    if (c113::expected_outline_hint113(c) !=
        c113::OutlineKind113::Glyf)
      win_glyf = false;
  check(win_glyf, "windows candidates hint glyf route");

  const auto mac = c102::system_font_candidates(
      c102::FontPlatform::MacOS);
  check(!mac.empty() &&
            contains(mac[0].path, "PingFang.ttc"),
        "macos walk starts at PingFang");
  bool mac_glyf = !mac.empty();
  for (const c102::FontCandidate& c : mac)
    if (c113::expected_outline_hint113(c) !=
        c113::OutlineKind113::Glyf)
      mac_glyf = false;
  check(mac_glyf, "macos candidates hint glyf route");

  const auto linux = c102::system_font_candidates(
      c102::FontPlatform::Linux);
  bool noto_cff = false;
  bool wqy_glyf = false;
  for (const c102::FontCandidate& c : linux) {
    if (contains(c.path, "NotoSansCJK") &&
        c113::expected_outline_hint113(c) ==
            c113::OutlineKind113::Cff)
      noto_cff = true;
    if (contains(c.path, "wqy") &&
        c113::expected_outline_hint113(c) ==
            c113::OutlineKind113::Glyf)
      wqy_glyf = true;
  }
  check(noto_cff && wqy_glyf,
        "linux hints noto cff wqy glyf");
  check(c102::system_font_candidates(
            c102::FontPlatform::Unknown)
            .empty(),
        "unknown platform no candidates");
  std::printf(
      "EVIDENCE candidates win=%zu mac=%zu linux=%zu "
      "win_first=%s mac_first=%s hint_only=true "
      "probe_decides=true\n",
      win.size(), mac.size(), linux.size(),
      win.empty() ? "" : win[0].path.c_str(),
      mac.empty() ? "" : mac[0].path.c_str());
}

void test_probe_real_faces() {
  g_glyf = c113::open_routed_font_readonly113(kGlyfPath);
  check(g_glyf.ok(), "glyf face opened read-only");
  if (!g_glyf.ok()) {
    std::printf("glyf_error=%s\n", g_glyf.error.c_str());
    return;
  }
  check(g_glyf.kind == c113::OutlineKind113::Glyf &&
            std::string(g_glyf.route()) == "glyf",
        "glyf face probes glyf route");
  check(contains(g_glyf.meta.family, kGlyfFamily) &&
            g_glyf.meta.has_glyf && !g_glyf.meta.has_cff,
        "glyf face family and tables");
  check(!g_glyf.meta.font_copied &&
            !g_glyf.meta.font_redistributed &&
            g_glyf.path.find("weftforge") ==
                std::string::npos,
        "glyf font in place not copied");
  // Named gap on this host: the glyf face carries
  // no CJK, so no zh pixel is claimed from it.
  check(g_glyf.meta.glyph_id(0x4E2D) == 0,
        "glyf face has no zh glyph named gap");
  std::printf("EVIDENCE %s\n",
              c113::describe_routed_font113(g_glyf).c_str());

  c113::RoutedFont113 liberation =
      c113::open_routed_font_readonly113(kGlyf2Path);
  check(liberation.ok() &&
            liberation.kind == c113::OutlineKind113::Glyf,
        "second glyf face probes glyf route");
  std::printf("EVIDENCE %s\n",
              c113::describe_routed_font113(liberation)
                  .c_str());

  c113::RoutedFont113 noto =
      c113::open_routed_font_readonly113(kNotoCjkPath);
  const bool cff_gap_named =
      c102::current_platform() !=
          c102::FontPlatform::Linux &&
      !noto.ok() && !noto.error.empty();
  check((noto.ok() &&
         noto.kind == c113::OutlineKind113::Cff &&
         std::string(noto.route()) == "cff") ||
            cff_gap_named,
        "noto cjk probes cff route or gap named");
  if (noto.ok()) {
    check(noto.meta_ref().glyph_id(0x4E2D) != 0,
          "noto cjk maps zh codepoint");
    const auto raster =
        c113::rasterize_routed113(noto, 0x4E2D, 26.0f);
    check(raster.ok() && raster.nonzero_pixels > 0,
          "cff route rasterises zh glyph");
    std::printf("EVIDENCE %s zh_raster=%dx%d ink=%llu\n",
                c113::describe_routed_font113(noto).c_str(),
                raster.width, raster.height,
                static_cast<unsigned long long>(
                    raster.nonzero_pixels));
  }
}

// Deterministic simple+composite selection from
// the real glyf headers of the DejaVu face.
void build_merge_set() {
  if (!g_glyf.ok()) return;
  std::vector<std::uint32_t> simple;
  std::vector<std::uint32_t> composite;
  const std::uint32_t ranges[][2] = {
      {0x0100, 0x024F}, {0x0370, 0x03FF}, {0x0400, 0x04FF}};
  for (const auto& range : ranges) {
    for (std::uint32_t cp = range[0]; cp <= range[1];
         ++cp) {
      const c113::GlyphOutlineInfo113 info =
          c113::glyph_outline_info113(g_glyf, cp);
      if (!info.ok() || info.is_empty) continue;
      if (info.is_simple) simple.push_back(cp);
      if (info.is_composite) composite.push_back(cp);
    }
  }
  check(simple.size() >= 24 && composite.size() >= 24,
        "glyf simple and composite pools");
  const auto pick = [](const std::vector<std::uint32_t>& pool,
                       std::size_t want,
                       std::vector<std::uint32_t>* out) {
    if (pool.empty()) return;
    const std::size_t stride = pool.size() / want;
    for (std::size_t i = 0; i < want; ++i)
      out->push_back(pool[i * stride]);
  };
  pick(simple, 24, &g_merge_set);
  pick(composite, 24, &g_merge_set);
  std::sort(g_merge_set.begin(), g_merge_set.end());
  g_merge_set.erase(
      std::unique(g_merge_set.begin(), g_merge_set.end()),
      g_merge_set.end());
  for (std::uint32_t cp : g_merge_set) {
    const c113::GlyphOutlineInfo113 info =
        c113::glyph_outline_info113(g_glyf, cp);
    if (info.is_simple) ++g_simple_in_set;
    if (info.is_composite) ++g_composite_in_set;
  }
  check(g_merge_set.size() == 48 &&
            g_simple_in_set == 24 &&
            g_composite_in_set == 24,
        "merge set 24 simple 24 composite");
  std::printf(
      "EVIDENCE glyf_pools simple=%zu composite=%zu "
      "merge_set=%zu simple_in_set=%zu "
      "composite_in_set=%zu first=U+%04X last=U+%04X\n",
      simple.size(), composite.size(), g_merge_set.size(),
      g_simple_in_set, g_composite_in_set,
      g_merge_set.empty() ? 0 : g_merge_set.front(),
      g_merge_set.empty() ? 0 : g_merge_set.back());
}

struct StandaloneAtlas {
  ImFontAtlas atlas;
  ImFont* font = nullptr;
  c112::MergeReport112 report;
};

bool build_standalone(StandaloneAtlas& out, float px) {
  ImFontConfig config;
  config.SizePixels = px;
  config.OversampleH = 2;
  config.OversampleV = 1;
  config.PixelSnapH = false;
  out.font = out.atlas.AddFontDefault(&config);
  if (out.font == nullptr) return false;
  out.report = c113::merge_routed_into_font113(
      &out.atlas, out.font, g_glyf, g_merge_set, px);
  return out.report.ok();
}

void test_glyf_merge() {
  if (!g_glyf.ok() || g_merge_set.empty()) return;
  StandaloneAtlas merged;
  check(build_standalone(merged, 26.0f),
        "glyf merge into standalone atlas");
  if (!merged.report.ok()) {
    std::printf("merge_error=%s\n",
                merged.report.error.c_str());
    return;
  }
  const c112::MergeReport112& report = merged.report;
  check(report.entries.size() == g_merge_set.size() &&
            report.readback_mismatches == 0 &&
            report.rgba_mismatches == 0,
        "glyf merge complete readback exact");
  check(report.atlas_hash != 0 && report.atlas_nonzero > 0,
        "glyf atlas hash and ink");
  std::printf("EVIDENCE %s\n",
              c113::describe_merge113(report, g_glyf)
                  .c_str());

  bool all_resolve = true;
  bool ink_matches = true;
  for (const c112::MergeEntry112& e : report.entries) {
    const ImFontGlyph* glyph =
        merged.font->FindGlyphNoFallback(
            static_cast<ImWchar>(e.codepoint));
    if (glyph == nullptr || !glyph->Visible ||
        std::fabs(glyph->AdvanceX - e.advance_px) > 1e-4f)
      all_resolve = false;
    const auto raster = c113::rasterize_routed113(
        g_glyf, e.codepoint, 26.0f);
    if (!raster.ok() ||
        raster.nonzero_pixels != e.nonzero_pixels ||
        raster.alpha_sum != e.alpha_sum ||
        raster.glyph_id != e.glyph_id)
      ink_matches = false;
  }
  check(all_resolve, "glyf glyphs resolve no fallback");
  check(ink_matches, "merged ink equals glyf raster");
  check(merged.font->FindGlyphNoFallback(
            static_cast<ImWchar>('A')) != nullptr,
        "ascii still resolves beside glyf merge");
  std::uint32_t unmerged = 0;
  for (std::uint32_t cp = 0x0500; cp <= 0x052F; ++cp) {
    if (!std::binary_search(g_merge_set.begin(),
                            g_merge_set.end(), cp)) {
      unmerged = cp;
      break;
    }
  }
  check(unmerged != 0 &&
            merged.font->FindGlyphNoFallback(
                static_cast<ImWchar>(unmerged)) == nullptr,
        "unmerged codepoint unresolved");

  std::string all_text;
  float want_width = 0.0f;
  for (std::uint32_t cp : g_merge_set) {
    all_text += utf8_of(cp);
    want_width += merged.font->GetCharAdvance(
        static_cast<ImWchar>(cp));
  }
  const ImVec2 size = merged.font->CalcTextSizeA(
      26.0f, 1.0e9f, 0.0f, all_text.c_str(), nullptr);
  check(size.x > 0.0f &&
            std::fabs(size.x - want_width) <= 0.01f,
        "glyf text width from real advances");
  std::printf("EVIDENCE glyf_text_width=%.1f glyphs=%zu\n",
              size.x, g_merge_set.size());

  StandaloneAtlas again;
  check(build_standalone(again, 26.0f),
        "second glyf merge builds");
  check(again.report.atlas_hash == report.atlas_hash &&
            again.report.tex_width == report.tex_width &&
            again.report.tex_height == report.tex_height,
        "glyf merge deterministic");
}

void test_candidate_walk() {
  // Injected walk: absent candidate named, then a
  // glyf face opens -- the shape the Windows/macOS
  // walk takes there. Coverage of the injected
  // face is NOT claimed as CJK (DejaVu has none);
  // what is verified is probe + route + naming.
  std::vector<c102::FontCandidate> candidates;
  c102::FontCandidate absent;
  absent.path = "/usr/share/fonts/truetype/wqy/"
                "wqy-microhei.ttc";
  absent.family = "WenQuanYi Micro Hei";
  absent.platform = c102::FontPlatform::Linux;
  absent.expects_cjk = true;
  candidates.push_back(absent);
  c102::FontCandidate glyf_face;
  glyf_face.path = kGlyfPath;
  glyf_face.family = kGlyfFamily;
  glyf_face.platform = c102::current_platform();
  glyf_face.expects_cjk = true;
  candidates.push_back(glyf_face);
  c113::RoutedFont113 walked =
      c113::open_from_candidates113(
          candidates, c102::FontPlatform::Linux);
  check(walked.ok() &&
            walked.kind == c113::OutlineKind113::Glyf &&
            walked.tried == 2,
        "walk opens glyf face after absent");
  check(contains(walked.attempts, "=absent;") &&
            contains(walked.attempts,
                     "=opened_route_glyf;"),
        "walk attempts named");
  std::printf("EVIDENCE walk attempts=%s\n",
              walked.attempts.c_str());

  std::vector<c102::FontCandidate> none;
  none.push_back(absent);
  c113::RoutedFont113 failed =
      c113::open_from_candidates113(
          none, c102::FontPlatform::Windows);
  check(!failed.ok() &&
            contains(failed.error, "NoSystemCjkFont") &&
            contains(failed.error, "platform=windows") &&
            contains(failed.error, "=absent;"),
        "all-absent walk refused by name");

  c113::RoutedFont113 host =
      c113::open_system_cjk_font113();
  check(host.ok(), "host walk opens a cjk face");
  if (host.ok())
    std::printf("EVIDENCE host_walk %s attempts=%s\n",
                c113::describe_routed_font113(host).c_str(),
                host.attempts.c_str());
}

std::vector<std::uint8_t> read_file_bytes(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return std::vector<std::uint8_t>(
      std::istreambuf_iterator<char>(in),
      std::istreambuf_iterator<char>());
}

void test_refusals() {
  if (!g_glyf.ok()) return;
  const std::vector<std::uint8_t> dejavu =
      read_file_bytes(kGlyfPath);
  check(dejavu.size() > 100000, "glyf bytes readable");

  const auto expect_refused =
      [](std::vector<std::uint8_t> bytes, const char* what,
         const char* needle) {
        c113::RoutedFont113 r =
            c113::parse_routed_font_bytes113(
                std::move(bytes), "crafted");
        check(!r.ok() && contains(r.error, needle), what);
        std::printf("EVIDENCE refusal %s error=%s\n", what,
                    r.error.c_str());
      };
  expect_refused({}, "empty bytes refused", "Truncated");
  expect_refused(std::vector<std::uint8_t>(8, 0),
                 "short bytes refused", "Truncated");
  expect_refused(
      std::vector<std::uint8_t>(dejavu.begin(),
                                dejavu.begin() + 100),
      "truncated directory refused", "Cjk103");
  expect_refused(
      std::vector<std::uint8_t>(
          dejavu.begin(),
          dejavu.begin() +
              static_cast<std::ptrdiff_t>(dejavu.size() / 2)),
      "truncated font refused", "Cjk103");
  {
    std::vector<std::uint8_t> garbage = dejavu;
    garbage[0] = 'X';
    garbage[1] = 'X';
    garbage[2] = 'X';
    garbage[3] = 'X';
    expect_refused(garbage, "bad sfnt refused",
                   "BadSfntVersion");
  }
  {
    // Rename the glyf table tag in the directory:
    // a face with neither outline table.
    std::vector<std::uint8_t> no_outline = dejavu;
    const std::uint16_t count = static_cast<std::uint16_t>(
        (no_outline[4] << 8) | no_outline[5]);
    bool renamed = false;
    for (std::uint16_t i = 0; i < count; ++i) {
      const std::size_t rec = 12 + 16ull * i;
      if (std::string(reinterpret_cast<const char*>(
                          no_outline.data() + rec),
                      4) == "glyf") {
        no_outline[rec] = 'z';
        no_outline[rec + 1] = 'z';
        no_outline[rec + 2] = 'z';
        no_outline[rec + 3] = 'z';
        renamed = true;
      }
    }
    check(renamed, "glyf tag located for craft");
    expect_refused(no_outline, "no outline refused",
                   "NoOutlineTableRefused");
  }

  // Path policy.
  check(contains(c113::open_routed_font_readonly113(
                     "/home/user/font.ttf")
                     .error,
                 "FontPathPersonalDirectoryRefused"),
        "personal path refused by name");
  check(contains(c113::open_routed_font_readonly113(
                     "relative/font.ttf")
                     .error,
                 "FontPathNotAbsolute"),
        "relative path refused by name");

  // Raster refusals on the glyf route.
  check(contains(c113::rasterize_routed113(g_glyf, 0x4E2D,
                                           26.0f)
                     .error,
                 "CodepointUnmapped"),
        "zh in glyf face unmapped by name");
  check(contains(
            c113::rasterize_routed113(g_glyf, 0, 26.0f).error,
            "InvalidCodepoint"),
        "codepoint zero refused");
  check(contains(c113::rasterize_routed113(g_glyf, 0xD800,
                                           26.0f)
                     .error,
                 "InvalidCodepoint"),
        "surrogate refused");
  check(contains(c113::rasterize_routed113(g_glyf, 0x110000,
                                           26.0f)
                     .error,
                 "InvalidCodepoint"),
        "above unicode refused");
  check(contains(c113::rasterize_routed113(
                     g_glyf, g_merge_set[0], 1.0f)
                     .error,
                 "PixelSize"),
        "pixel size refused by name");

  // Merge refusals on the glyf route (112 core).
  const auto fresh_font = [](ImFontAtlas& atlas) {
    ImFontConfig config;
    config.SizePixels = 26.0f;
    return atlas.AddFontDefault(&config);
  };
  const auto merge_bad =
      [&fresh_font](const std::vector<std::uint32_t>& cps,
                    const char* what, const char* needle) {
        ImFontAtlas atlas;
        ImFont* font = fresh_font(atlas);
        const c112::MergeReport112 r =
            c113::merge_routed_into_font113(
                &atlas, font, g_glyf, cps, 26.0f);
        check(!r.ok() && contains(r.error, needle), what);
        check(!atlas.TexReady,
              "glyf refusal before atlas mutation");
      };
  merge_bad({g_merge_set[0], g_merge_set[0]},
            "glyf duplicate refused", "DuplicateCodepoint");
  merge_bad({0x41}, "glyf ascii refused",
            "AsciiCodepointRefused");
  merge_bad({0x20000}, "glyf above bmp refused",
            "CodepointAboveBmpRefused");
  merge_bad({}, "glyf empty merge refused",
            "GlyphCountInvalid");
  merge_bad({0x4E2D}, "glyf unmapped zh refused",
            "CodepointUnmapped");
  {
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    atlas.GetTexDataAsAlpha8(&pixels, &w, &h);
    const c112::MergeReport112 r =
        c113::merge_routed_into_font113(
            &atlas, font, g_glyf, g_merge_set, 26.0f);
    check(!r.ok() &&
              contains(r.error, "AtlasAlreadyBuiltRefused"),
          "glyf already-built refused");
  }
  {
    const c112::MergeReport112 r =
        c113::merge_routed_into_font113(
            nullptr, nullptr, g_glyf, g_merge_set, 26.0f);
    check(!r.ok() && contains(r.error, "NullTarget"),
          "glyf null target refused");
  }
}

void test_ui_context() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112();
  check(codepoints.ok(), "app codepoints collected");
  UiContext ui;
  check(ui.restore_theme("light", 0).empty(),
        "restore light before init");
  check(ui.init().ok(), "ui context init");
  check(ui.cjk_merged(), "ui context routed merge");
  check(ui.cjk_glyph_count() ==
            codepoints.merge_codepoints.size(),
        "ui context full zh merge set");
  check(ui.cjk_route() == "glyf" ||
            ui.cjk_route() == "cff",
        "ui context route named");
  check(contains(ui.cjk_atlas_status(), "Cjk113Merge") &&
            contains(ui.cjk_atlas_status(),
                     ("route=" + ui.cjk_route()).c_str()) &&
            contains(ui.cjk_atlas_status(),
                     "real_window=NOT_VERIFIED") &&
            contains(ui.cjk_atlas_status(),
                     "gpu_upload=NOT_VERIFIED") &&
            contains(ui.cjk_atlas_status(),
                     "font_copied=false"),
        "ui context status honest routed");
  std::printf("EVIDENCE ui_context route=%s status=%s\n",
              ui.cjk_route().c_str(),
              ui.cjk_atlas_status().c_str());
  ui.begin_frame({}, 1440, 900, 1.25f, 1.0f / 60.0f);
  check(ui.font_atlas_dirty(), "dpi rebuild marks dirty");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                codepoints.merge_codepoints.size(),
        "dpi rebuild re-merges routed");
  check(ui.theme_name() == "light", "dpi keeps theme");
  ImGui::Render();
  ui.shutdown();
  check(!ui.initialized(), "ui context shutdown");
}

// ---- Headless evidence frames ---------------------
struct UvRect {
  float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height, int channels) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, channels, image.data(),
      width * channels);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) ==
                static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

// CPU rasterizer over draw data sampling the true
// atlas RGBA alpha channel (cut-111/112 route).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height,
    std::size_t* uv_vertices,
    const std::vector<UvRect>& rects) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr || atlas_rgba == nullptr) return image;
  std::size_t counted = 0;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawVert& v : list->VtxBuffer) {
      for (const UvRect& e : rects) {
        if (v.uv.x >= e.x0 && v.uv.x <= e.x1 &&
            v.uv.y >= e.y0 && v.uv.y <= e.y1) {
          ++counted;
          break;
        }
      }
    }
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      if (cmd.UserCallback != nullptr) continue;
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const float tex_alpha =
                static_cast<float>(
                    atlas_rgba[(static_cast<std::size_t>(ty) *
                                    static_cast<std::size_t>(
                                        atlas_w) +
                                static_cast<std::size_t>(tx)) *
                                   4 +
                               3]) /
                255.0f;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha = (src[3] / 255.0f) * tex_alpha;
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(src[ch] * alpha +
                                 dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  if (uv_vertices != nullptr) *uv_vertices = counted;
  return image;
}

std::size_t count_non_clear(
    const std::vector<std::uint8_t>& image,
    const th::Color& bg) {
  std::size_t non_clear = 0;
  for (std::size_t i = 0; i + 3 < image.size(); i += 4)
    if (image[i] != bg.r || image[i + 1] != bg.g ||
        image[i + 2] != bg.b)
      ++non_clear;
  return non_clear;
}

// Glyf glyph sheet: the 48 merged DejaVu glyphs
// (24 simple + 24 composite) drawn through the
// normal ImGui text path on the merged atlas.
void test_glyf_sheet(const std::string& dir) {
  if (!g_glyf.ok() || g_merge_set.empty()) return;
  const int width = 1440;
  const int height = 900;
  StandaloneAtlas merged;
  check(build_standalone(merged, 26.0f),
        "glyf sheet atlas builds");
  if (!merged.report.ok()) return;
  unsigned char* rgba = nullptr;
  int atlas_w = 0, atlas_h = 0, bpp = 0;
  merged.atlas.GetTexDataAsRGBA32(&rgba, &atlas_w, &atlas_h,
                                  &bpp);
  check(rgba != nullptr && bpp == 4, "glyf sheet rgba");
  merged.atlas.SetTexID(0xC113);

  ImGuiContext* ctx = ImGui::CreateContext(&merged.atlas);
  ImGui::SetCurrentContext(ctx);
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(width),
                          static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  ImGui::StyleColorsLight();

  const auto frame = [&]() {
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f),
                            ImGuiCond_Always);
    ImGui::SetNextWindowSize(
        ImVec2(static_cast<float>(width),
               static_cast<float>(height)),
        ImGuiCond_Always);
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar;
    if (ImGui::Begin("glyf113", nullptr, flags)) {
      ImGui::Text(
          "Shuttleforge 113 glyf route: DejaVu Sans "
          "glyf outlines in ImFont atlas");
      ImGui::Text("(24 simple + 24 composite glyphs)");
      ImGui::Text(
          "pipeline verification only: this host has "
          "no CJK glyf face, zh glyf pixels "
          "NOT_VERIFIED");
      ImGui::Separator();
      const float cell_w = 172.0f;
      const float cell_h = 118.0f;
      const float top = ImGui::GetCursorPosY();
      for (std::size_t i = 0; i < g_merge_set.size(); ++i) {
        const std::uint32_t cp = g_merge_set[i];
        const c113::GlyphOutlineInfo113 info =
            c113::glyph_outline_info113(g_glyf, cp);
        const float x = 16.0f +
                        cell_w * static_cast<float>(i % 8);
        const float y = top +
                        cell_h * static_cast<float>(i / 8);
        ImGui::SetCursorPos(ImVec2(x, y));
        ImGui::SetWindowFontScale(2.2f);
        ImGui::TextUnformatted(utf8_of(cp).c_str());
        ImGui::SetWindowFontScale(1.0f);
        ImGui::SetCursorPos(ImVec2(x, y + 78.0f));
        ImGui::Text("U+%04X %s", cp,
                    info.is_composite ? "comp" : "simp");
      }
    }
    ImGui::End();
    ImGui::Render();
  };
  frame();
  frame();

  std::vector<UvRect> rects;
  for (const c112::MergeEntry112& e : merged.report.entries) {
    UvRect rect;
    rect.x0 = e.uv_min_x;
    rect.y0 = e.uv_min_y;
    rect.x1 = e.uv_max_x;
    rect.y1 = e.uv_max_y;
    rects.push_back(rect);
  }
  th::Color bg;
  bg.r = 240;
  bg.g = 240;
  bg.b = 240;
  bg.a = 255;
  std::size_t glyf_vertices = 0;
  const std::vector<std::uint8_t> image = rasterize(
      rgba, atlas_w, atlas_h, bg, width, height,
      &glyf_vertices, rects);
  check(glyf_vertices >= g_merge_set.size() * 4,
        "draw vertices sample glyf rects");
  const std::size_t non_clear = count_non_clear(image, bg);
  check(non_clear > 50000 &&
            non_clear <
                static_cast<std::size_t>(width) * height,
        "glyf sheet raster non-empty");
  const ImDrawData* draw = ImGui::GetDrawData();
  std::printf(
      "EVIDENCE glyf_sheet glyphs=%zu simple=%zu "
      "composite=%zu glyf_uv_vertices=%zu vtx=%d "
      "non_clear=%zu atlas=%dx%d route=glyf "
      "cjk_glyf_pixels=NOT_VERIFIED "
      "real_window=NOT_VERIFIED gpu_upload=NOT_VERIFIED\n",
      g_merge_set.size(), g_simple_in_set,
      g_composite_in_set, glyf_vertices,
      draw != nullptr ? draw->TotalVtxCount : 0, non_clear,
      atlas_w, atlas_h);
  write_evidence_png(dir, "cjk113_glyf_glyph_sheet.png",
                     image, width, height, 4);
  if (rgba != nullptr) {
    std::vector<std::uint8_t> atlas_gray(
        static_cast<std::size_t>(atlas_w) *
        static_cast<std::size_t>(atlas_h));
    for (std::size_t i = 0; i < atlas_gray.size(); ++i)
      atlas_gray[i] =
          static_cast<std::uint8_t>(255 - rgba[i * 4 + 3]);
    write_evidence_png(dir, "cjk113_glyf_atlas.png",
                       atlas_gray, atlas_w, atlas_h, 1);
  }
  frame();
  const std::vector<std::uint8_t> again = rasterize(
      rgba, atlas_w, atlas_h, bg, width, height, nullptr,
      rects);
  check(again == image, "glyf sheet raster deterministic");
  ImGui::DestroyContext(ctx);
}

// Zh whole window on the UiContext atlas through
// the routed opener (CFF route on this host).
void test_zh_window(const std::string& dir) {
  const int width = 1440;
  const int height = 900;
  const auto registry = s111::app_registry111();
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  check(s110::set_panel_visible110(&settings, "settings",
                                   true, registry)
            .empty(),
        "evidence settings open");
  check(s110::set_theme110(&settings, th::ThemeId::Light,
                           registry)
            .empty(),
        "evidence theme light");
  check(s110::set_language_by_tag110(&settings, "zh-CN",
                                     registry)
            .empty(),
        "evidence language zh-CN");
  check(s110::set_dpi_milli110(&settings, 1250, registry)
            .empty(),
        "evidence dpi 1250");
  const s111::LocalizedCopy111 copy =
      s111::build_localized_copy111(&settings.language);
  check(copy.ok() && copy.fallback_keys.empty(),
        "evidence zh copy no fallback");

  UiContext ui;
  check(ui.restore_theme("light", 0).empty(),
        "evidence restore light");
  check(ui.init().ok(), "evidence ui init");
  check(ui.cjk_merged(), "evidence routed atlas merged");
  ui.set_font_texture_id(0xC113);
  c112::WholeWindowProbe112 probe;
  std::string error;
  const auto frame = [&]() {
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height),
                   settings.dpi_scale(), 1.0f / 60.0f);
    if (ui.font_atlas_dirty()) {
      ui.set_font_texture_id(0xC113);
      ui.clear_font_atlas_dirty();
    }
    error = c112::render_zh_whole_window112(
        &settings, copy, &probe, registry);
    ImGui::Render();
  };
  frame();
  check(error.empty() && probe.ok(), "zh window warmup");
  frame();
  check(error.empty() && probe.ok(), "zh window renders");
  check(probe.menu_labels == 5 && probe.panel_titles == 66,
        "zh menus and 66 panel titles");

  std::uint32_t atlas_w = 0, atlas_h = 0;
  const std::uint8_t* atlas_rgba =
      ui.font_pixels(atlas_w, atlas_h);
  check(atlas_rgba != nullptr && atlas_w > 0 && atlas_h > 0,
        "zh atlas pixels present");
  th::Theme light_theme;
  check(th::current_theme(settings.theme, &light_theme)
            .empty(),
        "evidence light theme resolved");
  const th::Color bg =
      light_theme.color_or(th::Token::Background, th::gray(0));
  std::vector<UvRect> rects;
  for (const wf::editor::CjkGlyphEntry& e :
       ui.cjk_glyph_entries()) {
    UvRect rect;
    rect.x0 = e.uv_min_x;
    rect.y0 = e.uv_min_y;
    rect.x1 = e.uv_max_x;
    rect.y1 = e.uv_max_y;
    rects.push_back(rect);
  }
  std::size_t cjk_vertices = 0;
  const std::vector<std::uint8_t> image = rasterize(
      atlas_rgba, static_cast<int>(atlas_w),
      static_cast<int>(atlas_h), bg, width, height,
      &cjk_vertices, rects);
  check(cjk_vertices > 1000, "zh vertices sample cjk rects");
  const std::size_t non_clear = count_non_clear(image, bg);
  check(non_clear > 200000, "zh window raster non-empty");
  std::printf(
      "EVIDENCE whole_window_zh route=%s menu_labels=%d "
      "panel_titles=%d cjk_uv_vertices=%zu non_clear=%zu "
      "atlas=%ux%u cjk_glyphs=%zu "
      "win_yahei_zh=NOT_VERIFIED "
      "mac_pingfang_zh=NOT_VERIFIED "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu_upload=NOT_VERIFIED\n",
      ui.cjk_route().c_str(), probe.menu_labels,
      probe.panel_titles, cjk_vertices, non_clear, atlas_w,
      atlas_h, ui.cjk_glyph_count());
  write_evidence_png(dir, "cjk113_whole_window_zh_light.png",
                     image, width, height, 4);
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string evidence_dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance113-20261227";
  test_flags_and_hints();
  test_probe_real_faces();
  build_merge_set();
  test_glyf_merge();
  test_candidate_walk();
  test_refusals();
  test_ui_context();
  test_glyf_sheet(evidence_dir);
  test_zh_window(evidence_dir);
  std::printf("editor113 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
