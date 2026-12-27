#pragma once

// Shuttleforge editor, 150th cut B group
// (2026-12-27): localization string-table check
// upgrade (missing-translation / placeholder
// inconsistency detection data layer), mounted as
// a section of the existing Localization panel
// (panels85 draw_localization over l10n62), not a
// new panel: registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas merge
// stays 359 (English section copy, ripple zero
// asserted in tests). editor_app.cpp unchanged.
//
// What this adds over l10n62 (which checks {n}
// placeholder sets against a reference locale):
//   - a key -> per-locale text table with an
//     extensible locale list (en base + zh by
//     default) and atomic batch edits: a locale is
//     added together with its entries and a key is
//     added across every locale in one transaction,
//     so no edit can leave a half-translated table;
//   - three placeholder families parsed strictly:
//     brace index {0}, brace name {player} and
//     printf %s/%d/%f (flags/width/precision and
//     positional %1$s included), with {{ }} and %%
//     as literals; malformed / unclosed / stray
//     placeholders are named, never guessed;
//   - diagnostics, not structural invalidity
//     (mixer149 paradigm): MissingTranslation,
//     EmptyTranslation, ExtraKey,
//     PlaceholderMismatch (set/type difference),
//     PlaceholderOrder (same set, wrong sequence),
//     MalformedPlaceholder, DuplicateKey and
//     MissingBaseLocale are listed by name and can
//     be healed one at a time until summary ok;
//   - per-locale coverage (translated / total /
//     percent) as a pure function; an empty base
//     table or a missing base locale withholds the
//     percentage by name instead of inventing one;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not there
//     before; a refusal leaves the state
//     byte-identical (serialize150). Pre-existing
//     diagnostics never block unrelated heals.
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / duplicate / dangling / flag / number
//     / range / escape / missing-end / trailing
//     text is refused by name.
//
// Honest limits: persistence NOT_DONE (serialize150
// is canonical in-memory text, not a saved format;
// nothing here reads or writes files), translation
// quality is never judged (healing a missing entry
// copies the base text and says so), real locale
// presentation / real window / real click / GPU
// NOT_VERIFIED. A3 unauthorized, no AiPolicy
// widened, no claim of surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::i18ncheck150 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInLocalizationPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kTranslationQualityJudged = false;
inline constexpr bool kAuthoredTableOnly = true;
inline constexpr std::size_t kAppPanelCount150 = 68;
inline constexpr std::size_t kI18nEntryCount150 = 114;
inline constexpr std::size_t kCjkMergeCount150 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxLocales150 = 32;
inline constexpr std::size_t kMaxEntries150 = 4096;
inline constexpr std::size_t kMaxKeyLength150 = 128;
inline constexpr std::size_t kMaxTextLength150 = 512;
inline constexpr int kMaxPlaceholderIndex150 = 63;
inline constexpr const char* kBaseLocale150 = "en";

enum class DiagnosticKind150 {
  MissingTranslation,
  EmptyTranslation,
  ExtraKey,
  PlaceholderMismatch,
  PlaceholderOrder,
  MalformedPlaceholder,
  DuplicateKey,
  MissingBaseLocale,
};

inline const char* diagnostic_kind_name150(
    DiagnosticKind150 kind) {
  switch (kind) {
    case DiagnosticKind150::MissingTranslation:
      return "MissingTranslation";
    case DiagnosticKind150::EmptyTranslation:
      return "EmptyTranslation";
    case DiagnosticKind150::ExtraKey: return "ExtraKey";
    case DiagnosticKind150::PlaceholderMismatch:
      return "PlaceholderMismatch";
    case DiagnosticKind150::PlaceholderOrder:
      return "PlaceholderOrder";
    case DiagnosticKind150::MalformedPlaceholder:
      return "MalformedPlaceholder";
    case DiagnosticKind150::DuplicateKey:
      return "DuplicateKey";
    case DiagnosticKind150::MissingBaseLocale:
      return "MissingBaseLocale";
  }
  return "UnknownDiagnostic";
}

namespace detail {
inline std::string err150(const char* name,
                          const std::string& ctx) {
  return std::string("I18nCheck150") + name + ":" + ctx;
}
// Locale shape: 2-3 lowercase language letters,
// optionally "-XX" region (2 uppercase), "-NNN"
// region or "-Xxxx" script (titlecase 4).
inline bool valid_locale150(const std::string& locale) {
  const std::size_t dash = locale.find('-');
  const std::string lang = dash == std::string::npos
                               ? locale
                               : locale.substr(0, dash);
  if (lang.size() < 2 || lang.size() > 3) return false;
  for (char c : lang)
    if (c < 'a' || c > 'z') return false;
  if (dash == std::string::npos) return true;
  const std::string region = locale.substr(dash + 1);
  if (region.find('-') != std::string::npos) return false;
  if (region.size() == 2)
    return region[0] >= 'A' && region[0] <= 'Z' &&
           region[1] >= 'A' && region[1] <= 'Z';
  if (region.size() == 3) {
    for (char c : region)
      if (c < '0' || c > '9') return false;
    return true;
  }
  if (region.size() == 4) {
    if (region[0] < 'A' || region[0] > 'Z') return false;
    for (std::size_t i = 1; i < 4; ++i)
      if (region[i] < 'a' || region[i] > 'z') return false;
    return true;
  }
  return false;
}
// Dotted key: segments of [a-z0-9_], no empty
// segment, must not start with a digit.
inline bool valid_key150(const std::string& key) {
  if (key.empty() || key.size() > kMaxKeyLength150)
    return false;
  if (key.front() >= '0' && key.front() <= '9') return false;
  std::size_t begin = 0;
  while (begin <= key.size()) {
    const std::size_t dot = key.find('.', begin);
    const std::size_t end =
        dot == std::string::npos ? key.size() : dot;
    if (end == begin) return false;
    for (std::size_t i = begin; i < end; ++i) {
      const char c = key[i];
      const bool ok = (c >= 'a' && c <= 'z') ||
                      (c >= '0' && c <= '9') || c == '_';
      if (!ok) return false;
    }
    if (dot == std::string::npos) break;
    begin = dot + 1;
  }
  return true;
}
inline bool blank150(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline std::string join150(
    const std::vector<std::string>& parts,
    const char* sep) {
  std::string out;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (i != 0) out += sep;
    out += parts[i];
  }
  return out;
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Entry150 {
  std::string locale;
  std::string key;
  std::string text;
  bool operator==(const Entry150& o) const {
    return locale == o.locale && key == o.key &&
           text == o.text;
  }
};

struct State150 {
  std::string base_locale = kBaseLocale150;
  std::vector<std::string> locales;
  std::vector<Entry150> entries;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  bool has_locale(const std::string& locale) const {
    return std::find(locales.begin(), locales.end(),
                     locale) != locales.end();
  }
  // First entry for locale+key; later duplicates are
  // a DuplicateKey diagnostic, never silently used.
  const Entry150* find_entry(const std::string& locale,
                             const std::string& key) const {
    for (const Entry150& entry : entries)
      if (entry.locale == locale && entry.key == key)
        return &entry;
    return nullptr;
  }
  bool operator==(const State150& o) const {
    return base_locale == o.base_locale &&
           locales == o.locales && entries == o.entries &&
           authored_only == o.authored_only;
  }
};

inline State150 make_default_state150() {
  State150 state;
  state.locales.push_back("en");
  state.locales.push_back("zh");
  return state;
}

// Structural validation only. Missing translations,
// placeholder mismatches and friends are
// diagnostics (below), not structural invalidity,
// so a diagnostic table still validates and
// round-trips. A missing base locale is likewise a
// diagnostic; an ill-shaped base locale is not.
inline std::string validate_state150(const State150& state) {
  if (!state.authored_only)
    return detail::err150("AuthoredOnlyRequired",
                          "authored_only=0");
  if (!detail::valid_locale150(state.base_locale))
    return detail::err150("BaseLocaleShape",
                          "base=" + state.base_locale);
  if (state.locales.size() > kMaxLocales150)
    return detail::err150(
        "LocaleCapacity",
        "locales=" + std::to_string(state.locales.size()) +
            ":max=" + std::to_string(kMaxLocales150));
  if (state.entries.size() > kMaxEntries150)
    return detail::err150(
        "EntryCapacity",
        "entries=" + std::to_string(state.entries.size()) +
            ":max=" + std::to_string(kMaxEntries150));
  std::set<std::string> seen_locales;
  for (const std::string& locale : state.locales) {
    if (!detail::valid_locale150(locale))
      return detail::err150("LocaleShape",
                            "locale=" + locale);
    if (!seen_locales.insert(locale).second)
      return detail::err150("LocaleDuplicate",
                            "locale=" + locale);
  }
  for (const Entry150& entry : state.entries) {
    if (!state.has_locale(entry.locale))
      return detail::err150("EntryLocaleUnknown",
                            "locale=" + entry.locale +
                                ":key=" + entry.key);
    if (!detail::valid_key150(entry.key))
      return detail::err150("KeyShape",
                            "locale=" + entry.locale +
                                ":key=" + entry.key);
    if (entry.text.size() > kMaxTextLength150)
      return detail::err150(
          "TextTooLong", "locale=" + entry.locale +
                             ":key=" + entry.key + ":bytes=" +
                             std::to_string(entry.text.size()));
    for (char c : entry.text) {
      const unsigned char byte =
          static_cast<unsigned char>(c);
      if (byte < 0x20 || byte == 0x7f)
        return detail::err150(
            "TextControlChar",
            "locale=" + entry.locale + ":key=" + entry.key);
    }
  }
  return "";
}

// ---- Placeholder parsing ---------------------------
// Three families, one signature space:
//   {0}        brace index   -> "{0}"
//   {player}   brace name    -> "{player}"
//   %s %d %f   printf        -> "%s" (type kept, so
//              %s vs %d is a type mismatch)
//   %1$s       positional    -> "%1$s"
//   %.2f %03d  flags/width/precision are accepted
//              and normalised away in the signature.
// {{ }} and %% are literals. Anything else brace-
// or percent-shaped is malformed by name.
struct Placeholder150 {
  std::string signature;
  std::string family;  // brace_index/brace_name/printf
  std::string type;    // printf conversion, else ""
};

struct PlaceholderParse150 {
  bool known = false;
  std::vector<Placeholder150> tokens;
  std::string error;  // named defect when !known
};

inline PlaceholderParse150 parse_placeholders150(
    const std::string& text) {
  PlaceholderParse150 out;
  const auto fail = [&out](const std::string& defect) {
    out.known = false;
    out.tokens.clear();
    out.error = defect;
    return out;
  };
  for (std::size_t i = 0; i < text.size();) {
    const char c = text[i];
    if (c == '{') {
      if (i + 1 < text.size() && text[i + 1] == '{') {
        i += 2;
        continue;
      }
      const std::size_t close = text.find('}', i + 1);
      if (close == std::string::npos)
        return fail("unclosed_placeholder:offset=" +
                    std::to_string(i));
      const std::string inner =
          text.substr(i + 1, close - i - 1);
      if (inner.empty())
        return fail("empty_placeholder:offset=" +
                    std::to_string(i));
      bool digits = true;
      for (char d : inner)
        if (d < '0' || d > '9') digits = false;
      Placeholder150 token;
      if (digits) {
        long value = 0;
        for (char d : inner) {
          value = value * 10 + (d - '0');
          if (value > kMaxPlaceholderIndex150)
            return fail("placeholder_index_too_large:{" +
                        inner + "}");
        }
        token.signature =
            "{" + std::to_string(value) + "}";
        token.family = "brace_index";
      } else {
        const char first = inner[0];
        const bool first_ok =
            (first >= 'a' && first <= 'z') ||
            (first >= 'A' && first <= 'Z') || first == '_';
        bool name_ok = first_ok;
        for (char d : inner) {
          const bool ok = (d >= 'a' && d <= 'z') ||
                          (d >= 'A' && d <= 'Z') ||
                          (d >= '0' && d <= '9') || d == '_';
          if (!ok) name_ok = false;
        }
        if (!name_ok)
          return fail("malformed_placeholder:{" + inner +
                      "}");
        token.signature = "{" + inner + "}";
        token.family = "brace_name";
      }
      out.tokens.push_back(token);
      i = close + 1;
      continue;
    }
    if (c == '}') {
      if (i + 1 < text.size() && text[i + 1] == '}') {
        i += 2;
        continue;
      }
      return fail("stray_close_brace:offset=" +
                  std::to_string(i));
    }
    if (c == '%') {
      if (i + 1 < text.size() && text[i + 1] == '%') {
        i += 2;
        continue;
      }
      std::size_t j = i + 1;
      // Positional %N$type.
      std::size_t scan = j;
      long position = 0;
      bool position_digits = false;
      while (scan < text.size() && text[scan] >= '0' &&
             text[scan] <= '9') {
        position = position * 10 + (text[scan] - '0');
        position_digits = true;
        ++scan;
        if (position > kMaxPlaceholderIndex150 + 1)
          return fail("printf_position_too_large:offset=" +
                      std::to_string(i));
      }
      const bool positional =
          position_digits && scan < text.size() &&
          text[scan] == '$';
      if (positional) {
        if (position == 0)
          return fail("printf_position_zero:offset=" +
                      std::to_string(i));
        j = scan + 1;
      }
      // Flags, width, precision (normalised away).
      while (j < text.size() &&
             std::string("-+ #0").find(text[j]) !=
                 std::string::npos)
        ++j;
      while (j < text.size() && text[j] >= '0' &&
             text[j] <= '9')
        ++j;
      if (j < text.size() && text[j] == '.') {
        ++j;
        if (j >= text.size() || text[j] < '0' ||
            text[j] > '9')
          return fail("malformed_printf_precision:offset=" +
                      std::to_string(i));
        while (j < text.size() && text[j] >= '0' &&
               text[j] <= '9')
          ++j;
      }
      if (j >= text.size())
        return fail("unclosed_printf:offset=" +
                    std::to_string(i));
      const char conv = text[j];
      if (std::string("sdiufcxX").find(conv) ==
          std::string::npos)
        return fail(std::string("malformed_printf:%") +
                    conv);
      Placeholder150 token;
      token.family = "printf";
      token.type = std::string(1, conv);
      token.signature =
          positional
              ? "%" + std::to_string(position) + "$" + conv
              : std::string("%") + conv;
      out.tokens.push_back(token);
      i = j + 1;
      continue;
    }
    ++i;
  }
  out.known = true;
  return out;
}

inline std::vector<std::string> placeholder_signatures150(
    const PlaceholderParse150& parse) {
  std::vector<std::string> out;
  for (const Placeholder150& token : parse.tokens)
    out.push_back(token.signature);
  return out;
}

// ---- Diagnostics -----------------------------------
struct Diagnostic150 {
  DiagnosticKind150 kind =
      DiagnosticKind150::MissingTranslation;
  std::string locale;
  std::string key;
  std::string detail;  // full named line
};

namespace detail {
inline Diagnostic150 make_diagnostic150(
    DiagnosticKind150 kind, const std::string& locale,
    const std::string& key, const std::string& ctx) {
  Diagnostic150 out;
  out.kind = kind;
  out.locale = locale;
  out.key = key;
  out.detail = err150(diagnostic_kind_name150(kind), ctx);
  return out;
}
// Distinct base keys in first-seen order.
inline std::vector<std::string> base_keys150(
    const State150& state) {
  std::vector<std::string> keys;
  std::set<std::string> seen;
  for (const Entry150& entry : state.entries)
    if (entry.locale == state.base_locale &&
        seen.insert(entry.key).second)
      keys.push_back(entry.key);
  return keys;
}
inline std::string bracket150(
    const std::vector<std::string>& signatures) {
  return "[" + join150(signatures, ",") + "]";
}
// Multiset difference a - b, in a's order.
inline std::vector<std::string> multiset_diff150(
    const std::vector<std::string>& a,
    const std::vector<std::string>& b) {
  std::multiset<std::string> rest(b.begin(), b.end());
  std::vector<std::string> out;
  for (const std::string& item : a) {
    const auto found = rest.find(item);
    if (found == rest.end())
      out.push_back(item);
    else
      rest.erase(found);
  }
  return out;
}
}  // namespace detail

inline std::vector<Diagnostic150> diagnostics150(
    const State150& state) {
  std::vector<Diagnostic150> out;
  const bool base_present =
      state.has_locale(state.base_locale);
  if (!base_present)
    out.push_back(detail::make_diagnostic150(
        DiagnosticKind150::MissingBaseLocale,
        state.base_locale, "",
        "base=" + state.base_locale +
            ":locales=" +
            std::to_string(state.locales.size())));
  // Duplicate locale+key groups (one diagnostic per
  // group, count named).
  {
    std::map<std::pair<std::string, std::string>,
             std::size_t>
        counts;
    for (const Entry150& entry : state.entries)
      ++counts[std::make_pair(entry.locale, entry.key)];
    for (const auto& row : counts)
      if (row.second > 1)
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::DuplicateKey, row.first.first,
            row.first.second,
            "locale=" + row.first.first +
                ":key=" + row.first.second + ":count=" +
                std::to_string(row.second)));
  }
  // Empty and malformed entries, first occurrence
  // per locale+key (duplicates already named).
  {
    std::set<std::pair<std::string, std::string>> seen;
    for (const Entry150& entry : state.entries) {
      if (!seen.insert(
                  std::make_pair(entry.locale, entry.key))
               .second)
        continue;
      if (detail::blank150(entry.text)) {
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::EmptyTranslation,
            entry.locale, entry.key,
            "locale=" + entry.locale +
                ":key=" + entry.key));
        continue;
      }
      const PlaceholderParse150 parse =
          parse_placeholders150(entry.text);
      if (!parse.known)
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::MalformedPlaceholder,
            entry.locale, entry.key,
            "locale=" + entry.locale +
                ":key=" + entry.key + ":defect=" +
                parse.error));
    }
  }
  if (!base_present) return out;
  const std::vector<std::string> base_keys =
      detail::base_keys150(state);
  const std::set<std::string> base_key_set(base_keys.begin(),
                                           base_keys.end());
  for (const std::string& locale : state.locales) {
    if (locale == state.base_locale) continue;
    for (const std::string& key : base_keys) {
      const Entry150* entry = state.find_entry(locale, key);
      if (entry == nullptr) {
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::MissingTranslation, locale,
            key,
            "locale=" + locale + ":key=" + key +
                ":base=" + state.base_locale));
        continue;
      }
      if (detail::blank150(entry->text)) continue;
      const Entry150* base_entry =
          state.find_entry(state.base_locale, key);
      if (base_entry == nullptr ||
          detail::blank150(base_entry->text))
        continue;
      const PlaceholderParse150 base_parse =
          parse_placeholders150(base_entry->text);
      const PlaceholderParse150 locale_parse =
          parse_placeholders150(entry->text);
      if (!base_parse.known || !locale_parse.known)
        continue;  // malformed already named
      const std::vector<std::string> base_sigs =
          placeholder_signatures150(base_parse);
      const std::vector<std::string> locale_sigs =
          placeholder_signatures150(locale_parse);
      if (base_sigs == locale_sigs) continue;
      const std::vector<std::string> missing =
          detail::multiset_diff150(base_sigs, locale_sigs);
      const std::vector<std::string> extra =
          detail::multiset_diff150(locale_sigs, base_sigs);
      const std::string ctx =
          "locale=" + locale + ":key=" + key + ":base=" +
          detail::bracket150(base_sigs) + ":locale_ph=" +
          detail::bracket150(locale_sigs);
      if (missing.empty() && extra.empty())
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::PlaceholderOrder, locale, key,
            ctx + ":order_differs"));
      else
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::PlaceholderMismatch, locale,
            key,
            ctx + ":missing=" +
                detail::bracket150(missing) +
                ":extra=" + detail::bracket150(extra)));
    }
    // Extra keys the base locale does not have.
    std::set<std::string> seen_keys;
    for (const Entry150& entry : state.entries) {
      if (entry.locale != locale) continue;
      if (!seen_keys.insert(entry.key).second) continue;
      if (base_key_set.count(entry.key) == 0)
        out.push_back(detail::make_diagnostic150(
            DiagnosticKind150::ExtraKey, locale, entry.key,
            "locale=" + locale + ":key=" + entry.key +
                ":base=" + state.base_locale));
    }
  }
  return out;
}

inline std::size_t diagnostic_count150(
    const State150& state) {
  return diagnostics150(state).size();
}

// ---- Coverage (pure) -------------------------------
struct Coverage150 {
  std::string locale;
  bool known = false;  // false: withheld, named below
  std::size_t translated = 0;
  std::size_t total = 0;
  std::size_t basis_points = 0;  // 10000 = 100.00%
  double percent = 0.0;
  std::string status;  // "ok" or the withheld reason
};

inline Coverage150 coverage_for150(const State150& state,
                                   const std::string& locale) {
  Coverage150 out;
  out.locale = locale;
  if (!state.has_locale(locale)) {
    out.status = detail::err150("CoverageWithheld",
                                "locale=" + locale +
                                    ":reason=locale_unknown");
    return out;
  }
  if (!state.has_locale(state.base_locale)) {
    out.status = detail::err150(
        "CoverageWithheld",
        "locale=" + locale + ":reason=base_locale_missing" +
            ":base=" + state.base_locale);
    return out;
  }
  const std::vector<std::string> base_keys =
      detail::base_keys150(state);
  out.total = base_keys.size();
  if (out.total == 0) {
    out.status = detail::err150(
        "CoverageWithheld",
        "locale=" + locale + ":reason=empty_base_table" +
            ":base=" + state.base_locale);
    return out;
  }
  for (const std::string& key : base_keys) {
    const Entry150* entry = state.find_entry(locale, key);
    if (entry != nullptr && !detail::blank150(entry->text))
      ++out.translated;
  }
  out.basis_points = out.translated * 10000 / out.total;
  out.percent =
      static_cast<double>(out.basis_points) / 100.0;
  out.known = true;
  out.status = "ok";
  return out;
}

inline std::vector<Coverage150> coverage150(
    const State150& state) {
  std::vector<Coverage150> out;
  for (const std::string& locale : state.locales)
    out.push_back(coverage_for150(state, locale));
  return out;
}

// ---- Rows / summary --------------------------------
struct EntryRow150 {
  std::string locale;
  std::string key;
  std::string text;
  std::string placeholders;  // "[{name},%d]" or defect
  std::string status;        // "ok" or diagnostic kinds
};

struct LocaleRow150 {
  std::string locale;
  bool is_base = false;
  std::size_t entry_count = 0;
  Coverage150 coverage;
  std::size_t diagnostic_count = 0;
  std::string status;
};

struct Summary150 {
  std::size_t locale_count = 0;
  std::size_t entry_count = 0;
  std::size_t base_key_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t missing_count = 0;
  std::size_t empty_count = 0;
  std::size_t extra_count = 0;
  std::size_t mismatch_count = 0;
  std::size_t order_count = 0;
  std::size_t malformed_count = 0;
  std::size_t duplicate_count = 0;
  bool base_present = false;
  std::string status;  // "ok" or "N diagnostics"
};

inline std::vector<EntryRow150> entry_rows150(
    const State150& state) {
  const std::vector<Diagnostic150> diagnostics =
      diagnostics150(state);
  std::vector<EntryRow150> rows;
  for (const Entry150& entry : state.entries) {
    EntryRow150 row;
    row.locale = entry.locale;
    row.key = entry.key;
    row.text = entry.text;
    const PlaceholderParse150 parse =
        parse_placeholders150(entry.text);
    row.placeholders =
        parse.known
            ? detail::bracket150(
                  placeholder_signatures150(parse))
            : "malformed:" + parse.error;
    std::vector<std::string> kinds;
    for (const Diagnostic150& diagnostic : diagnostics)
      if (diagnostic.locale == entry.locale &&
          diagnostic.key == entry.key)
        kinds.push_back(
            diagnostic_kind_name150(diagnostic.kind));
    row.status = kinds.empty()
                     ? "ok"
                     : detail::join150(kinds, ",");
    rows.push_back(row);
  }
  return rows;
}

inline std::vector<LocaleRow150> locale_rows150(
    const State150& state) {
  const std::vector<Diagnostic150> diagnostics =
      diagnostics150(state);
  std::vector<LocaleRow150> rows;
  for (const std::string& locale : state.locales) {
    LocaleRow150 row;
    row.locale = locale;
    row.is_base = locale == state.base_locale;
    for (const Entry150& entry : state.entries)
      if (entry.locale == locale) ++row.entry_count;
    row.coverage = coverage_for150(state, locale);
    for (const Diagnostic150& diagnostic : diagnostics)
      if (diagnostic.locale == locale)
        ++row.diagnostic_count;
    row.status = row.diagnostic_count == 0
                     ? "ok"
                     : std::to_string(row.diagnostic_count) +
                           " diagnostics";
    rows.push_back(row);
  }
  return rows;
}

inline Summary150 summary150(const State150& state) {
  Summary150 summary;
  summary.locale_count = state.locales.size();
  summary.entry_count = state.entries.size();
  summary.base_key_count =
      detail::base_keys150(state).size();
  summary.base_present = state.has_locale(state.base_locale);
  for (const Diagnostic150& diagnostic :
       diagnostics150(state)) {
    ++summary.diagnostic_count;
    switch (diagnostic.kind) {
      case DiagnosticKind150::MissingTranslation:
        ++summary.missing_count;
        break;
      case DiagnosticKind150::EmptyTranslation:
        ++summary.empty_count;
        break;
      case DiagnosticKind150::ExtraKey:
        ++summary.extra_count;
        break;
      case DiagnosticKind150::PlaceholderMismatch:
        ++summary.mismatch_count;
        break;
      case DiagnosticKind150::PlaceholderOrder:
        ++summary.order_count;
        break;
      case DiagnosticKind150::MalformedPlaceholder:
        ++summary.malformed_count;
        break;
      case DiagnosticKind150::DuplicateKey:
        ++summary.duplicate_count;
        break;
      case DiagnosticKind150::MissingBaseLocale:
        break;
    }
  }
  summary.status =
      summary.diagnostic_count == 0
          ? "ok"
          : std::to_string(summary.diagnostic_count) +
                " diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Disclosed authored example: en base with 6 keys,
// zh with exactly 4 diagnostics (2 missing:
// menu.quit + menu.settings, 1 placeholder type
// mismatch: hud.score %d vs %s, 1 extra key:
// legacy.only). zh texts are romanised authored
// placeholders, not judged translations; real zh
// presentation NOT_VERIFIED.
inline State150 make_demo_state150() {
  State150 state = make_default_state150();
  const auto add = [&state](const char* locale,
                            const char* key,
                            const char* text) {
    Entry150 entry;
    entry.locale = locale;
    entry.key = key;
    entry.text = text;
    state.entries.push_back(entry);
  };
  add("en", "menu.start", "Start {name}");
  add("en", "menu.quit", "Quit");
  add("en", "menu.settings", "Settings");
  add("en", "hud.score", "Score %d");
  add("en", "hud.health", "Health {0}/{1}");
  add("en", "dialog.welcome",
      "Welcome %1$s, you have %2$d coins");
  add("zh", "menu.start", "Kai shi {name}");
  add("zh", "hud.score", "Fen shu %s");
  add("zh", "hud.health", "Sheng ming {0}/{1}");
  add("zh", "dialog.welcome",
      "Huan ying %1$s, ni you %2$d jin bi");
  add("zh", "legacy.only", "Jiu ban ben");
  return state;
}

// ---- Serialization ---------------------------------
// Canonical in-memory text, NOT a saved format
// (persistence NOT_DONE). Text is percent-encoded:
// [A-Za-z0-9._\-{}] stay literal, every other byte
// is %XX uppercase; encoding a safe byte or a
// lowercase escape is non-canonical and refused.
namespace detail {
inline bool safe_byte150(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-' || byte == '{' ||
         byte == '}';
}
inline std::string encode_text150(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte150(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text150(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte150(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte150(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines150(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline bool parse_count150(const std::string& text,
                           std::size_t* out) {
  if (text.empty() || text.size() > 6) return false;
  std::size_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::size_t>(c - '0');
  }
  *out = value;
  return true;
}
inline std::string malformed150(const std::string& where) {
  return err150("Malformed", where);
}
}  // namespace detail

inline std::string serialize150(const State150& state) {
  std::string out = "weftforge-i18ncheck150 1\n";
  out += "settings base=" + state.base_locale;
  out += state.authored_only ? " authored_only=1\n"
                              : " authored_only=0\n";
  out += "locales count=" +
         std::to_string(state.locales.size()) + "\n";
  for (const std::string& locale : state.locales)
    out += "locale id=" + locale + "\n";
  out += "entries count=" +
         std::to_string(state.entries.size()) + "\n";
  for (const Entry150& entry : state.entries) {
    out += "entry locale=" + entry.locale;
    out += " key=" + entry.key;
    out += " text=" + detail::encode_text150(entry.text);
    out += "\n";
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (missing / extra / mismatch / duplicate
// key / missing base) round-trip as diagnostics;
// duplicate locales and dangling entry locales are
// malformed, not diagnostics.
inline std::string deserialize150(const std::string& text,
                                  State150* target) {
  if (target == nullptr)
    return detail::err150("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines150(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-i18ncheck150 1")
    return detail::malformed150("header");
  State150 candidate;
  {
    const std::string line = next();
    const std::string prefix = "settings base=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed150("settings");
    const std::string rest = line.substr(prefix.size());
    const std::size_t space = rest.find(' ');
    if (space == std::string::npos)
      return detail::malformed150("settings_fields");
    candidate.base_locale = rest.substr(0, space);
    const std::string flag = rest.substr(space + 1);
    if (flag == "authored_only=1") {
      candidate.authored_only = true;
    } else if (flag == "authored_only=0") {
      return detail::err150("AuthoredOnlyRequired",
                            "authored_only=0");
    } else {
      return detail::malformed150("flag:" + flag);
    }
    if (!detail::valid_locale150(candidate.base_locale))
      return detail::malformed150(
          "base_locale:" + candidate.base_locale);
  }
  const auto read_count =
      [&next](const char* label, std::size_t cap,
              std::size_t* count) -> std::string {
    const std::string line = next();
    const std::string prefix =
        std::string(label) + " count=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed150(
          std::string(label) + "_count_line");
    if (!detail::parse_count150(line.substr(prefix.size()),
                                count))
      return detail::malformed150(
          std::string(label) + "_count_number");
    if (*count > cap)
      return detail::malformed150(
          std::string(label) + "_count_range=" +
          std::to_string(*count));
    return "";
  };
  std::size_t locale_count = 0;
  std::string error =
      read_count("locales", kMaxLocales150, &locale_count);
  if (!error.empty()) return error;
  for (std::size_t i = 0; i < locale_count; ++i) {
    const std::string line = next();
    const std::string prefix = "locale id=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed150("locale_line");
    const std::string locale = line.substr(prefix.size());
    if (!detail::valid_locale150(locale))
      return detail::malformed150("locale_shape:" + locale);
    if (candidate.has_locale(locale))
      return detail::malformed150("locale_duplicate:" +
                                  locale);
    candidate.locales.push_back(locale);
  }
  std::size_t entry_count = 0;
  error = read_count("entries", kMaxEntries150, &entry_count);
  if (!error.empty()) return error;
  for (std::size_t i = 0; i < entry_count; ++i) {
    const std::string line = next();
    const std::string prefix = "entry locale=";
    if (line.compare(0, prefix.size(), prefix) != 0)
      return detail::malformed150("entry_line");
    const std::string rest = line.substr(prefix.size());
    const std::size_t key_at = rest.find(" key=");
    if (key_at == std::string::npos)
      return detail::malformed150("entry_key_field");
    const std::string locale = rest.substr(0, key_at);
    const std::string after_key = rest.substr(key_at + 5);
    const std::size_t text_at = after_key.find(" text=");
    if (text_at == std::string::npos)
      return detail::malformed150("entry_text_field");
    const std::string key = after_key.substr(0, text_at);
    const std::string encoded = after_key.substr(text_at + 6);
    if (encoded.find(' ') != std::string::npos)
      return detail::malformed150("entry_trailing_field");
    if (!candidate.has_locale(locale))
      return detail::malformed150("entry_locale_dangling:" +
                                  locale + ":key=" + key);
    if (!detail::valid_key150(key))
      return detail::malformed150("entry_key_shape:" + key);
    Entry150 entry;
    entry.locale = locale;
    entry.key = key;
    if (!detail::decode_text150(encoded, &entry.text))
      return detail::malformed150("entry_text_escape:key=" +
                                  key);
    candidate.entries.push_back(entry);
  }
  if (next() != "end")
    return detail::malformed150("missing_end");
  if (at != lines.size())
    return detail::malformed150("trailing_lines=" +
                                std::to_string(lines.size() -
                                               at));
  error = validate_state150(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
// Candidate validated whole; an edit that would
// create a diagnostic identity (kind+locale+key)
// not present before, or raise its count, is
// refused by that diagnostic's name. Refusals
// leave the state byte-identical.
namespace detail {
inline std::string commit150(State150* state,
                             State150 candidate) {
  const std::string error = validate_state150(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic150& diagnostic :
       diagnostics150(*state))
    ++before[std::string(diagnostic_kind_name150(
                 diagnostic.kind)) +
             "|" + diagnostic.locale + "|" + diagnostic.key];
  for (const Diagnostic150& diagnostic :
       diagnostics150(candidate)) {
    const std::string identity =
        std::string(diagnostic_kind_name150(diagnostic.kind)) +
        "|" + diagnostic.locale + "|" + diagnostic.key;
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err150("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Entry150* mutable_entry150(State150* state,
                                  const std::string& locale,
                                  const std::string& key) {
  for (Entry150& entry : state->entries)
    if (entry.locale == locale && entry.key == key)
      return &entry;
  return nullptr;
}
}  // namespace detail

// Add a locale together with its entries in one
// transaction (entries: key -> text pairs). Adding
// a bare locale over a non-empty base would create
// MissingTranslation diagnostics and is refused by
// that name; supply the entries atomically instead.
inline std::string add_locale_batch150(
    State150* state, const std::string& locale,
    const std::vector<std::pair<std::string, std::string>>&
        entries) {
  if (state == nullptr)
    return detail::err150("NullTarget", "add_locale_batch");
  if (state->has_locale(locale))
    return detail::err150("LocaleDuplicate",
                          "locale=" + locale);
  State150 candidate = *state;
  candidate.locales.push_back(locale);
  for (const auto& row : entries) {
    Entry150 entry;
    entry.locale = locale;
    entry.key = row.first;
    entry.text = row.second;
    candidate.entries.push_back(entry);
  }
  return detail::commit150(state, std::move(candidate));
}

inline std::string remove_locale150(
    State150* state, const std::string& locale) {
  if (state == nullptr)
    return detail::err150("NullTarget", "remove_locale");
  if (!state->has_locale(locale))
    return detail::err150("LocaleUnknown",
                          "locale=" + locale);
  State150 candidate = *state;
  candidate.locales.erase(
      std::remove(candidate.locales.begin(),
                  candidate.locales.end(), locale),
      candidate.locales.end());
  candidate.entries.erase(
      std::remove_if(candidate.entries.begin(),
                     candidate.entries.end(),
                     [&locale](const Entry150& entry) {
                       return entry.locale == locale;
                     }),
      candidate.entries.end());
  return detail::commit150(state, std::move(candidate));
}

inline std::string set_base_locale150(
    State150* state, const std::string& locale) {
  if (state == nullptr)
    return detail::err150("NullTarget", "set_base_locale");
  State150 candidate = *state;
  candidate.base_locale = locale;
  return detail::commit150(state, std::move(candidate));
}

// Add a key across locales in one transaction
// (entries: locale -> text pairs). A key added to
// the base alone would create MissingTranslation
// in every other locale and is refused by name.
inline std::string add_key150(
    State150* state, const std::string& key,
    const std::vector<std::pair<std::string, std::string>>&
        entries) {
  if (state == nullptr)
    return detail::err150("NullTarget", "add_key");
  State150 candidate = *state;
  for (const auto& row : entries) {
    Entry150 entry;
    entry.locale = row.first;
    entry.key = key;
    entry.text = row.second;
    candidate.entries.push_back(entry);
  }
  return detail::commit150(state, std::move(candidate));
}

// Remove a key from every locale at once; removing
// only the base entry would orphan the translations
// as ExtraKey and is refused (remove_entry150).
inline std::string remove_key150(State150* state,
                                 const std::string& key) {
  if (state == nullptr)
    return detail::err150("NullTarget", "remove_key");
  bool found = false;
  for (const Entry150& entry : state->entries)
    if (entry.key == key) found = true;
  if (!found)
    return detail::err150("KeyUnknown", "key=" + key);
  State150 candidate = *state;
  candidate.entries.erase(
      std::remove_if(candidate.entries.begin(),
                     candidate.entries.end(),
                     [&key](const Entry150& entry) {
                       return entry.key == key;
                     }),
      candidate.entries.end());
  return detail::commit150(state, std::move(candidate));
}

inline std::string rename_key150(State150* state,
                                 const std::string& key,
                                 const std::string& new_key) {
  if (state == nullptr)
    return detail::err150("NullTarget", "rename_key");
  bool found = false;
  for (const Entry150& entry : state->entries)
    if (entry.key == key) found = true;
  if (!found)
    return detail::err150("KeyUnknown", "key=" + key);
  State150 candidate = *state;
  for (Entry150& entry : candidate.entries)
    if (entry.key == key) entry.key = new_key;
  return detail::commit150(state, std::move(candidate));
}

// Upsert one locale's text for a key: creates the
// entry when missing (the missing-translation
// heal), replaces the first entry otherwise.
inline std::string set_text150(State150* state,
                               const std::string& locale,
                               const std::string& key,
                               const std::string& text) {
  if (state == nullptr)
    return detail::err150("NullTarget", "set_text");
  State150 candidate = *state;
  Entry150* entry =
      detail::mutable_entry150(&candidate, locale, key);
  if (entry != nullptr) {
    entry->text = text;
  } else {
    Entry150 created;
    created.locale = locale;
    created.key = key;
    created.text = text;
    candidate.entries.push_back(created);
  }
  return detail::commit150(state, std::move(candidate));
}

// Remove the first entry for locale+key (the
// extra-key / duplicate heal). Removing a base
// entry that other locales still translate would
// create ExtraKey diagnostics and is refused.
inline std::string remove_entry150(State150* state,
                                   const std::string& locale,
                                   const std::string& key) {
  if (state == nullptr)
    return detail::err150("NullTarget", "remove_entry");
  State150 candidate = *state;
  bool removed = false;
  for (std::size_t i = 0; i < candidate.entries.size();
       ++i) {
    if (candidate.entries[i].locale == locale &&
        candidate.entries[i].key == key) {
      candidate.entries.erase(candidate.entries.begin() +
                              static_cast<std::ptrdiff_t>(i));
      removed = true;
      break;
    }
  }
  if (!removed)
    return detail::err150("EntryUnknown",
                          "locale=" + locale + ":key=" + key);
  return detail::commit150(state, std::move(candidate));
}

// Authored demo load intentionally carries named
// diagnostics (mixer149 paradigm); it is the one
// edit exempt from the no-new-diagnostic guard.
inline std::string load_demo150(State150* state) {
  if (state == nullptr)
    return detail::err150("NullTarget", "load_demo");
  State150 candidate = make_demo_state150();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear150(State150* state) {
  if (state == nullptr)
    return detail::err150("NullTarget", "clear");
  State150 candidate = make_default_state150();
  return detail::commit150(state, std::move(candidate));
}

// Heal the first diagnostic, deterministically:
// missing/empty/mismatch/order/malformed copy the
// base text (disclosed: a copy, not a judged
// translation; malformed base text is stripped of
// its placeholder syntax instead), extra removes
// the entry, duplicate drops later copies, missing
// base adds the base locale seeded from the first
// locale's keys. The heal must strictly reduce the
// diagnostic count or it is refused by name with
// the state byte-identical.
inline std::string heal_first150(State150* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err150("NullTarget", "heal_first");
  const std::vector<Diagnostic150> diagnostics =
      diagnostics150(*state);
  if (diagnostics.empty())
    return detail::err150("NoDiagnostic", "heal_first");
  const Diagnostic150 first = diagnostics.front();
  State150 candidate = *state;
  const Entry150* base_entry =
      state->find_entry(state->base_locale, first.key);
  const auto base_text_or_stripped =
      [&state, &first, base_entry]() -> std::string {
    if (base_entry != nullptr &&
        parse_placeholders150(base_entry->text).known &&
        !detail::blank150(base_entry->text))
      return base_entry->text;
    const Entry150* own =
        state->find_entry(first.locale, first.key);
    std::string text = own != nullptr ? own->text : first.key;
    std::string stripped;
    for (char c : text)
      if (c != '{' && c != '}' && c != '%') stripped += c;
    if (detail::blank150(stripped)) stripped = first.key;
    return stripped;
  };
  switch (first.kind) {
    case DiagnosticKind150::MissingTranslation:
    case DiagnosticKind150::EmptyTranslation:
    case DiagnosticKind150::PlaceholderMismatch:
    case DiagnosticKind150::PlaceholderOrder:
    case DiagnosticKind150::MalformedPlaceholder: {
      Entry150* entry = detail::mutable_entry150(
          &candidate, first.locale, first.key);
      const std::string text = base_text_or_stripped();
      if (entry != nullptr) {
        entry->text = text;
      } else {
        Entry150 created;
        created.locale = first.locale;
        created.key = first.key;
        created.text = text;
        candidate.entries.push_back(created);
      }
      break;
    }
    case DiagnosticKind150::ExtraKey: {
      for (std::size_t i = 0; i < candidate.entries.size();
           ++i)
        if (candidate.entries[i].locale == first.locale &&
            candidate.entries[i].key == first.key) {
          candidate.entries.erase(
              candidate.entries.begin() +
              static_cast<std::ptrdiff_t>(i));
          break;
        }
      break;
    }
    case DiagnosticKind150::DuplicateKey: {
      bool kept = false;
      std::vector<Entry150> kept_entries;
      for (const Entry150& entry : candidate.entries) {
        if (entry.locale == first.locale &&
            entry.key == first.key) {
          if (kept) continue;
          kept = true;
        }
        kept_entries.push_back(entry);
      }
      candidate.entries = std::move(kept_entries);
      break;
    }
    case DiagnosticKind150::MissingBaseLocale: {
      candidate.locales.insert(candidate.locales.begin(),
                               candidate.base_locale);
      if (!state->locales.empty()) {
        const std::string seed = state->locales.front();
        std::set<std::string> seeded;
        for (const Entry150& entry : state->entries) {
          if (entry.locale != seed) continue;
          if (!seeded.insert(entry.key).second) continue;
          Entry150 created;
          created.locale = candidate.base_locale;
          created.key = entry.key;
          created.text = detail::blank150(entry.text)
                             ? entry.key
                             : entry.text;
          candidate.entries.push_back(created);
        }
      }
      break;
    }
  }
  const std::string error = validate_state150(candidate);
  if (!error.empty()) return error;
  if (diagnostics150(candidate).size() >= diagnostics.size())
    return detail::err150("HealDoesNotReduce",
                          first.detail);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr) *healed = first.detail;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_persistence150() {
  return detail::err150(
      "PersistenceNotDone",
      "serialize150=canonical_in_memory_text"
      ":saved_format=false:file_io=false");
}
inline std::string claim_translation_quality150() {
  return detail::err150(
      "TranslationQualityNotJudged",
      "heal_copies_base_text:judged=false");
}
inline std::string claim_real_window150() {
  return detail::err150(
      "RealWindowNotVerified",
      "real_window=NOT_VERIFIED:real_click=NOT_VERIFIED"
      ":gpu=NOT_VERIFIED");
}

inline std::string describe150(const State150& state) {
  const Summary150 summary = summary150(state);
  std::string out = "i18ncheck150 base=";
  out += state.base_locale;
  out += " locales=" + std::to_string(summary.locale_count);
  out += " entries=" + std::to_string(summary.entry_count);
  out += " base_keys=" +
         std::to_string(summary.base_key_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " authored_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " persistence=NOT_DONE";
  out += " translation_quality=NOT_JUDGED";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe150 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t locale_count = 0;
  std::size_t entry_count = 0;
  std::size_t base_key_count = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary150 summary;
  std::vector<LocaleRow150> locale_rows;
  std::vector<EntryRow150> entry_rows;
  std::vector<Diagnostic150> diagnostics;
};

struct SectionResult150 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t locale_rows_shown = 0;
  std::size_t entry_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t coverage_bars_shown = 0;
};

namespace detail {
inline void apply_edit150(State150* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text150(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "ok");
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_key150(const State150& state,
                                 const std::string& stem) {
  for (int n = 1;; ++n) {
    const std::string key =
        stem + "_" + std::to_string(n);
    bool used = false;
    for (const Entry150& entry : state.entries)
      if (entry.key == key) used = true;
    if (!used) return key;
  }
}
}  // namespace detail

inline SectionResult150 render_section150(
    State150* state, Probe150* probe = nullptr) {
  SectionResult150 result;
  Probe150 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe150();
  if (state == nullptr) {
    result.error = detail::err150("NullTarget",
                                  "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title =
      "String table check (missing / placeholder)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "String table check (missing / placeholder)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Localization; authored_only, "
      "persistence NOT_DONE, translation quality "
      "not judged, real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit150(
        state, load_demo150(state),
        "loaded authored demo (en base 6 keys, zh "
        "2 missing, 1 placeholder mismatch, 1 extra "
        "key; nothing is judged a translation)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit150(
        state, clear150(state),
        "cleared to en + zh locales, no entries");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic")) {
    std::string healed;
    const std::string error = heal_first150(state, &healed);
    detail::apply_edit150(
        state, error,
        "healed " + healed +
            " (base text copied where a text was "
            "needed, not a judged translation)");
  }
  if (ImGui::SmallButton("Add Key All Locales")) {
    const std::string key =
        detail::unique_key150(*state, "string.new");
    std::vector<std::pair<std::string, std::string>> rows;
    for (const std::string& locale : state->locales)
      rows.push_back(std::make_pair(
          locale, std::string("New {name}")));
    detail::apply_edit150(
        state, add_key150(state, key, rows),
        "added key " + key + " to every locale");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Locale ja (copy base)")) {
    std::vector<std::pair<std::string, std::string>> rows;
    std::set<std::string> seeded;
    for (const Entry150& entry : state->entries) {
      if (entry.locale != state->base_locale) continue;
      if (!seeded.insert(entry.key).second) continue;
      rows.push_back(
          std::make_pair(entry.key, entry.text));
    }
    detail::apply_edit150(
        state, add_locale_batch150(state, "ja", rows),
        "added locale ja seeded with base copies "
        "(not judged translations)");
  }

  const std::vector<LocaleRow150> locale_rows =
      locale_rows150(*state);
  const std::vector<EntryRow150> entry_rows =
      entry_rows150(*state);
  const std::vector<Diagnostic150> diagnostics =
      diagnostics150(*state);
  const Summary150 summary = summary150(*state);
  probe->locale_rows = locale_rows;
  probe->entry_rows = entry_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->locale_count = summary.locale_count;
  probe->entry_count = summary.entry_count;
  probe->base_key_count = summary.base_key_count;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "base %s, %zu locales, %zu entries, %zu base "
      "keys, %zu diagnostics (%zu missing, %zu empty, "
      "%zu extra, %zu placeholder mismatch, %zu order, "
      "%zu malformed, %zu duplicate), summary %s",
      state->base_locale.c_str(), summary.locale_count,
      summary.entry_count, summary.base_key_count,
      summary.diagnostic_count, summary.missing_count,
      summary.empty_count, summary.extra_count,
      summary.mismatch_count, summary.order_count,
      summary.malformed_count, summary.duplicate_count,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Coverage bars: one per locale, withheld coverage
  // drawn grey and named, never shown as 0% or 100%.
  if (!locale_rows.empty()) {
    const float label_w = 220.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(locale_rows.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##i18ncheck150_coverage",
            ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     170.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "locale (coverage)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "translated / base keys");
      for (std::size_t i = 0; i < locale_rows.size(); ++i) {
        const LocaleRow150& row = locale_rows[i];
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[192];
        if (row.coverage.known)
          std::snprintf(label, sizeof(label),
                        "%s%s %zu/%zu %.2f%%",
                        row.locale.c_str(),
                        row.is_base ? " (base)" : "",
                        row.coverage.translated,
                        row.coverage.total,
                        row.coverage.percent);
        else
          std::snprintf(label, sizeof(label),
                        "%s%s withheld", row.locale.c_str(),
                        row.is_base ? " (base)" : "");
        draw->AddText(
            ImVec2(origin.x + 4.0f, y + 7.0f),
            IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (row.coverage.known) {
          const float fraction =
              static_cast<float>(row.coverage.basis_points) /
              10000.0f;
          const ImU32 colour =
              fraction >= 0.999f
                  ? IM_COL32(90, 200, 110, 255)
                  : fraction >= 0.5f
                        ? IM_COL32(240, 200, 90, 255)
                        : IM_COL32(230, 90, 80, 255);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * fraction, bar_max.y),
              colour);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        char note[256];
        std::snprintf(
            note, sizeof(note), "%s",
            row.coverage.known
                ? (std::to_string(row.diagnostic_count) +
                   " diagnostics")
                      .c_str()
                : row.coverage.status.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.coverage_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Coverage bars: translated counts a present, "
        "non-empty entry per base key; withheld "
        "coverage is grey and named, not 0%%.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic150& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
    }
  }

  if (!locale_rows.empty() &&
      ImGui::BeginTable("##i18ncheck150_locales", 5,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Locale", ImGuiTableColumnFlags_WidthFixed, 140.0f);
    ImGui::TableSetupColumn(
        "Entries", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Coverage", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Diagnostics", ImGuiTableColumnFlags_WidthFixed,
        110.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LocaleRow150& row : locale_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s%s", row.locale.c_str(),
                  row.is_base ? " (base)" : "");
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%zu", row.entry_count);
      ImGui::TableSetColumnIndex(2);
      if (row.coverage.known)
        ImGui::Text("%zu/%zu %.2f%%",
                    row.coverage.translated,
                    row.coverage.total, row.coverage.percent);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%zu", row.diagnostic_count);
      ImGui::TableSetColumnIndex(4);
      detail::status_text150(row.status);
      ++result.locale_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (entry_rows.empty()) {
    ImGui::TextDisabled(
        "No entries yet; load the authored demo above "
        "(none is invented)");
  } else if (ImGui::BeginTable(
                 "##i18ncheck150_entries", 5,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Locale", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Key", ImGuiTableColumnFlags_WidthFixed, 200.0f);
    ImGui::TableSetupColumn(
        "Text", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn(
        "Placeholders", ImGuiTableColumnFlags_WidthFixed,
        190.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthFixed, 210.0f);
    ImGui::TableHeadersRow();
    for (const EntryRow150& row : entry_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.locale.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.key.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.text.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::TextUnformatted(row.placeholders.c_str());
      ImGui::TableSetColumnIndex(4);
      detail::status_text150(row.status);
      ++result.entry_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe150(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::i18ncheck150
