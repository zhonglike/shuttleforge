// 106th cut B group: editor Chinese UI copy
// layer. Bilingual table for the real editor
// chrome (EditorApp File/Edit/View menus and
// items, actions54 Play/Window paths and builtin
// labels, all 65 registry73 panel titles, all 14
// categories) validated 1:1 against its sources;
// language switch state (en / zh-CN) with
// explicit counted fallback; strict serialization
// round-trips; full zh codepoint coverage checked
// against the real cmap of the system Noto Sans
// CJK SC face via cut 103 (read-only, in place,
// never copied/bundled); one headless ImGui frame
// drawing the Chinese menu strip and panel titles
// from the cut-105 merged atlas, CPU-rasterised,
// ink compared against source glyph bitmaps.
// Evidence PNGs land in
// docs/reports/m8-m11-advance106-20261227/.
// Real window / GPU upload NOT_VERIFIED. A3 not
// authorised, AiPolicy not relaxed, no claim of
// surpassing UE. Own main.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Werror tests/test_editor106.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_i18n106.h"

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
std::vector<std::uint8_t> read_all(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  return std::vector<std::uint8_t>(
      std::istreambuf_iterator<char>(in),
      std::istreambuf_iterator<char>());
}
bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[i] != sig[i]) return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

namespace i18n = wf::editor::i18n106;
namespace reg = wf::editor::registry73;
namespace cjk103 = wf::editor::cjk103;
namespace cjk104 = wf::editor::cjk104;
namespace cjk105 = wf::editor::cjk105;

constexpr const char* kNoto =
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
}  // namespace

int main() {
  check(!i18n::kRealWindowVerified, "real window NOT_VERIFIED");
  check(!i18n::kGpuUploadVerified, "gpu upload NOT_VERIFIED");
  check(!i18n::kFontCopied && !i18n::kFontBundled,
        "font never copied/bundled");
  check(!i18n::kA3Authorized, "A3 not authorised");
  check(!i18n::kAiPolicyRelaxed, "AiPolicy not relaxed");
  check(!i18n::kBeyondUeClaimed, "no beyond-UE claim");

  const reg::PanelRegistry registry = reg::default_registry();
  check(registry.panels.size() == 65, "registry has 65 panels");
  const i18n::Table table = i18n::default_table();
  check(table.entries.size() == 111, "table has 111 entries");
  check(table.count_kind(i18n::EntryKind::Menu) == 5,
        "5 top menus");
  check(table.count_kind(i18n::EntryKind::MenuItem) == 27,
        "27 menu items");
  check(table.count_kind(i18n::EntryKind::Panel) == 65,
        "65 panel titles");
  check(table.count_kind(i18n::EntryKind::Category) == 14,
        "14 categories");
  check(i18n::validate_table(table).empty(),
        "default table internally valid");
  const std::string source_error =
      i18n::validate_against_sources(table, registry);
  if (!source_error.empty())
    std::printf("source_error=%s\n", source_error.c_str());
  check(source_error.empty(),
        "table 1:1 against registry/app/actions sources");
  const i18n::TableReport report =
      i18n::report_table(table, registry);
  check(report.ok() && report.entries == 111 &&
            report.menus == 5 && report.menu_items == 27 &&
            report.panels == 65 && report.categories == 14,
        "table report counts");
  std::printf("%s\n", i18n::describe_table(report).c_str());
  check(contains(i18n::describe_table(report),
                 "real_window=NOT_VERIFIED"),
        "describe keeps NOT_VERIFIED");

  // Every panel/category/menu resolves in zh with
  // real CJK, and panel English matches registry.
  for (const reg::PanelEntry& panel : registry.panels) {
    const i18n::Entry* entry =
        table.find("panel." + panel.panel_id);
    check(entry != nullptr && entry->en == panel.title &&
              !entry->zh.empty(),
          "panel entry matches registry title");
  }
  check(table.find("menu.file") != nullptr &&
            table.find("menu.file")->zh == "文件",
        "menu.file zh");
  check(table.find("menu.view")->zh == "视图", "menu.view zh");
  check(table.find("menu.play")->zh == "运行", "menu.play zh");
  check(table.find("menu.help") == nullptr,
        "no invented Help menu (none in shell today)");
  check(table.find("category.ai")->zh == "人工智能",
        "category.ai zh");
  check(table.find("panel.viewport_panel")->zh ==
            "视口面板纹理",
        "panel.viewport_panel zh");

  // Named refusals: table mutations.
  {
    i18n::Table bad = table;
    bad.entries.push_back(bad.entries.front());
    check(contains(i18n::validate_table(bad),
                   "DuplicateKeyRefused"),
          "duplicate key refused by name");
  }
  {
    i18n::Table bad = table;
    bad.entries[0].zh.clear();
    check(contains(i18n::validate_table(bad),
                   "ChineseEmptyRefused"),
          "empty zh refused by name");
  }
  {
    i18n::Table bad = table;
    bad.entries[0].en.clear();
    check(contains(i18n::validate_table(bad),
                   "EnglishEmptyRefused"),
          "empty en refused by name");
  }
  {
    i18n::Table bad = table;
    bad.entries[0].zh = "File";
    check(contains(i18n::validate_table(bad),
                   "ChineseWithoutCjkRefused"),
          "zh without CJK refused by name");
  }
  {
    i18n::Table bad = table;
    bad.entries[0].zh = std::string("\xE6\x96", 2);
    check(contains(i18n::validate_table(bad), "Utf8Truncated"),
          "truncated utf8 zh refused by name");
  }
  {
    i18n::Table bad = table;
    bad.entries.erase(
        std::remove_if(bad.entries.begin(), bad.entries.end(),
                       [](const i18n::Entry& e) {
                         return e.key == "panel.shell";
                       }),
        bad.entries.end());
    check(contains(i18n::validate_against_sources(bad, registry),
                   "MissingTranslationRefused:key=panel.shell"),
          "missing panel translation refused by name");
  }
  {
    i18n::Table bad = table;
    i18n::Entry extra;
    extra.key = "panel.no_such_panel";
    extra.kind = i18n::EntryKind::Panel;
    extra.en = "No such panel";
    extra.zh = "不存在的面板";
    bad.entries.push_back(extra);
    check(contains(i18n::validate_against_sources(bad, registry),
                   "UnknownIdRefused:key=panel.no_such_panel"),
          "unknown panel id refused by name");
  }
  {
    i18n::Table bad = table;
    for (i18n::Entry& e : bad.entries)
      if (e.key == "panel.shell") e.en = "Renamed shell";
    check(contains(i18n::validate_against_sources(bad, registry),
                   "EnglishMismatchRefused:key=panel.shell"),
          "english mismatch refused by name");
  }
  {
    i18n::Table bad = table;
    bad.entries.erase(
        std::remove_if(bad.entries.begin(), bad.entries.end(),
                       [](const i18n::Entry& e) {
                         return e.key == "category.tools";
                       }),
        bad.entries.end());
    check(contains(i18n::validate_against_sources(bad, registry),
                   "MissingTranslationRefused:key=category.tools"),
          "missing category refused by name");
  }
  {
    i18n::Table bad = table;
    bad.window_open = true;
    check(contains(i18n::validate_table(bad),
                   "WindowOpenRefused"),
          "window_open=true refused by name");
  }

  // UTF-8 decoder strictness.
  {
    std::vector<std::uint32_t> cps;
    check(i18n::decode_utf8("文件A", &cps).empty() &&
              cps.size() == 3 && cps[0] == 0x6587 &&
              cps[1] == 0x4EF6 && cps[2] == 'A',
          "utf8 decode zh+ascii");
    check(contains(i18n::decode_utf8(
                       std::string("\xC0\x80", 2), &cps),
                   "Utf8InvalidLead"),
          "utf8 overlong lead refused");
    check(contains(i18n::decode_utf8(
                       std::string("\xED\xA0\x80", 3), &cps),
                   "Utf8Surrogate"),
          "utf8 surrogate refused");
    check(contains(i18n::decode_utf8(
                       std::string("\xE6\x96", 2), &cps),
                   "Utf8Truncated"),
          "utf8 truncated refused");
  }

  // Language switching + resolution.
  i18n::I18nState state;
  check(i18n::current_language(state) == i18n::Language::En,
        "default language en");
  check(std::string(i18n::language_tag(state.current)) == "en",
        "en tag");
  {
    i18n::ResolveResult r =
        i18n::resolve(table, &state, "menu.file");
    check(r.ok() && r.text == "File" && !r.fallback &&
              r.language == i18n::Language::En,
          "resolve en menu.file");
  }
  check(i18n::set_language(&state, i18n::Language::En).empty() &&
            state.switch_count == 0,
        "same-language switch is no-op, uncounted");
  check(i18n::set_language(&state, i18n::Language::ZhCn)
            .empty() &&
            state.switch_count == 1,
        "switch to zh-CN counted");
  check(std::string(i18n::language_tag(state.current)) ==
            "zh-CN",
        "zh-CN tag");
  {
    i18n::ResolveResult r =
        i18n::resolve(table, &state, "menu.file");
    check(r.ok() && r.text == "文件" && !r.fallback &&
              r.language == i18n::Language::ZhCn,
          "resolve zh menu.file, no fallback");
    r = i18n::resolve(table, &state, "panel.shell");
    check(r.ok() && r.text == "编辑器外壳布局" && !r.fallback,
          "resolve zh panel.shell");
    check(state.fallback_count == 0,
          "no fallbacks on shipped table");
  }
  {
    i18n::ResolveResult r =
        i18n::resolve(table, &state, "panel.nope");
    check(!r.ok() &&
              contains(r.error, "UnknownKeyRefused") &&
              state.fallback_count == 0,
          "unknown key refused, fallback uncounted");
  }
  {
    // Fallback path: hand-made table bypassing
    // validate_table; zh missing must surface as
    // fallback=true and increment the counter.
    i18n::Table partial;
    i18n::Entry entry;
    entry.key = "menu.file";
    entry.kind = i18n::EntryKind::Menu;
    entry.en = "File";
    entry.zh = "";
    partial.entries.push_back(entry);
    i18n::ResolveResult r =
        i18n::resolve(partial, &state, "menu.file");
    check(r.ok() && r.text == "File" && r.fallback &&
              r.language == i18n::Language::En &&
              state.fallback_count == 1,
          "missing zh falls back explicitly and counted");
  }
  check(contains(i18n::set_language(
                     &state, static_cast<i18n::Language>(7)),
                 "LanguageValueRefused") &&
            state.current == i18n::Language::ZhCn,
        "invalid language value refused, state untouched");
  {
    i18n::Language parsed = i18n::Language::En;
    check(i18n::parse_language_tag("zh-CN", &parsed).empty() &&
              parsed == i18n::Language::ZhCn,
          "parse zh-CN tag");
    check(i18n::parse_language_tag("en", &parsed).empty() &&
              parsed == i18n::Language::En,
          "parse en tag");
    check(contains(i18n::parse_language_tag("zh", &parsed),
                   "LanguageTagRefused"),
          "bare zh tag refused by name");
    check(contains(i18n::parse_language_tag("fr", &parsed),
                   "LanguageTagRefused"),
          "unsupported tag refused by name");
  }

  // Serialization round-trips (state + table),
  // determinism and transactional refusal.
  {
    const i18n::SerializeResult ser =
        i18n::serialize_state(state);
    check(ser.ok(), "state serializes");
    i18n::I18nState back;
    check(i18n::deserialize_state(ser.text, &back).empty() &&
              back == state,
          "state round-trip equal");
    check(i18n::serialize_state(back).text == ser.text,
          "state serialization deterministic");
    i18n::I18nState untouched = state;
    check(contains(i18n::deserialize_state(
                       "i18n106-state v1\nlanguage=fr\n"
                       "switches=0\nfallbacks=0\n"
                       "window_open=false\n",
                       &untouched),
                   "StateDeserializeInvalid") &&
              untouched == state,
          "bad state parse refused, target untouched");
    check(contains(i18n::deserialize_state(
                       ser.text + "extra\n", &untouched),
                   "StateDeserializeInvalid"),
          "trailing state line refused");
  }
  {
    const i18n::SerializeResult ser =
        i18n::serialize_table(table);
    check(ser.ok(), "table serializes");
    i18n::Table back;
    check(i18n::deserialize_table(ser.text, &back).empty() &&
              back == table,
          "table round-trip equal (zh bytes preserved)");
    check(i18n::serialize_table(back).text == ser.text,
          "table serialization deterministic");
    check(i18n::validate_against_sources(back, registry)
              .empty(),
          "round-tripped table still 1:1 with sources");
    i18n::Table untouched = table;
    std::string tampered = ser.text;
    const std::size_t at = tampered.find("count=111");
    check(at != std::string::npos, "count line present");
    tampered.replace(at, 9, "count=110");
    check(contains(i18n::deserialize_table(tampered, &untouched),
                   "TableDeserializeInvalid") &&
              untouched == table,
          "tampered count refused, target untouched");
  }

  // Codepoint collection (font-independent part).
  const i18n::CodepointSet set =
      i18n::collect_zh_codepoints(table);
  check(set.ok(), "zh codepoints collected");
  check(std::is_sorted(set.codepoints.begin(),
                       set.codepoints.end()) &&
            std::adjacent_find(set.codepoints.begin(),
                               set.codepoints.end()) ==
                set.codepoints.end(),
        "codepoint set sorted and unique");
  check(set.ascii_count + set.cjk_count + set.other_count ==
            set.codepoints.size(),
        "codepoint classes sum to total");
  check(set.cjk_count > 100, "substantial CJK codepoint set");
  std::printf(
      "I18n106Codepoints total=%zu ascii=%zu cjk=%zu "
      "other=%zu\n",
      set.codepoints.size(), set.ascii_count, set.cjk_count,
      set.other_count);

  if (!file_exists(kNoto)) {
    std::printf("SKIP Noto Sans CJK not present; checks=%d "
                "fail=%d\n",
                g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
  }

  // Real cmap coverage via cut 103, font read-only
  // in place.
  cjk103::ParsedFont parsed =
      cjk103::open_system_font_readonly(kNoto);
  check(parsed.ok(), "noto parsed read-only via cut103");
  if (!parsed.ok()) {
    std::printf("error=%s checks=%d fail=%d\n",
                parsed.error.c_str(), g_checks, g_fail);
    return 1;
  }
  const i18n::CoverageReport coverage =
      i18n::coverage_for_table(parsed, table);
  std::printf("%s\n", i18n::describe_coverage(coverage).c_str());
  check(coverage.ok(), "coverage report ok");
  check(coverage.total == set.codepoints.size(),
        "coverage total equals collected set");
  check(coverage.covered + coverage.missing.size() ==
            coverage.total,
        "covered + missing equals total");
  check(coverage.full(),
        "all zh copy codepoints covered by real cmap");
  check(i18n::require_full_coverage(coverage).empty(),
        "full coverage requirement passes");
  check(!coverage.font_copied, "coverage font not copied");
  {
    // Missing glyphs are named, never silent.
    const i18n::CoverageReport partial =
        i18n::coverage_for_codepoints(
            parsed, {0x6587, 0x10FFFF});
    check(partial.ok() && partial.total == 2 &&
              partial.covered == 1 &&
              partial.missing.size() == 1 &&
              partial.missing[0] == 0x10FFFF,
          "unmapped codepoint reported missing");
    check(contains(i18n::require_full_coverage(partial),
                   "MissingGlyphsRefused") &&
              contains(i18n::require_full_coverage(partial),
                       "U+10FFFF"),
          "missing glyph named in refusal");
    check(contains(i18n::describe_coverage(partial),
                   "missing_codepoints=U+10FFFF"),
          "missing glyph named in describe");
    cjk103::ParsedFont bad;
    bad.error = "Cjk103:test";
    check(contains(i18n::coverage_for_table(bad, table).error,
                   "FontNotUsable"),
          "unusable font coverage refused by name");
  }

  // Headless Chinese menu frame via cut-105 atlas.
  cjk104::CffFont font =
      cjk104::open_system_cff_font_readonly(kNoto);
  check(font.ok(), "noto cff font opens read-only");
  if (!font.ok()) {
    std::printf("error=%s checks=%d fail=%d\n",
                font.error.c_str(), g_checks, g_fail);
    return 1;
  }
  {
    i18n::Table bad = table;
    bad.entries.erase(
        std::remove_if(bad.entries.begin(), bad.entries.end(),
                       [](const i18n::Entry& e) {
                         return e.key == "menu.file";
                       }),
        bad.entries.end());
    check(contains(
              i18n::render_zh_menu_frame(bad, font, 28.0f).error,
              "FrameKeyUnknownRefused"),
          "frame with missing menu key refused by name");
  }
  i18n::ZhFrame frame =
      i18n::render_zh_menu_frame(table, font, 28.0f);
  check(frame.ok(), "zh menu frame renders headless");
  if (!frame.ok()) {
    std::printf("error=%s checks=%d fail=%d\n",
                frame.error.c_str(), g_checks, g_fail);
    return 1;
  }
  std::printf("%s\n", i18n::describe_frame(frame).c_str());
  std::printf("%s\n", cjk105::describe_merge(frame.merge).c_str());
  check(contains(i18n::describe_frame(frame),
                 "gpu_upload=NOT_VERIFIED"),
        "frame describe keeps NOT_VERIFIED");
  check(frame.menu_titles_zh.size() == 5 &&
            frame.menu_titles_zh[0] == "文件" &&
            frame.menu_titles_zh[4] == "窗口",
        "frame menu titles zh");
  check(frame.panel_titles_zh.size() == 12,
        "frame panel titles 5+7");
  check(frame.atlas_glyphs > 0 &&
            frame.atlas_glyphs <= cjk105::kMaxAtlasGlyphs,
        "atlas glyphs inside cut105 cap");
  check(frame.glyph_quads == 63,
        "63 glyph quads (menus 10 + rows 28 + 25)");
  check(frame.draw_cmds >= 1 && frame.total_vtx >= 4 * 65 &&
            frame.total_idx >= 6 * 65,
        "draw data covers bg + separator + glyph quads");
  bool readback_clean = true;
  for (const cjk105::AtlasEntry& e : frame.merge.entries)
    if (e.readback_mismatches != 0 || e.rgba_mismatches != 0 ||
        e.glyph_id == 0)
      readback_clean = false;
  check(readback_clean,
        "atlas entries pixel-exact readback, real glyph ids");
  check(frame.text_nonzero > 2000, "frame text ink substantial");
  const double ink_ratio =
      static_cast<double>(frame.text_nonzero) /
      static_cast<double>(frame.source_nonzero);
  check(ink_ratio > 0.95 && ink_ratio < 1.05,
        "frame text ink matches source glyph ink");
  const double alpha_ratio =
      static_cast<double>(frame.text_alpha_sum) /
      static_cast<double>(frame.source_alpha_sum);
  check(alpha_ratio > 0.95 && alpha_ratio < 1.05,
        "frame text alpha matches source glyph alpha");
  check(frame.nonzero_pixels > frame.text_nonzero,
        "separator ink present beyond text ink");
  {
    i18n::ZhFrame again =
        i18n::render_zh_menu_frame(table, font, 28.0f);
    check(again.ok() && again.ink == frame.ink &&
              again.merge.atlas_hash == frame.merge.atlas_hash,
          "second frame identical pixels and atlas hash");
  }

  // Evidence PNGs: Chinese menu frame + atlas.
  const std::string dir =
      "docs/reports/m8-m11-advance106-20261227";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  const std::string frame_path =
      dir + "/i18n106_zh_menu_frame.png";
  check(cjk104::write_alpha_png(frame_path, frame.width,
                                frame.height, frame.ink)
              .empty(),
        "frame evidence png written");
  const std::vector<std::uint8_t> frame_png =
      read_all(frame_path);
  check(png_sig_ok(frame_png), "frame png signature");
  check(png_be32(frame_png, 16) ==
                static_cast<std::uint32_t>(frame.width) &&
            png_be32(frame_png, 20) ==
                static_cast<std::uint32_t>(frame.height),
        "frame png IHDR dimensions");
  check(frame_png.size() > 1000 && frame_png.size() < 400000,
        "frame png size sane");
  const std::vector<std::uint8_t> atlas_alpha =
      cjk105::atlas_alpha_copy(frame.merge);
  check(atlas_alpha.size() ==
            static_cast<std::size_t>(frame.merge.tex_width) *
                frame.merge.tex_height,
        "atlas alpha copy size");
  const std::string atlas_path =
      dir + "/i18n106_atlas_alpha8.png";
  check(cjk104::write_alpha_png(atlas_path,
                                frame.merge.tex_width,
                                frame.merge.tex_height,
                                atlas_alpha)
              .empty(),
        "atlas evidence png written");
  const std::vector<std::uint8_t> atlas_png =
      read_all(atlas_path);
  check(png_sig_ok(atlas_png), "atlas png signature");
  check(png_be32(atlas_png, 16) ==
                static_cast<std::uint32_t>(
                    frame.merge.tex_width) &&
            png_be32(atlas_png, 20) ==
                static_cast<std::uint32_t>(
                    frame.merge.tex_height),
        "atlas png IHDR dimensions");
  std::printf(
      "EVIDENCE frame_png=%s bytes=%zu canvas=%dx%d "
      "text_nonzero=%llu source_nonzero=%llu "
      "text_alpha=%llu source_alpha=%llu | "
      "atlas_png=%s bytes=%zu atlas=%dx%d glyphs=%zu "
      "hash=%llu | coverage total=%zu covered=%zu "
      "missing=%zu\n",
      frame_path.c_str(), frame_png.size(), frame.width,
      frame.height,
      static_cast<unsigned long long>(frame.text_nonzero),
      static_cast<unsigned long long>(frame.source_nonzero),
      static_cast<unsigned long long>(frame.text_alpha_sum),
      static_cast<unsigned long long>(frame.source_alpha_sum),
      atlas_path.c_str(), atlas_png.size(),
      frame.merge.tex_width, frame.merge.tex_height,
      frame.atlas_glyphs,
      static_cast<unsigned long long>(frame.merge.atlas_hash),
      coverage.total, coverage.covered,
      coverage.missing.size());

  std::printf("editor106 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
