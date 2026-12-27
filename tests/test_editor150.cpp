// One-hundred-fiftieth cut B group: localization
// string-table check upgrade data layer
// (editor_i18ncheck150.h), mounted as a section of
// the existing Localization panel (panels85
// draw_localization over l10n62). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - key -> per-locale text table, extensible
//     locales, atomic batch edits (locale+entries,
//     key across locales), three placeholder
//     families ({0} / {name} / %s %d %1$s) parsed
//     strictly, named diagnostics (missing, empty,
//     extra, placeholder mismatch, placeholder
//     order, malformed, duplicate, missing base)
//     healed one at a time until summary ok,
//     per-locale coverage pure function with named
//     withheld empty-base / missing-base cases;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Localization panel frames (the real
//     draw_localization with the check section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: persistence NOT_DONE, translation
// quality not judged; real window / real click /
// GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor150.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance150-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_i18ncheck150.h"
#include "weftforge/editor/editor_localization62.h"
#include "weftforge/editor/editor_panels85.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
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
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

namespace chk = wf::editor::i18ncheck150;
namespace l62 = wf::editor::l10n62;
namespace p85 = wf::editor::panels85;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

using Pair = std::pair<std::string, std::string>;
std::vector<Pair> pairs(std::initializer_list<Pair> rows) {
  return std::vector<Pair>(rows.begin(), rows.end());
}
const chk::Diagnostic150* diag_of(
    const std::vector<chk::Diagnostic150>& diagnostics,
    chk::DiagnosticKind150 kind, const char* locale,
    const char* key) {
  for (const chk::Diagnostic150& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.locale == locale && diagnostic.key == key)
      return &diagnostic;
  return nullptr;
}
std::size_t count_kind(
    const std::vector<chk::Diagnostic150>& diagnostics,
    chk::DiagnosticKind150 kind) {
  std::size_t count = 0;
  for (const chk::Diagnostic150& diagnostic : diagnostics)
    if (diagnostic.kind == kind) ++count;
  return count;
}

void test_verdict_and_demo() {
  check(!chk::kRealWindowVerified &&
            !chk::kRealClickVerified && !chk::kGpuVerified &&
            !chk::kRegisteredAsPanel &&
            chk::kEmbeddedInLocalizationPanel &&
            chk::kEditorAppMounted &&
            !chk::kPersistenceDone &&
            !chk::kTranslationQualityJudged &&
            chk::kAuthoredTableOnly &&
            chk::kAppPanelCount150 == 68 &&
            chk::kI18nEntryCount150 == 114 &&
            chk::kCjkMergeCount150 == 359 &&
            !chk::kA3Authorized && !chk::kBeyondUeClaimed,
        "verdict flags: section, not done, not verified");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(chk::claim_persistence150(),
                 "PersistenceNotDone") &&
            contains(chk::claim_translation_quality150(),
                     "TranslationQualityNotJudged") &&
            contains(chk::claim_real_window150(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");

  const chk::State150 fallback =
      chk::make_default_state150();
  check(fallback.locales.size() == 2 &&
            fallback.locales[0] == "en" &&
            fallback.locales[1] == "zh" &&
            fallback.base_locale == "en" &&
            fallback.entries.empty() &&
            chk::validate_state150(fallback).empty() &&
            chk::diagnostics150(fallback).empty() &&
            chk::summary150(fallback).status == "ok",
        "default state en+zh empty, no diagnostics");
  const chk::Coverage150 withheld =
      chk::coverage_for150(fallback, "zh");
  check(!withheld.known && withheld.total == 0 &&
            contains(withheld.status, "CoverageWithheld") &&
            contains(withheld.status, "empty_base_table"),
        "empty base coverage withheld by name, not 0%");
  check(!chk::coverage_for150(fallback, "fr").known &&
            contains(chk::coverage_for150(fallback, "fr")
                         .status,
                     "locale_unknown"),
        "unknown locale coverage withheld by name");

  const chk::State150 demo = chk::make_demo_state150();
  check(chk::validate_state150(demo).empty(),
        "demo validates structurally");
  const chk::Summary150 summary = chk::summary150(demo);
  check(summary.locale_count == 2 &&
            summary.entry_count == 11 &&
            summary.base_key_count == 6 &&
            summary.diagnostic_count == 4 &&
            summary.missing_count == 2 &&
            summary.mismatch_count == 1 &&
            summary.extra_count == 1 &&
            summary.empty_count == 0 &&
            summary.order_count == 0 &&
            summary.malformed_count == 0 &&
            summary.duplicate_count == 0 &&
            summary.base_present &&
            summary.status == "4 diagnostics",
        "demo exactly 4 diagnostics named by kind");
  const std::vector<chk::Diagnostic150> diagnostics =
      chk::diagnostics150(demo);
  const chk::Diagnostic150* missing_quit = diag_of(
      diagnostics, chk::DiagnosticKind150::MissingTranslation,
      "zh", "menu.quit");
  const chk::Diagnostic150* missing_settings = diag_of(
      diagnostics, chk::DiagnosticKind150::MissingTranslation,
      "zh", "menu.settings");
  const chk::Diagnostic150* mismatch = diag_of(
      diagnostics,
      chk::DiagnosticKind150::PlaceholderMismatch, "zh",
      "hud.score");
  const chk::Diagnostic150* extra = diag_of(
      diagnostics, chk::DiagnosticKind150::ExtraKey, "zh",
      "legacy.only");
  check(missing_quit != nullptr &&
            missing_settings != nullptr &&
            mismatch != nullptr && extra != nullptr,
        "demo diagnostics located by locale+key");
  check(mismatch != nullptr &&
            contains(mismatch->detail, "base=[%d]") &&
            contains(mismatch->detail, "locale_ph=[%s]") &&
            contains(mismatch->detail, "missing=[%d]") &&
            contains(mismatch->detail, "extra=[%s]"),
        "mismatch names type difference %d vs %s");
  const chk::Coverage150 en_cov =
      chk::coverage_for150(demo, "en");
  const chk::Coverage150 zh_cov =
      chk::coverage_for150(demo, "zh");
  check(en_cov.known && en_cov.translated == 6 &&
            en_cov.total == 6 &&
            en_cov.basis_points == 10000 &&
            near(en_cov.percent, 100.0),
        "demo en coverage 6/6 100%");
  check(zh_cov.known && zh_cov.translated == 4 &&
            zh_cov.total == 6 &&
            zh_cov.basis_points == 6666 &&
            near(zh_cov.percent, 66.66),
        "demo zh coverage 4/6 66.66%");
  const std::vector<chk::LocaleRow150> locale_rows =
      chk::locale_rows150(demo);
  check(locale_rows.size() == 2 && locale_rows[0].is_base &&
            locale_rows[0].entry_count == 6 &&
            locale_rows[0].diagnostic_count == 0 &&
            locale_rows[0].status == "ok" &&
            locale_rows[1].entry_count == 5 &&
            locale_rows[1].diagnostic_count == 4,
        "demo locale rows read");
  const std::vector<chk::EntryRow150> entry_rows =
      chk::entry_rows150(demo);
  check(entry_rows.size() == 11 &&
            entry_rows[0].placeholders == "[{name}]" &&
            entry_rows[5].placeholders == "[%1$s,%2$d]" &&
            entry_rows[0].status == "ok",
        "demo entry rows placeholders read");
  const std::string footer = chk::describe150(demo);
  check(contains(footer, "registry=68") &&
            contains(footer, "i18n=114") &&
            contains(footer, "cjk_merge=359") &&
            contains(footer, "persistence=NOT_DONE") &&
            contains(footer, "real_window=NOT_VERIFIED") &&
            contains(footer, "diagnostics=4"),
        "footer caliber");
}

void test_placeholder_parsing() {
  const auto sigs = [](const char* text) {
    return chk::placeholder_signatures150(
        chk::parse_placeholders150(text));
  };
  check(sigs("Start {name}").size() == 1 &&
            sigs("Start {name}")[0] == "{name}",
        "brace name placeholder");
  check(sigs("Health {0}/{1}").size() == 2 &&
            sigs("Health {0}/{1}")[1] == "{1}",
        "brace index placeholders");
  check(sigs("Score %d of %s").size() == 2 &&
            sigs("Score %d of %s")[0] == "%d",
        "printf placeholders keep type");
  check(sigs("%2$d after %1$s")[0] == "%2$d",
        "positional printf keeps position and type");
  check(sigs("ratio %.2f pad %03d")[0] == "%f" &&
            sigs("ratio %.2f pad %03d")[1] == "%d",
        "printf flags width precision normalised");
  check(sigs("literal {{name}} and %% done").empty(),
        "escaped braces and percent are literals");
  check(sigs("plain text").empty() &&
            chk::parse_placeholders150("").known,
        "plain and empty text parse clean");
  const char* malformed[] = {
      "open {name",      "empty {}",     "space { }",
      "mixed {1x}",      "stray }",      "big {64}",
      "trailing %",      "unknown %q",   "zero %0$s",
      "precision %.",    "nested {{name}",
  };
  for (const char* text : malformed) {
    const chk::PlaceholderParse150 parse =
        chk::parse_placeholders150(text);
    check(!parse.known && !parse.error.empty(),
          "malformed placeholder named");
  }
  check(contains(chk::parse_placeholders150("open {name")
                     .error,
                 "unclosed_placeholder") &&
            contains(chk::parse_placeholders150("stray }")
                         .error,
                     "stray_close_brace") &&
            contains(chk::parse_placeholders150("unknown %q")
                         .error,
                     "malformed_printf"),
        "malformed defects named specifically");
}

void test_diagnostic_kinds() {
  // One authored state exercising every kind.
  chk::State150 state = chk::make_default_state150();
  const auto add = [&state](const char* locale,
                            const char* key,
                            const char* text) {
    chk::Entry150 entry;
    entry.locale = locale;
    entry.key = key;
    entry.text = text;
    state.entries.push_back(entry);
  };
  add("en", "a.one", "One {0} {1}");
  add("en", "a.two", "Two {name}");
  add("en", "a.three", "Three");
  add("zh", "a.one", "Yi {1} {0}");       // order
  add("zh", "a.two", "");                  // empty
  add("zh", "a.extra", "Duo");             // extra
  add("zh", "a.extra", "Duo again");       // duplicate
  add("zh", "a.bad", "Huai {name");        // malformed+extra
  // a.three missing in zh.
  check(chk::validate_state150(state).empty(),
        "diagnostic state still structurally valid");
  const std::vector<chk::Diagnostic150> diagnostics =
      chk::diagnostics150(state);
  check(count_kind(diagnostics,
                   chk::DiagnosticKind150::
                       MissingTranslation) == 1 &&
            count_kind(diagnostics,
                       chk::DiagnosticKind150::
                           EmptyTranslation) == 1 &&
            count_kind(diagnostics,
                       chk::DiagnosticKind150::ExtraKey) ==
                2 &&
            count_kind(diagnostics,
                       chk::DiagnosticKind150::
                           PlaceholderOrder) == 1 &&
            count_kind(diagnostics,
                       chk::DiagnosticKind150::
                           MalformedPlaceholder) == 1 &&
            count_kind(diagnostics,
                       chk::DiagnosticKind150::
                           DuplicateKey) == 1,
        "each diagnostic kind detected once by name");
  const chk::Diagnostic150* order = diag_of(
      diagnostics, chk::DiagnosticKind150::PlaceholderOrder,
      "zh", "a.one");
  check(order != nullptr &&
            contains(order->detail, "order_differs") &&
            contains(order->detail, "base=[{0},{1}]") &&
            contains(order->detail, "locale_ph=[{1},{0}]"),
        "order diagnostic names both sequences");
  const chk::Diagnostic150* duplicate = diag_of(
      diagnostics, chk::DiagnosticKind150::DuplicateKey,
      "zh", "a.extra");
  check(duplicate != nullptr &&
            contains(duplicate->detail, "count=2"),
        "duplicate diagnostic names count");

  // Missing base locale: named, coverage withheld,
  // missing/extra comparison withheld too.
  chk::State150 no_base;
  no_base.base_locale = "en";
  no_base.locales.push_back("zh");
  chk::Entry150 entry;
  entry.locale = "zh";
  entry.key = "a.one";
  entry.text = "Yi";
  no_base.entries.push_back(entry);
  const std::vector<chk::Diagnostic150> base_diags =
      chk::diagnostics150(no_base);
  check(base_diags.size() == 1 &&
            base_diags[0].kind ==
                chk::DiagnosticKind150::MissingBaseLocale &&
            contains(base_diags[0].detail, "base=en"),
        "missing base locale named alone");
  const chk::Coverage150 cov =
      chk::coverage_for150(no_base, "zh");
  check(!cov.known &&
            contains(cov.status, "base_locale_missing"),
        "missing base coverage withheld by name");
  std::string healed;
  check(chk::heal_first150(&no_base, &healed).empty() &&
            no_base.has_locale("en") &&
            chk::diagnostics150(no_base).empty() &&
            chk::summary150(no_base).status == "ok",
        "missing base healed by seeding base locale");

  // Heal the demo one diagnostic at a time.
  chk::State150 demo = chk::make_demo_state150();
  std::size_t steps = 0;
  while (!chk::diagnostics150(demo).empty() && steps < 16) {
    const std::size_t before =
        chk::diagnostics150(demo).size();
    std::string name;
    check(chk::heal_first150(&demo, &name).empty() &&
              !name.empty(),
          "heal step succeeds named");
    check(chk::diagnostics150(demo).size() < before,
          "heal step strictly reduces diagnostics");
    ++steps;
  }
  check(steps == 4 && chk::summary150(demo).status == "ok",
        "demo healed in 4 steps summary ok");
  const chk::Coverage150 healed_cov =
      chk::coverage_for150(demo, "zh");
  check(healed_cov.known && healed_cov.translated == 6 &&
            near(healed_cov.percent, 100.0),
        "healed zh coverage 6/6");
  check(contains(chk::heal_first150(&demo, nullptr),
                 "NoDiagnostic"),
        "heal with none left refused by name");
}

void test_edits_and_refusals() {
  chk::State150 state = chk::make_default_state150();
  const auto refused = [&state](const std::string& error,
                                const char* needle,
                                const char* what) {
    check(!error.empty() && contains(error, needle), what);
  };
  // Atomic key add across locales.
  check(chk::add_key150(
            &state, "menu.start",
            pairs({{"en", "Start {name}"},
                   {"zh", "Kai shi {name}"}}))
            .empty() &&
            state.entries.size() == 2 &&
            chk::diagnostics150(state).empty(),
        "add key across locales atomically");
  // Key in base alone would create missing zh.
  std::string before = chk::serialize150(state);
  refused(chk::add_key150(&state, "menu.quit",
                          pairs({{"en", "Quit"}})),
          "MissingTranslation",
          "base-only key refused by diagnostic name");
  check(chk::serialize150(state) == before,
        "refused add key byte-identical");
  // Bare locale over non-empty base refused; batch ok.
  refused(chk::add_locale_batch150(&state, "ja", {}),
          "MissingTranslation",
          "bare locale refused by diagnostic name");
  check(chk::serialize150(state) == before,
        "refused bare locale byte-identical");
  check(chk::add_locale_batch150(
            &state, "ja",
            pairs({{"menu.start", "Hajime {name}"}}))
            .empty() &&
            state.locales.size() == 3 &&
            chk::diagnostics150(state).empty(),
        "locale batch with entries atomically");
  refused(chk::add_locale_batch150(&state, "ja", {}),
          "LocaleDuplicate", "duplicate locale refused");
  refused(chk::add_locale_batch150(&state, "JA!", {}),
          "LocaleShape", "ill-shaped locale refused");
  // Text edits that create diagnostics refused.
  before = chk::serialize150(state);
  refused(chk::set_text150(&state, "zh", "menu.start",
                           "Kai shi"),
          "PlaceholderMismatch",
          "dropping placeholder refused by name");
  refused(chk::set_text150(&state, "zh", "menu.start",
                           "Kai shi {name"),
          "MalformedPlaceholder",
          "malformed text refused by name");
  refused(chk::set_text150(&state, "zh", "menu.start", ""),
          "EmptyTranslation", "empty text refused by name");
  refused(chk::set_text150(&state, "zh", "menu.new_key",
                           "Xin"),
          "ExtraKey", "extra key text refused by name");
  refused(chk::set_text150(&state, "fr", "menu.start",
                           "Commencer {name}"),
          "EntryLocaleUnknown",
          "unknown locale text refused by name");
  check(chk::serialize150(state) == before,
        "refused text edits byte-identical");
  check(chk::set_text150(&state, "zh", "menu.start",
                         "Kai shi la {name}")
            .empty(),
        "legal text edit accepted");
  // Rename across locales; rename onto existing key
  // would duplicate and is refused.
  check(chk::add_key150(&state, "menu.quit",
                        pairs({{"en", "Quit"},
                               {"zh", "Tui chu"},
                               {"ja", "Yameru"}}))
            .empty(),
        "second key added across three locales");
  before = chk::serialize150(state);
  refused(chk::rename_key150(&state, "menu.quit",
                             "menu.start"),
          "DuplicateKey", "rename onto existing refused");
  refused(chk::rename_key150(&state, "menu.absent",
                             "menu.x"),
          "KeyUnknown", "rename absent key refused");
  refused(chk::remove_entry150(&state, "en", "menu.quit"),
          "ExtraKey",
          "removing base entry orphaning translations "
          "refused");
  refused(chk::remove_locale150(&state, "en"),
          "MissingBaseLocale",
          "removing base locale refused by name");
  refused(chk::set_base_locale150(&state, "fr"),
          "MissingBaseLocale",
          "base to unknown locale refused by name");
  check(chk::serialize150(state) == before,
        "refused structural edits byte-identical");
  check(chk::rename_key150(&state, "menu.quit", "menu.exit")
            .empty() &&
            state.find_entry("ja", "menu.exit") != nullptr,
        "rename key rewrites every locale");
  check(chk::remove_key150(&state, "menu.exit").empty() &&
            state.find_entry("en", "menu.exit") == nullptr,
        "remove key removes every locale");
  refused(chk::remove_key150(&state, "menu.exit"),
          "KeyUnknown", "remove absent key refused");
  check(chk::remove_locale150(&state, "ja").empty() &&
            state.locales.size() == 2,
        "remove non-base locale with its entries");
  // Null targets.
  check(contains(chk::add_key150(nullptr, "a.b", {}),
                 "NullTarget") &&
            contains(chk::set_text150(nullptr, "en", "a.b",
                                      "x"),
                     "NullTarget") &&
            contains(chk::load_demo150(nullptr),
                     "NullTarget") &&
            contains(chk::clear150(nullptr), "NullTarget"),
        "null edit targets refused by name");

  // Pre-existing diagnostics never block heals, and
  // an unrelated legal edit still goes through.
  chk::State150 demo = chk::make_demo_state150();
  check(chk::set_text150(&demo, "zh", "menu.quit",
                         "Tui chu")
            .empty() &&
            chk::diagnostics150(demo).size() == 3,
        "upsert heals one missing translation");
  check(chk::remove_entry150(&demo, "zh", "legacy.only")
            .empty() &&
            chk::diagnostics150(demo).size() == 2,
        "remove entry heals extra key");
  check(chk::set_text150(&demo, "zh", "hud.score",
                         "Fen shu %d")
            .empty() &&
            chk::diagnostics150(demo).size() == 1,
        "fixing placeholder type heals mismatch");
  before = chk::serialize150(demo);
  refused(chk::set_text150(&demo, "en", "menu.start",
                           "Start {name} {count}"),
          "PlaceholderMismatch",
          "base placeholder change creating mismatch "
          "refused");
  check(chk::serialize150(demo) == before,
        "refused base edit byte-identical");
  check(chk::clear150(&demo).empty() &&
            demo.entries.empty() &&
            chk::diagnostics150(demo).empty(),
        "clear returns to default locales");
  check(chk::load_demo150(&demo).empty() &&
            chk::diagnostics150(demo).size() == 4,
        "load demo restores authored diagnostics");
}

void test_serialization() {
  const chk::State150 demo = chk::make_demo_state150();
  const std::string text = chk::serialize150(demo);
  check(contains(text, "weftforge-i18ncheck150 1") &&
            contains(text, "settings base=en") &&
            contains(text, "locales count=2") &&
            contains(text, "entries count=11") &&
            contains(text, "text=Start%20{name}"),
        "serialized form readable canonical");
  chk::State150 restored;
  check(chk::deserialize150(text, &restored).empty() &&
            restored == demo &&
            chk::serialize150(restored) == text &&
            chk::diagnostics150(restored).size() == 4,
        "demo round-trip exact, diagnostics preserved");

  // Duplicate key + missing base round-trip too.
  chk::State150 odd;
  odd.base_locale = "en";
  odd.locales.push_back("zh");
  chk::Entry150 dup;
  dup.locale = "zh";
  dup.key = "a.one";
  dup.text = "Yi %d";
  odd.entries.push_back(dup);
  odd.entries.push_back(dup);
  const std::string odd_text = chk::serialize150(odd);
  chk::State150 odd_restored;
  check(chk::deserialize150(odd_text, &odd_restored)
                .empty() &&
            odd_restored == odd &&
            count_kind(chk::diagnostics150(odd_restored),
                       chk::DiagnosticKind150::
                           DuplicateKey) == 1 &&
            count_kind(chk::diagnostics150(odd_restored),
                       chk::DiagnosticKind150::
                           MissingBaseLocale) == 1,
        "duplicate and missing-base round-trip");

  const auto mutate = [&text](const std::string& from,
                              const std::string& to) {
    std::string copy = text;
    const std::size_t at = copy.find(from);
    check(at != std::string::npos, "mutation anchor found");
    if (at != std::string::npos)
      copy.replace(at, from.size(), to);
    return copy;
  };
  struct Case {
    std::string text;
    const char* needle;
    const char* what;
  };
  std::vector<Case> cases;
  cases.push_back({mutate("weftforge-i18ncheck150 1",
                          "weftforge-i18ncheck150 2"),
                   "header", "bad header refused"});
  cases.push_back({mutate("settings base=en",
                          "settings base=EN!"),
                   "base_locale", "bad base shape refused"});
  cases.push_back({mutate("authored_only=1",
                          "authored_only=2"),
                   "flag", "bad flag refused"});
  cases.push_back({mutate("authored_only=1",
                          "authored_only=0"),
                   "AuthoredOnlyRequired",
                   "authored_only=0 refused"});
  cases.push_back({mutate("locales count=2",
                          "locales count=x"),
                   "count_number", "bad count number refused"});
  cases.push_back({mutate("locales count=2",
                          "locales count=99"),
                   "count_range", "count over cap refused"});
  cases.push_back({mutate("locale id=zh", "locale id=en"),
                   "locale_duplicate",
                   "duplicate locale refused"});
  cases.push_back({mutate("entry locale=zh key=menu.start",
                          "entry locale=fr key=menu.start"),
                   "entry_locale_dangling",
                   "dangling entry locale refused"});
  cases.push_back({mutate("key=menu.start text=Start",
                          "key=Menu.Start text=Start"),
                   "entry_key_shape", "bad key shape refused"});
  cases.push_back({mutate("text=Start%20{name}",
                          "text=Start%2g{name}"),
                   "entry_text_escape",
                   "bad escape refused"});
  cases.push_back({mutate("text=Start%20{name}",
                          "text=Start%20%7Bname%7D"),
                   "entry_text_escape",
                   "non-canonical escape refused"});
  cases.push_back({mutate("text=Start%20{name}",
                          "text=Start {name}"),
                   "entry_trailing_field",
                   "unescaped space refused"});
  cases.push_back(
      {text.substr(0, text.size() - 4), "missing_end",
       "missing end refused"});
  cases.push_back({text + "extra\n", "trailing",
                   "trailing line refused"});
  for (const Case& row : cases) {
    chk::State150 target = chk::make_demo_state150();
    const std::string target_before =
        chk::serialize150(target);
    const std::string error =
        chk::deserialize150(row.text, &target);
    check(!error.empty() && contains(error, row.needle),
          row.what);
    check(chk::serialize150(target) == target_before,
          "malformed deserialize target byte-identical");
  }
  check(contains(chk::deserialize150(text, nullptr),
                 "NullTarget"),
        "null deserialize target refused");
}

// ---- Headless frames -------------------------------
// The real Localization panel (draw_localization)
// with the string-table check section inside,
// CPU-rasterized. EditorApp::frame needs an RHI
// device, so this is the real panel window, not a
// captured whole EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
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
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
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
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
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
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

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
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}




l62::LocPanel sample_panel() {
  l62::LocPanel panel;
  check(l62::add_locale(&panel, "en").empty(),
        "frame l10n62 add en");
  check(l62::add_locale(&panel, "zh").empty(),
        "frame l10n62 add zh");
  l62::LocEntry entry;
  entry.locale = "en";
  entry.key = "menu.start";
  entry.text = "Start {0}";
  check(l62::add_entry(&panel, entry).empty(),
        "frame l10n62 add en entry");
  entry.locale = "zh";
  entry.text = "Kai shi {0}";
  check(l62::add_entry(&panel, entry).empty(),
        "frame l10n62 add zh entry");
  check(l62::validate_panel(panel).empty(),
        "frame l10n62 panel validates");
  return panel;
}

struct Frame150 {
  p85::LocalizationState state;
  l62::LocPanel panel;
  p85::LocalizationResult result;
};

void render_frame150(Frame150& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p85::draw_localization(
      "Localization###localization", &frame.state,
      &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "localization panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1600;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame150 frame;
  frame.panel = sample_panel();
  chk::State150& table = frame.state.i18ncheck150;
  check(chk::load_demo150(&table).empty(),
        "frame load authored demo");
  table.last_status =
      "loaded authored demo (en base 6 keys, zh "
      "2 missing, 1 placeholder mismatch, 1 extra "
      "key; nothing is judged a translation)";
  table.last_error =
      "I18nCheck150PlaceholderMismatch:locale=zh:"
      "key=hud.score:base=[%d]:locale_ph=[%s]";
  render_frame150(frame, ui, width, height);
  const chk::Probe150& probe =
      frame.result.i18ncheck150_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.locale_rows == 2 &&
            frame.result.entry_rows == 2 &&
            probe.locale_count == 2 &&
            probe.entry_count == 11 &&
            probe.base_key_count == 6 &&
            probe.diagnostic_count == 4 &&
            probe.locale_rows.size() == 2 &&
            probe.entry_rows.size() == 11 &&
            probe.diagnostics.size() == 4 &&
            probe.authored_only,
        "check section inside localization panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("i18ncheck150_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en localization panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 4; ++step)
    check(chk::heal_first150(&table, nullptr).empty(),
          "frame heal step");
  table.last_error.clear();
  table.last_status =
      "all diagnostics healed (missing copied from "
      "base, mismatch fixed, extra removed; "
      "persistence NOT_DONE)";
  render_frame150(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.locale_count == 2 &&
            probe.entry_count == 12 &&
            probe.summary.status == "ok" &&
            probe.locale_rows.size() == 2 &&
            probe.locale_rows[1].status == "ok" &&
            probe.locale_rows[1].coverage.known &&
            near(probe.locale_rows[1].coverage.percent,
                 100.0) &&
            probe.entry_rows.size() == 12,
        "healed table stands in frame, rows read");
  (void)capture("i18ncheck150_en_healed.png");

  // Null targets refused by name (legacy paths).
  p85::LocalizationResult null_result =
      p85::draw_localization("Localization###localization",
                             nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "localization null state refused by name");
  chk::SectionResult150 null_section =
      chk::render_section150(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "check section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance150-20261227";
  test_verdict_and_demo();
  test_placeholder_parsing();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor150 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
