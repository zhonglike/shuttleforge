// 102nd cut B group: editor CJK glyphs into the
// atlas, data layer -- read-only system-font probe
// (Linux Noto Sans CJK / DejaVu, Windows Microsoft
// YaHei / SimSun, macOS PingFang / Hiragino; never
// copied, bundled or redistributed, DejaVu marked
// non-CJK so a Latin-only host is a named refusal),
// deterministic shelf packing of a common-hanzi +
// kana + sampled-hangul codepoint set into atlas
// pages, coverage statistics with every missing
// glyph named (never silently dropped), strict
// checksummed serialisation whose deserialise
// re-packs and refuses tampering. Own main, single
// TU, header-only. Glyph pixel rasterisation, real
// GPU atlas upload and real-window CJK rendering
// NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   -Werror tests/test_editor102.cpp -o /tmp/t102
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cjk102.h"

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
bool near(double a, double b, double eps = 1e-6) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
// FNV-1a, to forge a matching checksum over a
// tampered payload and prove the re-pack check
// still refuses it.
std::string forged_checksum(std::string text) {
  const std::size_t at = text.rfind("\nchecksum=");
  const std::string payload = text.substr(0, at + 1);
  std::uint64_t hash = 1469598103934665603ull;
  for (unsigned char c : payload) {
    hash ^= c;
    hash *= 1099511628211ull;
  }
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(hash));
  return payload + "checksum=" + buf + "\n";
}

namespace cjk = wf::editor::cjk102;
using cjk::AtlasParams;
using cjk::AtlasPlan;
using cjk::CodepointRange;
using cjk::FontPlatform;
using cjk::GlyphRequest;

cjk::FontProbeResult usable_probe(const std::string& path) {
  cjk::FontProbeResult result;
  result.path = path;
  result.exists = true;
  result.is_regular_file = true;
  result.readable = true;
  result.size_bytes = 12345678;
  return result;
}
cjk::FontProbeResult absent_probe(const std::string& path) {
  cjk::FontProbeResult result;
  result.path = path;
  return result;
}

void test_caliber_and_candidates() {
  check(!cjk::kRealWindowVerified && !cjk::kRealGpuVerified &&
            !cjk::kGlyphRasterized &&
            !cjk::kAtlasPixelsRasterized && !cjk::kFontBundled &&
            !cjk::kFontCopied && !cjk::kFontRedistributed,
        "caliber flags all false");

  const auto linux =
      cjk::system_font_candidates(FontPlatform::Linux);
  const auto windows =
      cjk::system_font_candidates(FontPlatform::Windows);
  const auto macos =
      cjk::system_font_candidates(FontPlatform::MacOS);
  check(linux.size() >= 6 && windows.size() >= 3 &&
            macos.size() >= 2,
        "candidate tables populated per platform");
  check(cjk::system_font_candidates(FontPlatform::Unknown)
            .empty(),
        "unknown platform has no candidates");
  const auto has_family = [](const std::vector<cjk::FontCandidate>& v,
                             const char* family) {
    for (const auto& c : v)
      if (c.family == family) return true;
    return false;
  };
  check(has_family(linux, "Noto Sans CJK"), "linux Noto Sans CJK");
  check(has_family(linux, "DejaVu Sans"), "linux DejaVu listed");
  check(has_family(windows, "Microsoft YaHei"),
        "windows Microsoft YaHei");
  check(has_family(windows, "SimSun"), "windows SimSun");
  check(has_family(macos, "PingFang SC"), "macos PingFang");
  check(has_family(macos, "Hiragino Sans GB"),
        "macos Hiragino");
  for (const auto* table : {&linux, &windows, &macos}) {
    for (const auto& candidate : *table) {
      check(!contains(candidate.path, "/home/") &&
                !contains(candidate.path, "/Users/") &&
                !contains(candidate.path, "C:\\Users"),
            "no personal directory in candidate path");
      const bool dejavu =
          contains(candidate.family, "DejaVu");
      check(candidate.expects_cjk == !dejavu,
            "only DejaVu is marked non-CJK");
    }
  }
  check(cjk::current_platform() != FontPlatform::Unknown ||
            true,
        "current platform callable");
}

void test_probe_selection() {
  // Nothing present: named refusal with tried count.
  const auto none = cjk::select_system_cjk_font(
      FontPlatform::Linux, absent_probe);
  check(!none.ok() && contains(none.error, "Cjk102FontMissing") &&
            contains(none.error, "platform=linux") &&
            contains(none.error, "bundled=false"),
        "missing font named refusal");
  check(none.tried ==
            cjk::system_font_candidates(FontPlatform::Linux)
                .size(),
        "tried counts every candidate");
  check(!none.bundled && !none.copied && !none.redistributed &&
            !none.glyph_coverage_probed,
        "selection caliber flags false");
  check(contains(cjk::describe_selection(none),
                 "glyph_rasterized=false") &&
            contains(cjk::describe_selection(none),
                     "real_window=NOT_VERIFIED"),
        "describe missing selection honest");

  // Only DejaVu present: distinct named refusal, a
  // Latin fallback never satisfies CJK.
  const auto dejavu_only = cjk::select_system_cjk_font(
      FontPlatform::Linux, [](const std::string& path) {
        return contains(path, "DejaVu") ? usable_probe(path)
                                        : absent_probe(path);
      });
  check(!dejavu_only.ok() &&
            contains(dejavu_only.error, "Cjk102OnlyNonCjkFont") &&
            contains(dejavu_only.error,
                     "latin_fallback_does_not_cover_cjk"),
        "DejaVu-only host refused by name");
  check(dejavu_only.usable_non_cjk == 2 &&
            dejavu_only.usable_cjk == 0,
        "DejaVu counted as non-CJK usable");

  // First usable CJK candidate wins, in table order.
  const auto picked = cjk::select_system_cjk_font(
      FontPlatform::Windows, [](const std::string& path) {
        return contains(path, "simsun") ? usable_probe(path)
                                        : absent_probe(path);
      });
  check(picked.ok() && picked.selected.family == "SimSun" &&
            picked.probe.usable(),
        "first usable CJK candidate selected");
  check(contains(cjk::describe_selection(picked),
                 "family=SimSun") &&
            contains(cjk::describe_selection(picked),
                     "glyph_coverage_probed=false"),
        "describe selection names family, no cmap claim");

  // Exists but unreadable / empty / not a file: not
  // usable, never selected.
  const auto unreadable = cjk::select_system_cjk_font(
      FontPlatform::MacOS, [](const std::string& path) {
        cjk::FontProbeResult r = usable_probe(path);
        r.readable = false;
        return r;
      });
  check(!unreadable.ok() &&
            contains(unreadable.error, "Cjk102FontMissing"),
        "unreadable font not selected");
  const auto empty_file = cjk::select_system_cjk_font(
      FontPlatform::MacOS, [](const std::string& path) {
        cjk::FontProbeResult r = usable_probe(path);
        r.size_bytes = 0;
        return r;
      });
  check(!empty_file.ok(), "empty font file not selected");

  // Real read-only probe on this host: whatever it
  // finds, the result must be self-consistent.
  // (No assertion that a CJK font exists here.)
  const FontPlatform host = cjk::current_platform();
  const auto real = cjk::select_system_cjk_font(host);
  if (real.ok()) {
    check(real.probe.exists && real.probe.is_regular_file &&
              real.probe.readable && real.probe.size_bytes > 0,
          "real probe selection is an observed file");
    check(real.selected.expects_cjk,
          "real selection expects CJK");
  } else {
    check(contains(real.error, "Cjk102"),
          "real probe refusal is named");
  }
  std::printf("host probe: %s\n",
              cjk::describe_selection(real).c_str());
}

void test_codepoint_sets() {
  const auto hanzi = cjk::common_hanzi_codepoints();
  check(hanzi.size() > 150, "common hanzi subset size");
  check(std::is_sorted(hanzi.begin(), hanzi.end()) &&
            std::adjacent_find(hanzi.begin(), hanzi.end()) ==
                hanzi.end(),
        "hanzi sorted unique");
  const auto has = [](const std::vector<std::uint32_t>& v,
                      std::uint32_t cp) {
    return std::binary_search(v.begin(), v.end(), cp);
  };
  check(has(hanzi, 0x4E2D), "hanzi contains U+4E2D zhong");
  check(has(hanzi, 0x6587), "hanzi contains U+6587 wen");
  check(has(hanzi, 0x5B57), "hanzi contains U+5B57 zi");
  for (std::uint32_t cp : hanzi)
    check(std::string(cjk::script_name(cp)) == "cjk_unified",
          "hanzi all in cjk_unified");

  const auto requested = cjk::default_requested_codepoints();
  check(requested.size() > hanzi.size() + 300,
        "default set adds kana/punct/fullwidth/hangul");
  check(std::is_sorted(requested.begin(), requested.end()) &&
            std::adjacent_find(requested.begin(),
                               requested.end()) ==
                requested.end(),
        "default set sorted unique");
  check(has(requested, 0x3042), "hiragana U+3042 requested");
  check(has(requested, 0x30A2), "katakana U+30A2 requested");
  check(has(requested, 0xAC00), "hangul first syllable sampled");
  check(has(requested, 0xD7A3), "hangul last syllable sampled");
  check(has(requested, 0x3002), "CJK full stop requested");
  check(has(requested, 0xFF21), "fullwidth A requested");
  std::size_t hangul = 0;
  for (std::uint32_t cp : requested)
    if (std::string(cjk::script_name(cp)) == "hangul") ++hangul;
  check(hangul > 80 && hangul < 200,
        "hangul is a sample, not the full block");
  for (std::uint32_t cp : requested)
    check(cjk::valid_codepoint(cp), "default cp valid");

  // Strict UTF-8.
  std::vector<std::uint32_t> decoded;
  check(cjk::decode_utf8_strict("A\xE4\xB8\xAD", &decoded)
            .empty() &&
            decoded.size() == 2 && decoded[1] == 0x4E2D,
        "utf8 decode hanzi");
  check(contains(cjk::decode_utf8_strict("\xFF", &decoded),
                 "Cjk102Utf8Invalid"),
        "utf8 invalid byte named");
  check(contains(
            cjk::decode_utf8_strict("\xE4\xB8", &decoded),
            "Cjk102Utf8Invalid"),
        "utf8 truncated sequence named");
  check(contains(cjk::decode_utf8_strict(
                     "\xED\xA0\x80", &decoded),
                 "Cjk102Utf8Invalid"),
        "utf8 surrogate named");

  // Range expansion with cap.
  std::vector<std::uint32_t> expanded;
  check(cjk::expand_ranges({{0x3041, 0x3043}}, 10, &expanded)
                .empty() &&
            expanded.size() == 3,
        "expand small range");
  check(contains(cjk::expand_ranges({{0x4E00, 0x9FFF}}, 100,
                                    &expanded),
                 "Cjk102RangeExpansionTooLarge"),
        "expand over cap refused, not truncated");
  check(contains(cjk::expand_ranges({{0xD800, 0xDFFF}}, 100000,
                                    &expanded),
                 "Surrogates"),
        "expand surrogate range refused");
  check(contains(cjk::expand_ranges({{0x9FFF, 0x4E00}}, 100,
                                    &expanded),
                 "Cjk102RangeInvalid"),
        "expand reversed range refused");
}

void test_param_validation() {
  check(cjk::validate_params(AtlasParams{}).empty(),
        "default params valid");
  const auto bad = [](AtlasParams params, const char* needle,
                      const char* what) {
    check(contains(cjk::validate_params(params), needle), what);
  };
  AtlasParams p;
  p.page_width = 1000;
  bad(p, "Cjk102PageSizeInvalid:page_width=1000",
      "non-power-of-two page refused");
  p = AtlasParams{};
  p.page_height = 32;
  bad(p, "Cjk102PageSizeInvalid:page_height=32",
      "tiny page refused");
  p = AtlasParams{};
  p.page_width = 8192;
  bad(p, "Cjk102PageSizeInvalid", "huge page refused");
  p = AtlasParams{};
  p.margin = -1;
  bad(p, "Cjk102MarginInvalid", "negative margin refused");
  p = AtlasParams{};
  p.margin = 65;
  bad(p, "Cjk102MarginInvalid", "oversize margin refused");
  p = AtlasParams{};
  p.page_width = 64;
  p.page_height = 64;
  p.margin = 32;
  bad(p, "Cjk102MarginConsumesPage",
      "margin consuming page refused");
  p = AtlasParams{};
  p.padding = 17;
  bad(p, "Cjk102PaddingInvalid", "oversize padding refused");
  p = AtlasParams{};
  p.font_size_px = 0.0f;
  bad(p, "Cjk102FontSizeInvalid", "zero font size refused");
  p = AtlasParams{};
  p.font_size_px = std::numeric_limits<float>::quiet_NaN();
  bad(p, "Cjk102FontSizeInvalid", "NaN font size refused");
  p = AtlasParams{};
  p.font_size_px = 200.0f;
  bad(p, "Cjk102FontSizeInvalid", "huge font size refused");
  p = AtlasParams{};
  p.max_pages = 0;
  bad(p, "Cjk102MaxPagesInvalid", "zero page budget refused");
  p = AtlasParams{};
  p.max_pages = 65;
  bad(p, "Cjk102MaxPagesInvalid", "huge page budget refused");
}

AtlasPlan pack_default(
    const std::vector<CodepointRange>& coverage) {
  return cjk::pack_atlas(
      cjk::requests_for_codepoints(
          cjk::default_requested_codepoints()),
      AtlasParams{}, coverage);
}

void test_packing_coverage() {
  // Full authored CJK coverage: everything placed.
  const AtlasPlan full =
      pack_default(cjk::authored_expected_cjk_coverage());
  check(full.ok(), "full-coverage pack ok");
  check(full.missing.empty() &&
            full.covered() == full.requested_unique() &&
            near(full.coverage_percent(), 100.0),
        "full coverage 100 percent");
  check(full.page_count >= 1 && full.page_count <= 4,
        "default set packs into few pages");
  check(cjk::validate_plan(full).empty(), "full plan valid");
  check(!full.glyph_rasterized && !full.real_window &&
            !full.real_gpu,
        "plan caliber flags false");
  check(full.occupancy_percent() > 0.0 &&
            full.occupancy_percent() < 100.0,
        "occupancy sane");
  const auto* zhong = full.find_placement(0x4E2D);
  check(zhong != nullptr && zhong->width == 26 &&
            zhong->height == 26,
        "hanzi cell is 1em at 26px");
  check(full.find_placement(0x10FFFF) == nullptr,
        "unrequested cp has no placement");
  std::printf("full coverage: %s\n",
              cjk::describe_plan(full).c_str());
  for (const auto& entry : cjk::coverage_by_script(full)) {
    std::printf("  script %-16s requested=%zu covered=%zu "
                "missing=%zu percent=%.2f\n",
                entry.script.c_str(), entry.requested,
                entry.covered, entry.missing, entry.percent());
    check(entry.missing == 0 && near(entry.percent(), 100.0),
          "per-script full coverage");
  }

  // Basic Latin only (the ProggyClean status quo):
  // every CJK glyph named missing, none dropped.
  const AtlasPlan latin_only =
      pack_default(cjk::basic_latin_coverage());
  check(latin_only.ok(), "latin-only pack still runs");
  check(latin_only.covered() == 0 &&
            latin_only.missing.size() ==
                latin_only.requested_unique() &&
            near(latin_only.coverage_percent(), 0.0),
        "latin-only coverage zero, all accounted");
  check(latin_only.page_count == 0, "no pages when none placed");
  bool all_named = true;
  for (const auto& missing : latin_only.missing)
    all_named = all_named &&
                missing.reason ==
                    cjk::MissingReason::NoGlyphCoverage &&
                contains(missing.name(), "Cjk102MissingGlyph:U+");
  check(all_named, "every missing glyph named with reason");
  check(cjk::validate_plan(latin_only).empty(),
        "latin-only plan valid");
  std::printf("latin only: %s\n",
              cjk::describe_plan(latin_only).c_str());

  // Empty coverage claim: same honesty, no glyph
  // packs on font presence alone.
  const AtlasPlan no_claim = pack_default({});
  check(no_claim.covered() == 0 &&
            no_claim.missing.size() ==
                no_claim.requested_unique(),
        "empty coverage packs nothing");

  // Partial coverage: hanzi covered, kana/hangul not.
  const AtlasPlan partial =
      pack_default({{0x4E00, 0x9FFF}, {0x3000, 0x303F}});
  check(partial.covered() > 0 && !partial.missing.empty() &&
            partial.coverage_percent() > 0.0 &&
            partial.coverage_percent() < 100.0,
        "partial coverage between 0 and 100");
  for (const auto& entry : cjk::coverage_by_script(partial)) {
    if (entry.script == "cjk_unified")
      check(entry.missing == 0, "hanzi fully covered partial");
    if (entry.script == "hiragana" || entry.script == "hangul")
      check(entry.covered == 0 && entry.missing > 0,
            "kana/hangul missing in partial");
  }
  std::printf("partial: %s\n",
              cjk::describe_plan(partial).c_str());
}

void test_packing_edges() {
  const auto coverage = cjk::authored_expected_cjk_coverage();
  // Duplicates deduplicated and counted.
  std::vector<GlyphRequest> dup =
      cjk::requests_for_codepoints({0x4E2D, 0x6587, 0x4E2D});
  const AtlasPlan dedup =
      cjk::pack_atlas(dup, AtlasParams{}, coverage);
  check(dedup.ok() && dedup.requested_total == 3 &&
            dedup.requested_unique() == 2 &&
            dedup.duplicates_removed == 1 &&
            dedup.covered() == 2,
        "duplicates deduplicated and counted");

  // Conflicting metrics for one codepoint refused.
  const AtlasPlan conflict = cjk::pack_atlas(
      {{0x4E2D, 26, 26}, {0x4E2D, 13, 13}}, AtlasParams{},
      coverage);
  check(contains(conflict.error, "Cjk102GlyphMetricsConflict"),
        "conflicting metrics refused by name");
  // Partial metrics refused.
  check(contains(cjk::pack_atlas({{0x4E2D, 26, 0}},
                                 AtlasParams{}, coverage)
                     .error,
                 "Cjk102GlyphMetricsPartial"),
        "partial metrics refused");
  // Invalid codepoints refused.
  check(contains(cjk::pack_atlas({{0xD800, 0, 0}},
                                 AtlasParams{}, coverage)
                     .error,
                 "Cjk102CodepointInvalid"),
        "surrogate request refused");
  check(contains(cjk::pack_atlas({{0, 0, 0}}, AtlasParams{},
                                 coverage)
                     .error,
                 "Cjk102CodepointInvalid"),
        "NUL request refused");
  check(contains(
            cjk::pack_atlas({{0x110000, 0, 0}}, AtlasParams{},
                            coverage)
                .error,
            "Cjk102CodepointInvalid"),
        "out-of-range request refused");
  // Bad params surface through pack.
  AtlasParams bad_params;
  bad_params.page_width = 1000;
  check(contains(cjk::pack_atlas(dup, bad_params, coverage)
                     .error,
                 "Cjk102PageSizeInvalid"),
        "pack validates params");
  // Bad coverage ranges refused.
  check(contains(cjk::pack_atlas(dup, AtlasParams{},
                                 {{0xD800, 0xDFFF}})
                     .error,
                 "Surrogates"),
        "surrogate coverage refused");
  // Overlapping coverage ranges merge.
  const AtlasPlan merged = cjk::pack_atlas(
      dup, AtlasParams{},
      {{0x4E00, 0x6000}, {0x5000, 0x9FFF}, {0x3000, 0x303F}});
  check(merged.ok() && merged.coverage_ranges.size() == 2 &&
            merged.coverage_ranges[1].first == 0x4E00 &&
            merged.coverage_ranges[1].last == 0x9FFF,
        "coverage ranges merged and sorted");

  // Glyph larger than the usable page: named
  // missing, the rest still pack.
  AtlasParams small;
  small.page_width = 64;
  small.page_height = 64;
  const AtlasPlan too_large = cjk::pack_atlas(
      {{0x4E2D, 100, 100}, {0x6587, 0, 0}}, small, coverage);
  check(too_large.ok() && too_large.covered() == 1 &&
            too_large.missing.size() == 1 &&
            too_large.missing[0].reason ==
                cjk::MissingReason::GlyphTooLargeForPage,
        "oversize glyph named missing, rest pack");

  // Page budget exhausted: named missing in
  // deterministic order, accounting exact.
  AtlasParams one_page;
  one_page.page_width = 128;
  one_page.page_height = 128;
  one_page.max_pages = 1;
  const AtlasPlan budgeted = cjk::pack_atlas(
      cjk::requests_for_codepoints(
          cjk::default_requested_codepoints()),
      one_page, coverage);
  check(budgeted.ok() && budgeted.page_count == 1 &&
            budgeted.covered() > 0 && !budgeted.missing.empty(),
        "page budget caps pages");
  bool budget_reason = true;
  for (const auto& missing : budgeted.missing)
    budget_reason =
        budget_reason &&
        missing.reason ==
            cjk::MissingReason::PageBudgetExhausted;
  check(budget_reason, "budget missing reason named");
  check(budgeted.covered() + budgeted.missing.size() ==
            budgeted.requested_unique(),
        "budget accounting exact");
  check(cjk::validate_plan(budgeted).empty(),
        "budgeted plan valid");

  // Empty request set is a valid empty plan.
  const AtlasPlan empty =
      cjk::pack_atlas({}, AtlasParams{}, coverage);
  check(empty.ok() && empty.page_count == 0 &&
            near(empty.coverage_percent(), 100.0),
        "empty request set valid");

  // Latin glyphs derive a narrower cell.
  const AtlasPlan latin = cjk::pack_atlas(
      cjk::requests_for_codepoints({0x41, 0x4E2D}),
      AtlasParams{}, coverage);
  const auto* a = latin.find_placement(0x41);
  check(a != nullptr && a->width == 16 && a->height == 26,
        "latin cell 0.6em wide");
}

void test_determinism() {
  const auto coverage = cjk::authored_expected_cjk_coverage();
  std::vector<GlyphRequest> forward =
      cjk::requests_for_codepoints(
          cjk::default_requested_codepoints());
  std::vector<GlyphRequest> shuffled = forward;
  // Deterministic shuffle: reverse + rotate.
  std::reverse(shuffled.begin(), shuffled.end());
  std::rotate(shuffled.begin(), shuffled.begin() + 37,
              shuffled.end());
  std::vector<CodepointRange> coverage_shuffled = coverage;
  std::reverse(coverage_shuffled.begin(),
               coverage_shuffled.end());
  const AtlasPlan a =
      cjk::pack_atlas(forward, AtlasParams{}, coverage);
  const AtlasPlan b = cjk::pack_atlas(
      shuffled, AtlasParams{}, coverage_shuffled);
  check(a == b, "input order does not change the plan");
  const auto sa = cjk::serialize_plan(a);
  const auto sb = cjk::serialize_plan(b);
  check(sa.ok() && sb.ok() && sa.text == sb.text,
        "serialisation byte-identical across input order");
  check(cjk::serialize_plan(a).text == sa.text,
        "serialisation deterministic on repeat");
}

void test_serialisation() {
  const AtlasPlan plan =
      pack_default(cjk::authored_expected_cjk_coverage());
  const auto serialised = cjk::serialize_plan(plan);
  check(serialised.ok() && !serialised.glyph_rasterized,
        "serialise ok, caliber false");
  check(contains(serialised.text, "cjk102-atlas v1") &&
            contains(serialised.text, "glyph_rasterized=0") &&
            contains(serialised.text, "checksum="),
        "serialised form carries header/flags/checksum");
  AtlasPlan round_trip;
  check(cjk::deserialize_plan(serialised.text, &round_trip)
            .empty() &&
            round_trip == plan,
        "round trip reproduces plan exactly");

  // Latin-only (all missing) also round-trips.
  const AtlasPlan latin_only =
      pack_default(cjk::basic_latin_coverage());
  AtlasPlan latin_rt;
  check(cjk::deserialize_plan(
            cjk::serialize_plan(latin_only).text, &latin_rt)
                .empty() &&
            latin_rt == latin_only,
        "all-missing plan round-trips");

  // Tamper 1: flip a placement coordinate; the
  // checksum refuses it and the target is untouched.
  AtlasPlan target = plan;
  const std::string tampered = replaced(
      serialised.text, "placement cp=12288", "placement cp=12289");
  check(tampered != serialised.text, "tamper actually changed text");
  const std::string err =
      cjk::deserialize_plan(tampered, &target);
  check(contains(err, "Cjk102DeserializeChecksumMismatch"),
        "tampered placement refused by checksum");
  check(target == plan, "failed deserialise leaves target intact");

  // Tamper 2: same edit with a forged checksum; the
  // re-pack comparison still refuses it.
  const std::string forged = forged_checksum(tampered);
  check(contains(cjk::deserialize_plan(forged, &target),
                 "Cjk102Deserialize"),
        "forged-checksum tamper still refused");
  check(target == plan, "forged tamper leaves target intact");

  // Tamper 3: move a glyph inside the page with a
  // forged checksum (structurally plausible, but
  // not what the packer produces).
  std::string moved = serialised.text;
  const std::size_t at = moved.find(" x=");
  check(at != std::string::npos, "placement x present");
  moved.replace(at, 4, " x=3");
  check(contains(
            cjk::deserialize_plan(forged_checksum(moved),
                                  &target),
            "Cjk102DeserializeRepackMismatch"),
        "moved glyph refused by re-pack comparison");

  // Tamper 4: claim rasterised in the flags.
  const std::string claimed = forged_checksum(replaced(
      serialised.text, "glyph_rasterized=0",
      "glyph_rasterized=1"));
  check(contains(cjk::deserialize_plan(claimed, &target),
                 "caliber_flags"),
        "rasterised claim refused");

  // Truncated / garbage input refused by name.
  check(contains(cjk::deserialize_plan("", &target),
                 "Cjk102Deserialize"),
        "empty input refused");
  check(contains(cjk::deserialize_plan("hello\n", &target),
                 "Cjk102Deserialize"),
        "garbage input refused");
  check(contains(cjk::deserialize_plan(
                     serialised.text.substr(
                         0, serialised.text.size() / 2),
                     &target),
                 "Cjk102Deserialize"),
        "truncated input refused");
  check(target == plan, "target intact after all refusals");

  // Serialising an invalid plan is refused.
  AtlasPlan broken = plan;
  broken.glyph_rasterized = true;
  check(contains(cjk::serialize_plan(broken).error,
                 "Cjk102CaliberFlagSet"),
        "serialise refuses caliber-flag plan");
  AtlasPlan overlap = plan;
  if (overlap.placements.size() >= 2) {
    overlap.placements[1].x = overlap.placements[0].x;
    overlap.placements[1].y = overlap.placements[0].y;
    overlap.placements[1].page = overlap.placements[0].page;
    check(contains(cjk::validate_plan(overlap),
                   "Cjk102PlacementsOverlap"),
          "overlap detected by validation");
  }
  AtlasPlan dropped = plan;
  dropped.placements.pop_back();
  check(contains(cjk::validate_plan(dropped),
                 "Cjk102CoverageAccountingInvalid"),
        "silently dropped glyph detected");
}

void test_rasterize_refusal() {
  const AtlasPlan plan =
      pack_default(cjk::authored_expected_cjk_coverage());
  const std::string refusal = cjk::rasterize_atlas(plan);
  check(contains(refusal, "Cjk102RasterizeRefused") &&
            contains(refusal, "glyph_rasterized=false") &&
            contains(refusal, "atlas_pixels=NOT_VERIFIED") &&
            contains(refusal, "real_window=NOT_VERIFIED"),
        "rasterise refused by name, NOT_VERIFIED stated");
  check(contains(cjk::describe_plan(plan),
                 "glyph_rasterized=false") &&
            contains(cjk::describe_plan(plan),
                     "real_gpu=NOT_VERIFIED"),
        "describe plan honest caliber");
}
}  // namespace

int main() {
  test_caliber_and_candidates();
  test_probe_selection();
  test_codepoint_sets();
  test_param_validation();
  test_packing_coverage();
  test_packing_edges();
  test_determinism();
  test_serialisation();
  test_rasterize_refusal();
  std::printf("test_editor102: %d checks, %d failures\n",
              g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
