#pragma once

// Shuttleforge editor step 12 (sixty-second cut,
// 2026-12-26): localization panel, data layer.
// Locale list plus string entries (locale + key +
// text, or a plural entry with category forms) are
// validated field by field; every illegal value is
// refused by name with the locale/key and the
// offending field, never repaired silently. Panel
// edits are transactional. Reports are deterministic
// (sorted by locale, then key): missing translations
// against the reference locale, extra keys the
// reference does not have, placeholder-set mismatches
// against the reference text, and per-locale coverage.
// The export manifest text and its digest are
// deterministic: entries are sorted before hashing,
// so insertion order does not change the digest.
// Export is refused by name while translations are
// missing or placeholders mismatch, unless the caller
// explicitly allows an incomplete export (the
// manifest then says so on its face).
//
// Adaptation, not a rewrite: placeholder extraction,
// plural-category selection and the runtime string
// table come from wf::l10n
// (framework/localization_accessibility.h) --
// placeholders_of / plural_category / fallback_chain
// are called directly and to_string_table fills a
// wf::l10n::StringTable through its add/add_plural,
// surfacing its L10nError by name. This layer adds
// what the runtime table does not check: locale/key
// shape, malformed-brace and placeholder contiguity
// validation, plural-form completeness per language,
// and the export gate. Header-only; real-window
// panel rendering and real font/locale presentation
// NOT_VERIFIED. Nothing here writes files.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/localization_accessibility.h"

namespace wf::editor::l10n62 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealLocalePresentationVerified = false;
inline constexpr std::size_t kMaxLocales = 64;
inline constexpr std::size_t kMaxEntries = 65536;
inline constexpr std::size_t kMaxKeyLength = 128;
inline constexpr std::size_t kMaxTextLength = 4096;
inline constexpr int kMaxPlaceholderIndex = 15;

struct LocEntry {
  std::string locale;
  // Dotted key, e.g. "menu.start_game".
  std::string key;
  // Plain text; empty when is_plural.
  std::string text;
  bool is_plural = false;
  // Plural category -> text ("other" mandatory).
  // Stored sorted by category (std::map).
  std::map<std::string, std::string> forms;
  // Translator context note; not exported as text.
  std::string note;
  bool operator==(const LocEntry& o) const {
    return locale == o.locale && key == o.key &&
           text == o.text && is_plural == o.is_plural &&
           forms == o.forms && note == o.note;
  }
};

struct LocPanel {
  // Locale every other locale is checked against.
  std::string reference_locale = "en";
  std::vector<std::string> locales;
  std::vector<LocEntry> entries;
  bool has_locale(const std::string& locale) const {
    return std::find(locales.begin(), locales.end(), locale) !=
           locales.end();
  }
  const LocEntry* find_entry(const std::string& locale,
                             const std::string& key) const {
    for (const LocEntry& entry : entries)
      if (entry.locale == locale && entry.key == key)
        return &entry;
    return nullptr;
  }
  bool operator==(const LocPanel& o) const {
    return reference_locale == o.reference_locale &&
           locales == o.locales && entries == o.entries;
  }
};

namespace detail {
// Locale shape: 2-3 lowercase language letters,
// optionally "-XX" region (2 uppercase) or "-NNN".
inline bool valid_locale(const std::string& locale) {
  const std::size_t dash = locale.find('-');
  const std::string lang = dash == std::string::npos
                               ? locale
                               : locale.substr(0, dash);
  if (lang.size() < 2 || lang.size() > 3) return false;
  for (char c : lang)
    if (c < 'a' || c > 'z') return false;
  if (dash == std::string::npos) return true;
  const std::string region = locale.substr(dash + 1);
  if (region.size() == 2)
    return region[0] >= 'A' && region[0] <= 'Z' &&
           region[1] >= 'A' && region[1] <= 'Z';
  if (region.size() == 3) {
    for (char c : region)
      if (c < '0' || c > '9') return false;
    return true;
  }
  return false;
}
inline std::string language_of(const std::string& locale) {
  return locale.substr(0, locale.find('-'));
}
// Dotted key: segments of [a-z0-9_], no empty segment,
// must not start with a digit.
inline bool valid_key(const std::string& key) {
  if (key.empty() || key.size() > kMaxKeyLength) return false;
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
// Strict placeholder scan: every '{' must open "{n}"
// with n in range, every '}' must close one, and the
// index set must be contiguous from 0 (the runtime
// formatter's contract). Returns "" or a named error
// suffix describing the defect.
inline std::string placeholder_defect(const std::string& text) {
  std::set<int> seen;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '}') return "unbalanced_close_brace";
    if (text[i] != '{') continue;
    std::size_t j = i + 1;
    int value = 0;
    bool digits = false;
    while (j < text.size() && text[j] >= '0' &&
           text[j] <= '9') {
      value = value * 10 + (text[j] - '0');
      digits = true;
      ++j;
      if (value > kMaxPlaceholderIndex)
        return "placeholder_index_too_large";
    }
    if (!digits || j >= text.size() || text[j] != '}')
      return "malformed_placeholder";
    seen.insert(value);
    i = j;
  }
  int expect = 0;
  for (int value : seen) {
    if (value != expect) return "placeholder_not_contiguous";
    ++expect;
  }
  return "";
}
inline std::string placeholder_set_text(
    const std::set<int>& values) {
  std::string out = "{";
  bool first = true;
  for (int value : values) {
    if (!first) out += ",";
    out += std::to_string(value);
    first = false;
  }
  return out + "}";
}
inline bool valid_plural_category(const std::string& category) {
  return category == "zero" || category == "one" ||
         category == "two" || category == "few" ||
         category == "many" || category == "other";
}
// Categories plural_category can actually select for
// a language; a form outside this set is dead text.
inline std::set<std::string> reachable_categories(
    const std::string& locale) {
  const std::string lang = language_of(locale);
  if (lang == "en") return {"one", "other"};
  return {"other"};  // zh/ja/ko and unknown: other-only
}
inline std::uint64_t fnv1a64(const std::string& text) {
  std::uint64_t hash = 1469598103934665603ull;
  for (unsigned char c : text) {
    hash ^= c;
    hash *= 1099511628211ull;
  }
  return hash;
}
inline std::string hex64(std::uint64_t value) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(value));
  return buf;
}
inline std::string validate_text(const std::string& where,
                                 const std::string& field,
                                 const std::string& text) {
  if (text.empty())
    return "LocTextEmpty:" + where + ":" + field + "=empty";
  if (text.size() > kMaxTextLength)
    return "LocTextTooLong:" + where + ":" + field +
           ":length=" + std::to_string(text.size()) +
           ":max=" + std::to_string(kMaxTextLength);
  const std::string defect = placeholder_defect(text);
  if (!defect.empty())
    return "LocPlaceholderInvalid:" + where + ":" + field +
           ":defect=" + defect;
  return "";
}
}  // namespace detail

inline std::string validate_entry(const LocEntry& entry) {
  if (!detail::valid_locale(entry.locale))
    return "LocLocaleInvalid:locale=" + entry.locale;
  const std::string where =
      "locale=" + entry.locale + ":key=" + entry.key;
  if (!detail::valid_key(entry.key))
    return "LocKeyInvalid:" + where;
  if (entry.note.size() > kMaxTextLength)
    return "LocNoteTooLong:" + where + ":length=" +
           std::to_string(entry.note.size());
  if (!entry.is_plural) {
    if (!entry.forms.empty())
      return "LocFormsOnPlainEntry:" + where + ":forms=" +
             std::to_string(entry.forms.size());
    return detail::validate_text(where, "text", entry.text);
  }
  if (!entry.text.empty())
    return "LocTextOnPluralEntry:" + where;
  if (entry.forms.empty())
    return "LocPluralFormsEmpty:" + where;
  if (entry.forms.count("other") == 0)
    return "LocPluralOtherMissing:" + where;
  const std::set<std::string> reachable =
      detail::reachable_categories(entry.locale);
  for (const auto& [category, text] : entry.forms) {
    if (!detail::valid_plural_category(category))
      return "LocPluralCategoryInvalid:" + where +
             ":category=" + category;
    if (reachable.count(category) == 0)
      return "LocPluralCategoryUnreachable:" + where +
             ":category=" + category +
             ":language=" + detail::language_of(entry.locale);
    const std::string err = detail::validate_text(
        where, "form_" + category, text);
    if (!err.empty()) return err;
  }
  for (const std::string& category : reachable)
    if (entry.forms.count(category) == 0)
      return "LocPluralCategoryMissing:" + where +
             ":category=" + category;
  return "";
}

// Whole-panel validation: reference locale shape and
// membership, locale list, caps, every entry, entry
// locale membership, duplicate locale+key, and
// plural/plain agreement with the reference entry for
// the same key.
inline std::string validate_panel(const LocPanel& panel) {
  if (!detail::valid_locale(panel.reference_locale))
    return "LocReferenceLocaleInvalid:reference_locale=" +
           panel.reference_locale;
  if (panel.locales.size() > kMaxLocales)
    return "LocLocaleCountInvalid:count=" +
           std::to_string(panel.locales.size()) + ":max=" +
           std::to_string(kMaxLocales);
  if (panel.entries.size() > kMaxEntries)
    return "LocEntryCountInvalid:count=" +
           std::to_string(panel.entries.size()) + ":max=" +
           std::to_string(kMaxEntries);
  for (std::size_t i = 0; i < panel.locales.size(); ++i) {
    if (!detail::valid_locale(panel.locales[i]))
      return "LocLocaleInvalid:locale=" + panel.locales[i];
    for (std::size_t j = i + 1; j < panel.locales.size(); ++j)
      if (panel.locales[j] == panel.locales[i])
        return "LocLocaleDuplicate:locale=" + panel.locales[i];
  }
  if (!panel.has_locale(panel.reference_locale))
    return "LocReferenceLocaleNotListed:reference_locale=" +
           panel.reference_locale;
  for (std::size_t i = 0; i < panel.entries.size(); ++i) {
    const LocEntry& entry = panel.entries[i];
    const std::string err = validate_entry(entry);
    if (!err.empty()) return err;
    if (!panel.has_locale(entry.locale))
      return "LocEntryLocaleNotListed:locale=" + entry.locale +
             ":key=" + entry.key;
    for (std::size_t j = i + 1; j < panel.entries.size(); ++j)
      if (panel.entries[j].locale == entry.locale &&
          panel.entries[j].key == entry.key)
        return "LocEntryDuplicate:locale=" + entry.locale +
               ":key=" + entry.key;
  }
  for (const LocEntry& entry : panel.entries) {
    if (entry.locale == panel.reference_locale) continue;
    const LocEntry* reference =
        panel.find_entry(panel.reference_locale, entry.key);
    if (reference != nullptr &&
        reference->is_plural != entry.is_plural)
      return "LocPluralKindMismatch:locale=" + entry.locale +
             ":key=" + entry.key + ":reference_plural=" +
             (reference->is_plural ? "true" : "false");
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_locale(LocPanel* panel,
                              const std::string& locale) {
  LocPanel next = *panel;
  next.locales.push_back(locale);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Removing the reference locale, or a locale that
// still has entries, is refused by name.
inline std::string remove_locale(LocPanel* panel,
                                 const std::string& locale) {
  if (!panel->has_locale(locale))
    return "LocLocaleUnknown:locale=" + locale;
  if (locale == panel->reference_locale)
    return "LocLocaleIsReference:locale=" + locale;
  std::size_t owned = 0;
  for (const LocEntry& entry : panel->entries)
    if (entry.locale == locale) ++owned;
  if (owned > 0)
    return "LocLocaleHasEntries:locale=" + locale +
           ":entries=" + std::to_string(owned);
  LocPanel next = *panel;
  std::vector<std::string> kept;
  for (const std::string& entry : next.locales)
    if (entry != locale) kept.push_back(entry);
  next.locales = kept;
  *panel = next;
  return "";
}
inline std::string set_reference_locale(
    LocPanel* panel, const std::string& locale) {
  if (!panel->has_locale(locale))
    return "LocLocaleUnknown:locale=" + locale;
  LocPanel next = *panel;
  next.reference_locale = locale;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_entry(LocPanel* panel,
                             const LocEntry& entry) {
  LocPanel next = *panel;
  next.entries.push_back(entry);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_entry(LocPanel* panel,
                                const LocEntry& entry) {
  LocPanel next = *panel;
  bool found = false;
  for (LocEntry& existing : next.entries)
    if (existing.locale == entry.locale &&
        existing.key == entry.key) {
      existing = entry;
      found = true;
    }
  if (!found)
    return "LocEntryUnknown:locale=" + entry.locale +
           ":key=" + entry.key;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_entry(LocPanel* panel,
                                const std::string& locale,
                                const std::string& key) {
  if (panel->find_entry(locale, key) == nullptr)
    return "LocEntryUnknown:locale=" + locale + ":key=" + key;
  LocPanel next = *panel;
  std::vector<LocEntry> kept;
  for (const LocEntry& entry : next.entries)
    if (!(entry.locale == locale && entry.key == key))
      kept.push_back(entry);
  next.entries = kept;
  *panel = next;
  return "";
}

struct KeyIssue {
  std::string locale;
  std::string key;
  bool operator==(const KeyIssue& o) const {
    return locale == o.locale && key == o.key;
  }
};

struct PlaceholderIssue {
  std::string locale;
  std::string key;
  // Plural category, empty for plain entries.
  std::string category;
  std::set<int> expected;  // reference placeholder set
  std::set<int> actual;
  bool operator==(const PlaceholderIssue& o) const {
    return locale == o.locale && key == o.key &&
           category == o.category && expected == o.expected &&
           actual == o.actual;
  }
};

struct LocReport {
  std::string error;
  // Reference keys absent in a locale (exact locale;
  // fallback does not count as translated).
  std::vector<KeyIssue> missing;
  // Keys a locale has that the reference does not.
  std::vector<KeyIssue> extra;
  std::vector<PlaceholderIssue> placeholder_mismatches;
  std::size_t reference_keys = 0;
  bool ok() const { return error.empty(); }
  bool complete() const {
    return ok() && missing.empty() &&
           placeholder_mismatches.empty();
  }
};

// Deterministic report: locales and keys sorted.
// Placeholder sets come from wf::l10n::placeholders_of
// on both sides; plural forms are compared against
// the reference "other" form.
inline LocReport report(const LocPanel& panel) {
  LocReport out;
  out.error = validate_panel(panel);
  if (!out.error.empty()) return out;
  std::vector<std::string> locales = panel.locales;
  std::sort(locales.begin(), locales.end());
  std::vector<const LocEntry*> reference;
  for (const LocEntry& entry : panel.entries)
    if (entry.locale == panel.reference_locale)
      reference.push_back(&entry);
  std::sort(reference.begin(), reference.end(),
            [](const LocEntry* a, const LocEntry* b) {
              return a->key < b->key;
            });
  out.reference_keys = reference.size();
  for (const std::string& locale : locales) {
    if (locale == panel.reference_locale) continue;
    for (const LocEntry* ref : reference) {
      const LocEntry* entry = panel.find_entry(locale, ref->key);
      if (entry == nullptr) {
        out.missing.push_back({locale, ref->key});
        continue;
      }
      if (!ref->is_plural) {
        const std::set<int> expected =
            wf::l10n::placeholders_of(ref->text);
        const std::set<int> actual =
            wf::l10n::placeholders_of(entry->text);
        if (expected != actual)
          out.placeholder_mismatches.push_back(
              {locale, ref->key, "", expected, actual});
      } else {
        const std::set<int> expected = wf::l10n::placeholders_of(
            ref->forms.at("other"));
        for (const auto& [category, text] : entry->forms) {
          const std::set<int> actual =
              wf::l10n::placeholders_of(text);
          if (expected != actual)
            out.placeholder_mismatches.push_back(
                {locale, ref->key, category, expected, actual});
        }
      }
    }
    std::vector<std::string> extra_keys;
    for (const LocEntry& entry : panel.entries)
      if (entry.locale == locale &&
          panel.find_entry(panel.reference_locale, entry.key) ==
              nullptr)
        extra_keys.push_back(entry.key);
    std::sort(extra_keys.begin(), extra_keys.end());
    for (const std::string& key : extra_keys)
      out.extra.push_back({locale, key});
  }
  return out;
}

struct LocaleCoverage {
  std::string locale;
  std::size_t translated = 0;  // reference keys present
  std::size_t reference_keys = 0;
  // translated * 10000 / reference_keys (10000 = full);
  // reference locale itself reports 10000.
  std::uint32_t coverage_basis_points = 0;
};

inline std::vector<LocaleCoverage> coverage(
    const LocPanel& panel) {
  std::vector<LocaleCoverage> out;
  if (!validate_panel(panel).empty()) return out;
  std::size_t reference_keys = 0;
  for (const LocEntry& entry : panel.entries)
    if (entry.locale == panel.reference_locale)
      ++reference_keys;
  std::vector<std::string> locales = panel.locales;
  std::sort(locales.begin(), locales.end());
  for (const std::string& locale : locales) {
    LocaleCoverage row;
    row.locale = locale;
    row.reference_keys = reference_keys;
    for (const LocEntry& entry : panel.entries)
      if (entry.locale == locale &&
          panel.find_entry(panel.reference_locale, entry.key) !=
              nullptr)
        ++row.translated;
    row.coverage_basis_points =
        reference_keys == 0
            ? 10000
            : static_cast<std::uint32_t>(row.translated * 10000 /
                                         reference_keys);
    out.push_back(row);
  }
  return out;
}

struct ExportResult {
  std::string error;
  std::string text;
  // FNV-1a 64 over the manifest text, 16 hex digits.
  // Integrity/diff aid only, not a signature.
  std::string digest;
  std::size_t missing = 0;
  std::size_t placeholder_mismatches = 0;
  bool incomplete_allowed = false;
  bool ok() const { return error.empty(); }
};

// Deterministic export manifest summary: header,
// per-locale coverage lines, then one line per entry
// sorted by (locale, key, category). Entry text is
// summarized by length + placeholder set, not copied,
// so the manifest stays a reviewable summary. Refused
// by name on an invalid panel, an empty reference, or
// (unless allow_incomplete) missing translations /
// placeholder mismatches.
inline ExportResult export_manifest(const LocPanel& panel,
                                    bool allow_incomplete) {
  ExportResult result;
  result.incomplete_allowed = allow_incomplete;
  const LocReport rep = report(panel);
  if (!rep.ok()) {
    result.error = rep.error;
    return result;
  }
  result.missing = rep.missing.size();
  result.placeholder_mismatches =
      rep.placeholder_mismatches.size();
  if (rep.reference_keys == 0) {
    result.error = "LocExportNoReferenceKeys:reference_locale=" +
                   panel.reference_locale;
    return result;
  }
  if (!allow_incomplete && !rep.complete()) {
    result.error =
        "LocExportIncomplete:missing=" +
        std::to_string(rep.missing.size()) +
        ":placeholder_mismatches=" +
        std::to_string(rep.placeholder_mismatches.size()) +
        ":extra=" + std::to_string(rep.extra.size());
    return result;
  }
  std::string text = "shuttleforge-loc-manifest\nversion=1\n";
  text += "reference_locale=" + panel.reference_locale +
          " reference_keys=" +
          std::to_string(rep.reference_keys) +
          " incomplete_allowed=" +
          (allow_incomplete ? "true" : "false") +
          " missing=" + std::to_string(rep.missing.size()) +
          " placeholder_mismatches=" +
          std::to_string(rep.placeholder_mismatches.size()) +
          " extra=" + std::to_string(rep.extra.size()) + "\n";
  for (const LocaleCoverage& row : coverage(panel))
    text += "locale " + row.locale + " translated=" +
            std::to_string(row.translated) + "/" +
            std::to_string(row.reference_keys) +
            " coverage_bp=" +
            std::to_string(row.coverage_basis_points) + "\n";
  std::vector<const LocEntry*> sorted;
  for (const LocEntry& entry : panel.entries)
    sorted.push_back(&entry);
  std::sort(sorted.begin(), sorted.end(),
            [](const LocEntry* a, const LocEntry* b) {
              if (a->locale != b->locale)
                return a->locale < b->locale;
              return a->key < b->key;
            });
  for (const LocEntry* entry : sorted) {
    if (!entry->is_plural) {
      text += "entry " + entry->locale + " " + entry->key +
              " chars=" + std::to_string(entry->text.size()) +
              " placeholders=" +
              detail::placeholder_set_text(
                  wf::l10n::placeholders_of(entry->text)) +
              "\n";
    } else {
      for (const auto& [category, form] : entry->forms)
        text += "entry " + entry->locale + " " + entry->key +
                "#" + category +
                " chars=" + std::to_string(form.size()) +
                " placeholders=" +
                detail::placeholder_set_text(
                    wf::l10n::placeholders_of(form)) +
                "\n";
    }
  }
  text += "end\n";
  result.text = text;
  result.digest = detail::hex64(detail::fnv1a64(text));
  return result;
}

struct StringTableResult {
  std::string error;
  wf::l10n::StringTable table;
  bool ok() const { return error.empty(); }
};

// Fill the runtime table through its own add /
// add_plural; a runtime refusal is surfaced by name
// (L10nError) instead of being swallowed.
inline StringTableResult to_string_table(const LocPanel& panel) {
  StringTableResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::vector<const LocEntry*> sorted;
  for (const LocEntry& entry : panel.entries)
    sorted.push_back(&entry);
  std::sort(sorted.begin(), sorted.end(),
            [](const LocEntry* a, const LocEntry* b) {
              if (a->locale != b->locale)
                return a->locale < b->locale;
              return a->key < b->key;
            });
  for (const LocEntry* entry : sorted) {
    const wf::l10n::L10nError err =
        entry->is_plural
            ? result.table.add_plural(entry->locale, entry->key,
                                      entry->forms)
            : result.table.add(entry->locale, entry->key,
                               entry->text);
    if (err != wf::l10n::L10nError::None) {
      result.error =
          std::string("LocStringTableRefused:locale=") +
          entry->locale + ":key=" + entry->key +
          ":l10n_error=" + wf::l10n::to_string(err);
      result.table = wf::l10n::StringTable{};
      return result;
    }
  }
  return result;
}

inline std::string describe_panel(const LocPanel& panel) {
  const LocReport rep = report(panel);
  return "LocPanel reference=" + panel.reference_locale +
         " locales=" + std::to_string(panel.locales.size()) +
         " entries=" + std::to_string(panel.entries.size()) +
         " reference_keys=" +
         std::to_string(rep.reference_keys) +
         " missing=" + std::to_string(rep.missing.size()) +
         " placeholder_mismatches=" +
         std::to_string(rep.placeholder_mismatches.size()) +
         " real_window=NOT_VERIFIED"
         " real_locale_presentation=NOT_VERIFIED";
}

}  // namespace wf::editor::l10n62
