#pragma once

// Shuttleforge editor, 127th cut B group
// (2026-12-27): global find and replace overlay.
// Until this cut the editor had no cross-source
// text search at all: Ctrl+F is bound per context
// (search_content in the content browser,
// find_in_text in the text editor, shortcuts73)
// and neither renames scene entities, rewrites
// script file contents and renames assets in one
// transaction. This cut adds that layer:
//
//   1. Three-source corpus (host-owned plain
//      data, Corpus127): scene entity names
//      (stable id + name + locked flag, mirroring
//      SceneObject name/locked), script files
//      (path + full text content + read-only
//      flag) and asset names (stable id + name +
//      path + read-only flag). The corpus is
//      validated as a whole (duplicate ids /
//      script paths, empty or overlong names,
//      newline in a name, invalid UTF-8, size
//      caps) and fingerprinted (FNV-1a over every
//      field) so a preview plan can never land on
//      a corpus that moved underneath it.
//   2. Search (search127): literal substring over
//      the selected sources with match-case and
//      whole-word options. Case folding is ASCII
//      only (documented; non-ASCII text matches
//      byte-exact, which is exact for UTF-8).
//      A word byte is [A-Za-z0-9_] or any byte
//      >= 0x80, so a CJK query flanked by CJK
//      text is not a whole-word match. Matches
//      are non-overlapping, left to right (the
//      replace semantics), in deterministic order
//      (entities, then scripts, then assets, each
//      in corpus order, then by offset). Every
//      hit carries its source, item id / label,
//      line (scripts, 1-based; 0 for names),
//      codepoint column, byte offset, the actual
//      matched text (case preserved), a bracketed
//      context snippet and the same snippet with
//      the replacement applied (the preview list
//      the overlay draws). The preview list is
//      capped (options.max_hits) with the true
//      total and a truncated flag always reported;
//      replace never operates on the capped list,
//      it replans over the whole corpus.
//   3. Transactional replace (plan_replace127 /
//      apply_plan127 / replace_all127): the plan
//      is computed and fully validated before
//      anything mutates -- locked entity /
//      read-only script or asset among the hits,
//      a name that would become empty or overlong,
//      an asset-name collision the replace would
//      create, an identical replacement, no
//      matches, or a host validator refusing the
//      candidate corpus all refuse by name with
//      the corpus byte-identical (all-or-nothing:
//      the candidate corpus is built on the side
//      and swapped in only after every check).
//      Applying a plan whose fingerprint no
//      longer matches the corpus refuses by name
//      (stale plan), untouched. Empty replacement
//      is a legal deletion except where it would
//      empty a name (refused above). The
//      replacement is inserted verbatim; the
//      matched text's case is not mirrored.
//   4. Undo integration (replace_all_undoable127):
//      one History116 entry for the whole
//      replace-all. Its apply / revert closures
//      hold before / after corpus snapshots and
//      refuse by name if the live corpus is not
//      exactly the snapshot they expect, so an
//      undo / redo after outside edits cannot
//      silently clobber them (History116 rolls
//      the jump back on a named step failure).
//      A refused plan pushes no history entry.
//      The corpus pointer must outlive the
//      history entries (the same lifetime rule as
//      the 116 EditorDocument adapter).
//   5. Overlay state machine + rendering: open /
//      close / query / replacement / options
//      edits re-search transactionally (an illegal
//      edit refuses by name, state untouched;
//      an empty query is named handling, hits
//      cleared, not a refusal), Up/Down wrap
//      (the palette114 rule), Enter reports a
//      jump-to-hit request for the host (it never
//      replaces), Escape closes. Ctrl+Shift+F is
//      unbound in the shortcuts73 master table
//      (Ctrl+F stays with its per-context
//      actions); check_chord127 verifies the
//      holder and dry-runs registering it, but
//      this cut does not register it and does not
//      mount the overlay in EditorApp -- corpus
//      collection from the live document / script
//      files / asset manifest, the chord wiring
//      and jump-to focus are the mounting step.
//      Rendering draws the card (query /
//      replacement fields, case / whole-word /
//      source toggles, preview rows with source
//      tag + position + context -> after, replace
//      -all and close buttons) and reports clicks
//      through probes; the host performs them.
//   6. Registration verdict: a transient overlay
//      card is chrome, not a panel -- no dock
//      slot, no View-menu toggle, no visibility
//      state (the toast120 / multidoc125 /
//      session126 precedent). It is therefore NOT
//      registered; the app registry stays at 68
//      panels, the View menu / dock seed /
//      settings visibility rows stay 68, the i18n
//      app table stays 114 entries and the
//      palette catalog is unchanged. CJK ripple,
//      counted honestly: the authored zh copy
//      below is deliberately composed only from
//      glyphs already in the merged atlas set
//      (359 glyphs at the 126th cut; the usual
//      wording's glyphs for the find/replace
//      verbs are not in the set, so the copy uses
//      the search / swap wording whose glyphs
//      are), so no authored-copy list is added to
//      i18n106, editor_cjk112.h is untouched and
//      the merge count stays 359. Drawn-zh
//      coverage is asserted in test_editor127
//      exactly as in the ripple cuts.
//
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only); the
// overlay is not mounted in EditorApp
// (kEditorAppMounted=false), so no live document
// / script file / asset manifest is searched or
// renamed by this cut, asset rename is the name
// layer only (the file on disk and the manifest
// entry are the mounting step's transaction),
// and script contents are the host-supplied text
// (no file is read or written here).
// EditorApp::frame needs an RHI device, so the
// whole-window evidence mirrors the editor
// chrome around the real overlay card (the
// 125th/126th cut pattern), it is not a captured
// EditorApp frame. Caller-supplied zh names /
// script text outside the authored copy127 set
// are not guaranteed atlas glyphs. A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including this
// header needs the vendored ImGui include path;
// only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront: same display-order
// guard as the toast120 / multidoc125 overlays.
#include "imgui_internal.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_settings110.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_undohistory116.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::findreplace127 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kRealKeyPressVerified = false;
inline constexpr bool kGpuUploadVerified = false;
// Data layer + overlay card; EditorApp mounting
// (corpus collection, chord wiring, jump focus)
// is a later step (header note 5).
inline constexpr bool kEditorAppMounted = false;
// Overlay, not a panel: no registry entry, the
// app panel count stays 68 (header note 6).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount127 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Ctrl+Shift+F is not registered in the master
// table by this cut (check_chord127 dry-runs it).
inline constexpr bool kChordRegisteredInTable = false;
inline constexpr const char* kChord127 = "Ctrl+Shift+F";
inline constexpr const char* kActionId127 =
    "find_replace_global";
// Named navigation rule: Up/Down wrap around.
inline constexpr bool kWrapAround127 = true;

inline constexpr std::size_t kMaxQueryBytes127 = 256;
inline constexpr std::size_t kMaxReplacementBytes127 = 256;
inline constexpr std::size_t kMaxNameBytes127 = 256;
inline constexpr std::size_t kMaxPathBytes127 = 1024;
inline constexpr std::size_t kMaxScriptBytes127 = 262144;
inline constexpr std::size_t kMaxItemsPerSource127 = 4096;
inline constexpr std::size_t kDefaultMaxHits127 = 512;
inline constexpr std::size_t kMaxHitsCap127 = 4096;
inline constexpr std::size_t kContextRadiusCp127 = 24;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("FindReplace127:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Corpus ---------------------------------------
enum class Source127 { Entity, Script, Asset };

inline const char* source_name127(Source127 source) {
  switch (source) {
    case Source127::Entity: return "entity";
    case Source127::Script: return "script";
    case Source127::Asset: return "asset";
  }
  return "unknown";
}

struct Entity127 {
  std::uint64_t id = 0;
  std::string name;
  bool locked = false;
  bool operator==(const Entity127& other) const {
    return id == other.id && name == other.name &&
           locked == other.locked;
  }
};

struct Script127 {
  std::string path;
  std::string content;
  bool read_only = false;
  bool operator==(const Script127& other) const {
    return path == other.path &&
           content == other.content &&
           read_only == other.read_only;
  }
};

struct Asset127 {
  std::uint64_t id = 0;
  std::string name;
  // Informational (manifest path); replace
  // renames the name layer only (header gap).
  std::string path;
  bool read_only = false;
  bool operator==(const Asset127& other) const {
    return id == other.id && name == other.name &&
           path == other.path &&
           read_only == other.read_only;
  }
};

struct Corpus127 {
  std::vector<Entity127> entities;
  std::vector<Script127> scripts;
  std::vector<Asset127> assets;
  bool operator==(const Corpus127& other) const {
    return entities == other.entities &&
           scripts == other.scripts &&
           assets == other.assets;
  }
  std::size_t item_count() const {
    return entities.size() + scripts.size() +
           assets.size();
  }
};

namespace detail {
inline bool valid_utf8_127(const std::string& text) {
  std::vector<std::uint32_t> cps;
  return i18n106::decode_utf8(text, &cps).empty();
}
inline std::string validate_name127(
    const std::string& name, const char* what,
    std::uint64_t id) {
  if (name.empty() || name.size() > kMaxNameBytes127)
    return err("NameInvalidRefused",
               std::string(what) +
                   " id=" + std::to_string(id) +
                   " name_bytes=" +
                   std::to_string(name.size()));
  if (name.find('\n') != std::string::npos ||
      name.find('\r') != std::string::npos)
    return err("NameNewlineRefused",
               std::string(what) +
                   " id=" + std::to_string(id));
  if (!valid_utf8_127(name))
    return err("NameUtf8Refused",
               std::string(what) +
                   " id=" + std::to_string(id));
  return "";
}
}  // namespace detail

inline std::string validate_corpus127(
    const Corpus127& corpus) {
  if (corpus.entities.size() > kMaxItemsPerSource127 ||
      corpus.scripts.size() > kMaxItemsPerSource127 ||
      corpus.assets.size() > kMaxItemsPerSource127)
    return detail::err(
        "CorpusTooLargeRefused",
        "entities=" +
            std::to_string(corpus.entities.size()) +
            " scripts=" +
            std::to_string(corpus.scripts.size()) +
            " assets=" +
            std::to_string(corpus.assets.size()) +
            " max_per_source=" +
            std::to_string(kMaxItemsPerSource127));
  for (std::size_t i = 0; i < corpus.entities.size();
       ++i) {
    const Entity127& entity = corpus.entities[i];
    if (entity.id == 0)
      return detail::err("EntityIdInvalidRefused",
                         "index=" + std::to_string(i));
    const std::string valid = detail::validate_name127(
        entity.name, "entity", entity.id);
    if (!valid.empty()) return valid;
    for (std::size_t j = i + 1;
         j < corpus.entities.size(); ++j)
      if (corpus.entities[j].id == entity.id)
        return detail::err(
            "DuplicateEntityIdRefused",
            "id=" + std::to_string(entity.id));
  }
  for (std::size_t i = 0; i < corpus.scripts.size();
       ++i) {
    const Script127& script = corpus.scripts[i];
    if (script.path.empty() ||
        script.path.size() > kMaxPathBytes127)
      return detail::err(
          "ScriptPathInvalidRefused",
          "index=" + std::to_string(i) + " path_bytes=" +
              std::to_string(script.path.size()));
    if (!detail::valid_utf8_127(script.path))
      return detail::err("ScriptPathUtf8Refused",
                         "index=" + std::to_string(i));
    if (script.content.size() > kMaxScriptBytes127)
      return detail::err(
          "ScriptTooLargeRefused",
          "path=" + script.path + " content_bytes=" +
              std::to_string(script.content.size()) +
              " max=" +
              std::to_string(kMaxScriptBytes127));
    if (!detail::valid_utf8_127(script.content))
      return detail::err("ScriptUtf8Refused",
                         "path=" + script.path);
    for (std::size_t j = i + 1; j < corpus.scripts.size();
         ++j)
      if (corpus.scripts[j].path == script.path)
        return detail::err("DuplicateScriptPathRefused",
                           "path=" + script.path);
  }
  for (std::size_t i = 0; i < corpus.assets.size(); ++i) {
    const Asset127& asset = corpus.assets[i];
    if (asset.id == 0)
      return detail::err("AssetIdInvalidRefused",
                         "index=" + std::to_string(i));
    const std::string valid = detail::validate_name127(
        asset.name, "asset", asset.id);
    if (!valid.empty()) return valid;
    if (asset.path.size() > kMaxPathBytes127 ||
        !detail::valid_utf8_127(asset.path))
      return detail::err(
          "AssetPathInvalidRefused",
          "id=" + std::to_string(asset.id) +
              " path_bytes=" +
              std::to_string(asset.path.size()));
    for (std::size_t j = i + 1; j < corpus.assets.size();
         ++j)
      if (corpus.assets[j].id == asset.id)
        return detail::err(
            "DuplicateAssetIdRefused",
            "id=" + std::to_string(asset.id));
  }
  return "";
}

// FNV-1a over every field, length-prefixed so
// field boundaries cannot alias. A plan carries
// the fingerprint of the corpus it was computed
// from; applying it to a moved corpus refuses.
inline std::uint64_t fingerprint127(
    const Corpus127& corpus) {
  std::uint64_t hash = 1469598103934665603ull;
  const auto mix = [&hash](std::uint64_t value) {
    for (int i = 0; i < 8; ++i) {
      hash ^= (value >> (i * 8)) & 0xffull;
      hash *= 1099511628211ull;
    }
  };
  const auto mix_text = [&mix](const std::string& text) {
    mix(static_cast<std::uint64_t>(text.size()));
    for (unsigned char ch : text) mix(ch);
  };
  mix(corpus.entities.size());
  for (const Entity127& entity : corpus.entities) {
    mix(entity.id);
    mix_text(entity.name);
    mix(entity.locked ? 1 : 0);
  }
  mix(corpus.scripts.size());
  for (const Script127& script : corpus.scripts) {
    mix_text(script.path);
    mix_text(script.content);
    mix(script.read_only ? 1 : 0);
  }
  mix(corpus.assets.size());
  for (const Asset127& asset : corpus.assets) {
    mix(asset.id);
    mix_text(asset.name);
    mix_text(asset.path);
    mix(asset.read_only ? 1 : 0);
  }
  return hash;
}

// ---- Options / query validation -------------------
struct Options127 {
  bool case_sensitive = false;
  bool whole_word = false;
  bool include_entities = true;
  bool include_scripts = true;
  bool include_assets = true;
  // Preview-list cap only; totals are uncapped
  // and replace replans over the whole corpus.
  std::size_t max_hits = kDefaultMaxHits127;
  bool operator==(const Options127& other) const {
    return case_sensitive == other.case_sensitive &&
           whole_word == other.whole_word &&
           include_entities == other.include_entities &&
           include_scripts == other.include_scripts &&
           include_assets == other.include_assets &&
           max_hits == other.max_hits;
  }
};

inline std::string validate_options127(
    const Options127& options) {
  if (!options.include_entities &&
      !options.include_scripts &&
      !options.include_assets)
    return detail::err("NoSourceSelectedRefused",
                       "entities=false scripts=false "
                       "assets=false");
  if (options.max_hits < 1 ||
      options.max_hits > kMaxHitsCap127)
    return detail::err(
        "MaxHitsInvalidRefused",
        "max_hits=" + std::to_string(options.max_hits) +
            " supported=1.." +
            std::to_string(kMaxHitsCap127));
  return "";
}

inline std::string validate_query127(
    const std::string& query) {
  if (query.empty())
    return detail::err("QueryEmptyRefused", "query_bytes=0");
  if (query.size() > kMaxQueryBytes127)
    return detail::err(
        "QueryTooLongRefused",
        "query_bytes=" + std::to_string(query.size()) +
            " max=" + std::to_string(kMaxQueryBytes127));
  if (query.find('\n') != std::string::npos ||
      query.find('\r') != std::string::npos)
    return detail::err("QueryNewlineRefused",
                       "query_bytes=" +
                           std::to_string(query.size()));
  if (!detail::valid_utf8_127(query))
    return detail::err("QueryUtf8Refused",
                       "query_bytes=" +
                           std::to_string(query.size()));
  return "";
}

// Empty replacement is a legal deletion.
inline std::string validate_replacement127(
    const std::string& replacement) {
  if (replacement.size() > kMaxReplacementBytes127)
    return detail::err(
        "ReplacementTooLongRefused",
        "replacement_bytes=" +
            std::to_string(replacement.size()) + " max=" +
            std::to_string(kMaxReplacementBytes127));
  if (replacement.find('\n') != std::string::npos ||
      replacement.find('\r') != std::string::npos)
    return detail::err(
        "ReplacementNewlineRefused",
        "replacement_bytes=" +
            std::to_string(replacement.size()));
  if (!detail::valid_utf8_127(replacement))
    return detail::err(
        "ReplacementUtf8Refused",
        "replacement_bytes=" +
            std::to_string(replacement.size()));
  return "";
}

// ---- Matching core --------------------------------
namespace detail {
inline char fold_ascii127(char ch) {
  return (ch >= 'A' && ch <= 'Z')
             ? static_cast<char>(ch - 'A' + 'a')
             : ch;
}
inline bool word_byte127(unsigned char ch) {
  return (ch >= 'a' && ch <= 'z') ||
         (ch >= 'A' && ch <= 'Z') ||
         (ch >= '0' && ch <= '9') || ch == '_' ||
         ch >= 0x80;
}
inline bool match_at127(const std::string& text,
                        std::size_t at,
                        const std::string& query,
                        const Options127& options) {
  if (at + query.size() > text.size()) return false;
  for (std::size_t i = 0; i < query.size(); ++i) {
    const char a = text[at + i];
    const char b = query[i];
    if (options.case_sensitive ? a != b
                               : fold_ascii127(a) !=
                                     fold_ascii127(b))
      return false;
  }
  if (options.whole_word) {
    if (at > 0 &&
        word_byte127(
            static_cast<unsigned char>(text[at - 1])))
      return false;
    const std::size_t after = at + query.size();
    if (after < text.size() &&
        word_byte127(
            static_cast<unsigned char>(text[after])))
      return false;
  }
  return true;
}
// Non-overlapping occurrences, left to right.
// Inputs are UTF-8 validated by the callers; the
// byte scan is safe because ASCII bytes never
// occur inside a multibyte UTF-8 sequence.
inline std::vector<std::size_t> occurrences127(
    const std::string& text, const std::string& query,
    const Options127& options) {
  std::vector<std::size_t> out;
  if (query.empty() || text.size() < query.size())
    return out;
  std::size_t at = 0;
  while (at + query.size() <= text.size()) {
    if (match_at127(text, at, query, options)) {
      out.push_back(at);
      at += query.size();
    } else {
      ++at;
    }
  }
  return out;
}
// Replace every occurrence in one text; the
// count is occurrences127's size by construction.
inline std::string replaced_text127(
    const std::string& text, const std::string& query,
    const std::string& replacement,
    const Options127& options, std::size_t* count) {
  const std::vector<std::size_t> hits =
      occurrences127(text, query, options);
  if (count != nullptr) *count = hits.size();
  if (hits.empty()) return text;
  std::string out;
  std::size_t cursor = 0;
  for (std::size_t at : hits) {
    out.append(text, cursor, at - cursor);
    out += replacement;
    cursor = at + query.size();
  }
  out.append(text, cursor, std::string::npos);
  return out;
}
// Codepoint index of a byte offset (offset is a
// match start inside validated UTF-8).
inline std::size_t cp_index127(const std::string& text,
                               std::size_t byte_offset) {
  std::size_t count = 0;
  for (std::size_t i = 0;
       i < byte_offset && i < text.size(); ++i)
    if ((static_cast<unsigned char>(text[i]) & 0xC0) !=
        0x80)
      ++count;
  return count;
}
// Byte offset of a codepoint index (clamped).
inline std::size_t byte_of_cp127(const std::string& text,
                                 std::size_t cp_index) {
  std::size_t count = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if ((static_cast<unsigned char>(text[i]) & 0xC0) ==
        0x80)
      continue;
    if (count == cp_index) return i;
    ++count;
  }
  return text.size();
}
// Bracketed context snippet around one match in
// one line (or name): "...prefix[match]suffix..."
// with the window bounded in codepoints. With
// `after` set the bracket holds the replacement.
inline std::string context_snippet127(
    const std::string& line, std::size_t match_byte,
    std::size_t match_bytes,
    const std::string& bracket_text) {
  const std::size_t match_cp =
      cp_index127(line, match_byte);
  const std::size_t begin_cp =
      match_cp > kContextRadiusCp127
          ? match_cp - kContextRadiusCp127
          : 0;
  const std::size_t end_cp =
      match_cp + cp_index127(line.substr(match_byte),
                             match_bytes) +
      kContextRadiusCp127;
  const std::size_t begin_byte =
      byte_of_cp127(line, begin_cp);
  const std::size_t end_byte = byte_of_cp127(line, end_cp);
  std::string out;
  if (begin_byte > 0) out += "...";
  out.append(line, begin_byte, match_byte - begin_byte);
  out += "[";
  out += bracket_text;
  out += "]";
  const std::size_t suffix_begin = match_byte + match_bytes;
  if (end_byte > suffix_begin)
    out.append(line, suffix_begin, end_byte - suffix_begin);
  if (end_byte < line.size()) out += "...";
  return out;
}
}  // namespace detail

// ---- Search / preview list ------------------------
struct Hit127 {
  Source127 source = Source127::Entity;
  std::size_t item_index = 0;
  // Entity / asset id; 0 for scripts (path is the
  // identity, carried in item_label).
  std::uint64_t item_id = 0;
  // Entity name / script path / asset name.
  std::string item_label;
  // Scripts: 1-based line. Names: 0.
  std::size_t line = 0;
  // 1-based codepoint column within line / name.
  std::size_t column_cp = 0;
  // Byte offset within the name / script content.
  std::size_t byte_offset = 0;
  // The actual matched text, case preserved.
  std::string match_text;
  std::string context;
  // Same snippet with the replacement applied.
  std::string context_after;
  // Locked entity / read-only script or asset:
  // shown in the preview, blocks replace-all.
  bool locked = false;
  bool operator==(const Hit127& other) const {
    return source == other.source &&
           item_index == other.item_index &&
           item_id == other.item_id &&
           item_label == other.item_label &&
           line == other.line &&
           column_cp == other.column_cp &&
           byte_offset == other.byte_offset &&
           match_text == other.match_text &&
           context == other.context &&
           context_after == other.context_after &&
           locked == other.locked;
  }
};

struct SearchResult127 {
  std::string error;
  std::vector<Hit127> hits;
  std::size_t total = 0;
  std::size_t entity_total = 0;
  std::size_t script_total = 0;
  std::size_t asset_total = 0;
  bool truncated = false;
  bool ok() const { return error.empty(); }
};

// Search the selected sources. `replacement` is
// only used for the preview's context_after (an
// identical replacement previews fine; replace
// refuses it). Refusals (invalid corpus /
// options / query / replacement) return no hits.
inline SearchResult127 search127(
    const Corpus127& corpus, const std::string& query,
    const std::string& replacement,
    const Options127& options) {
  SearchResult127 out;
  out.error = validate_corpus127(corpus);
  if (!out.error.empty()) return out;
  out.error = validate_options127(options);
  if (!out.error.empty()) return out;
  out.error = validate_query127(query);
  if (!out.error.empty()) return out;
  out.error = validate_replacement127(replacement);
  if (!out.error.empty()) return out;

  const auto push_hit = [&out, &options](Hit127 hit) {
    ++out.total;
    switch (hit.source) {
      case Source127::Entity: ++out.entity_total; break;
      case Source127::Script: ++out.script_total; break;
      case Source127::Asset: ++out.asset_total; break;
    }
    if (out.hits.size() < options.max_hits)
      out.hits.push_back(std::move(hit));
  };
  const auto name_hits = [&push_hit, &query, &replacement,
                          &options](
                             Source127 source,
                             std::size_t index,
                             std::uint64_t id,
                             const std::string& name,
                             bool locked) {
    for (std::size_t at :
         detail::occurrences127(name, query, options)) {
      Hit127 hit;
      hit.source = source;
      hit.item_index = index;
      hit.item_id = id;
      hit.item_label = name;
      hit.line = 0;
      hit.column_cp = detail::cp_index127(name, at) + 1;
      hit.byte_offset = at;
      hit.match_text = name.substr(at, query.size());
      hit.context = detail::context_snippet127(
          name, at, query.size(), hit.match_text);
      hit.context_after = detail::context_snippet127(
          name, at, query.size(), replacement);
      hit.locked = locked;
      push_hit(std::move(hit));
    }
  };

  if (options.include_entities)
    for (std::size_t i = 0; i < corpus.entities.size();
         ++i)
      name_hits(Source127::Entity, i,
                corpus.entities[i].id,
                corpus.entities[i].name,
                corpus.entities[i].locked);
  if (options.include_scripts)
    for (std::size_t i = 0; i < corpus.scripts.size();
         ++i) {
      const Script127& script = corpus.scripts[i];
      std::size_t line_begin = 0;
      std::size_t line_number = 1;
      while (line_begin <= script.content.size()) {
        const std::size_t nl =
            script.content.find('\n', line_begin);
        const std::size_t line_end =
            nl == std::string::npos ? script.content.size()
                                    : nl;
        std::string line = script.content.substr(
            line_begin, line_end - line_begin);
        if (!line.empty() && line.back() == '\r')
          line.pop_back();
        for (std::size_t at :
             detail::occurrences127(line, query, options)) {
          Hit127 hit;
          hit.source = Source127::Script;
          hit.item_index = i;
          hit.item_id = 0;
          hit.item_label = script.path;
          hit.line = line_number;
          hit.column_cp = detail::cp_index127(line, at) + 1;
          hit.byte_offset = line_begin + at;
          hit.match_text = line.substr(at, query.size());
          hit.context = detail::context_snippet127(
              line, at, query.size(), hit.match_text);
          hit.context_after = detail::context_snippet127(
              line, at, query.size(), replacement);
          hit.locked = script.read_only;
          push_hit(std::move(hit));
        }
        if (nl == std::string::npos) break;
        line_begin = nl + 1;
        ++line_number;
      }
    }
  if (options.include_assets)
    for (std::size_t i = 0; i < corpus.assets.size(); ++i)
      name_hits(Source127::Asset, i, corpus.assets[i].id,
                corpus.assets[i].name,
                corpus.assets[i].read_only);
  out.truncated = out.total > out.hits.size();
  return out;
}

// ---- Transactional replace ------------------------
struct ItemEdit127 {
  Source127 source = Source127::Entity;
  std::size_t item_index = 0;
  std::uint64_t item_id = 0;
  std::string item_label;
  std::size_t occurrences = 0;
  // Name / script content before and after.
  std::string before_text;
  std::string after_text;
};

struct Plan127 {
  std::string error;
  std::string query;
  std::string replacement;
  Options127 options;
  std::uint64_t fingerprint_before = 0;
  std::vector<ItemEdit127> edits;
  // The candidate corpus, built and validated on
  // the side; apply swaps it in whole.
  Corpus127 after;
  std::size_t total_occurrences = 0;
  std::size_t entity_occurrences = 0;
  std::size_t script_occurrences = 0;
  std::size_t asset_occurrences = 0;
  bool ok() const { return error.empty(); }
};

using Validator127 =
    std::function<std::string(const Corpus127&)>;

// Compute and fully validate a replace-all plan.
// Any refusal is named and no corpus is touched
// (the input is const; the candidate lives in the
// plan). The host validator, when given, judges
// the candidate corpus before the plan may land.
inline Plan127 plan_replace127(
    const Corpus127& corpus, const std::string& query,
    const std::string& replacement,
    const Options127& options,
    const Validator127& validator = nullptr) {
  Plan127 plan;
  plan.query = query;
  plan.replacement = replacement;
  plan.options = options;
  plan.fingerprint_before = fingerprint127(corpus);
  plan.error = validate_corpus127(corpus);
  if (!plan.error.empty()) return plan;
  plan.error = validate_options127(options);
  if (!plan.error.empty()) return plan;
  plan.error = validate_query127(query);
  if (!plan.error.empty()) return plan;
  plan.error = validate_replacement127(replacement);
  if (!plan.error.empty()) return plan;
  if (replacement == query) {
    plan.error = detail::err(
        "ReplaceIdenticalRefused",
        "query_bytes=" + std::to_string(query.size()));
    return plan;
  }

  Corpus127 candidate = corpus;
  std::string locked_refusal;
  std::size_t locked_hits = 0;
  const auto note_locked = [&locked_refusal, &locked_hits](
                               Source127 source,
                               const std::string& label,
                               std::size_t count) {
    locked_hits += count;
    if (locked_refusal.empty())
      locked_refusal = detail::err(
          "LockedItemRefused",
          std::string("source=") +
              source_name127(source) + " item=" + label);
  };

  if (options.include_entities)
    for (std::size_t i = 0; i < corpus.entities.size();
         ++i) {
      const Entity127& entity = corpus.entities[i];
      std::size_t count = 0;
      const std::string after = detail::replaced_text127(
          entity.name, query, replacement, options,
          &count);
      if (count == 0) continue;
      if (entity.locked) {
        note_locked(Source127::Entity, entity.name, count);
        continue;
      }
      if (after.empty()) {
        plan.error = detail::err(
            "EmptyNameAfterReplaceRefused",
            "source=entity id=" +
                std::to_string(entity.id) +
                " item=" + entity.name);
        return plan;
      }
      if (after.size() > kMaxNameBytes127) {
        plan.error = detail::err(
            "NameTooLongAfterReplaceRefused",
            "source=entity id=" +
                std::to_string(entity.id) +
                " after_bytes=" +
                std::to_string(after.size()));
        return plan;
      }
      candidate.entities[i].name = after;
      ItemEdit127 edit;
      edit.source = Source127::Entity;
      edit.item_index = i;
      edit.item_id = entity.id;
      edit.item_label = entity.name;
      edit.occurrences = count;
      edit.before_text = entity.name;
      edit.after_text = after;
      plan.edits.push_back(std::move(edit));
      plan.entity_occurrences += count;
    }
  if (options.include_scripts)
    for (std::size_t i = 0; i < corpus.scripts.size();
         ++i) {
      const Script127& script = corpus.scripts[i];
      std::size_t count = 0;
      const std::string after = detail::replaced_text127(
          script.content, query, replacement, options,
          &count);
      if (count == 0) continue;
      if (script.read_only) {
        note_locked(Source127::Script, script.path, count);
        continue;
      }
      if (after.size() > kMaxScriptBytes127) {
        plan.error = detail::err(
            "ScriptTooLargeAfterReplaceRefused",
            "path=" + script.path + " after_bytes=" +
                std::to_string(after.size()) + " max=" +
                std::to_string(kMaxScriptBytes127));
        return plan;
      }
      candidate.scripts[i].content = after;
      ItemEdit127 edit;
      edit.source = Source127::Script;
      edit.item_index = i;
      edit.item_id = 0;
      edit.item_label = script.path;
      edit.occurrences = count;
      edit.before_text = script.content;
      edit.after_text = after;
      plan.edits.push_back(std::move(edit));
      plan.script_occurrences += count;
    }
  if (options.include_assets)
    for (std::size_t i = 0; i < corpus.assets.size();
         ++i) {
      const Asset127& asset = corpus.assets[i];
      std::size_t count = 0;
      const std::string after = detail::replaced_text127(
          asset.name, query, replacement, options, &count);
      if (count == 0) continue;
      if (asset.read_only) {
        note_locked(Source127::Asset, asset.name, count);
        continue;
      }
      if (after.empty()) {
        plan.error = detail::err(
            "EmptyNameAfterReplaceRefused",
            "source=asset id=" + std::to_string(asset.id) +
                " item=" + asset.name);
        return plan;
      }
      if (after.size() > kMaxNameBytes127) {
        plan.error = detail::err(
            "NameTooLongAfterReplaceRefused",
            "source=asset id=" + std::to_string(asset.id) +
                " after_bytes=" +
                std::to_string(after.size()));
        return plan;
      }
      candidate.assets[i].name = after;
      ItemEdit127 edit;
      edit.source = Source127::Asset;
      edit.item_index = i;
      edit.item_id = asset.id;
      edit.item_label = asset.name;
      edit.occurrences = count;
      edit.before_text = asset.name;
      edit.after_text = after;
      plan.edits.push_back(std::move(edit));
      plan.asset_occurrences += count;
    }

  plan.total_occurrences = plan.entity_occurrences +
                           plan.script_occurrences +
                           plan.asset_occurrences;
  if (!locked_refusal.empty()) {
    // All-or-nothing: one locked hit blocks the
    // whole replace, the editable hits included.
    plan.error = locked_refusal +
                 " locked_hits=" +
                 std::to_string(locked_hits) +
                 " editable_hits=" +
                 std::to_string(plan.total_occurrences);
    plan.edits.clear();
    return plan;
  }
  if (plan.total_occurrences == 0) {
    plan.error = detail::err("NoMatchesRefused",
                             "query=" + query);
    return plan;
  }
  // An asset-name collision the replace would
  // create (a changed asset landing on another
  // asset's standing or new name) refuses whole.
  for (const ItemEdit127& edit : plan.edits) {
    if (edit.source != Source127::Asset) continue;
    for (std::size_t j = 0; j < candidate.assets.size();
         ++j) {
      if (j == edit.item_index) continue;
      if (candidate.assets[j].name != edit.after_text)
        continue;
      plan.error = detail::err(
          "AssetNameCollisionRefused",
          "name=" + edit.after_text + " asset_id=" +
              std::to_string(edit.item_id) +
              " collides_with_id=" +
              std::to_string(candidate.assets[j].id));
      plan.edits.clear();
      return plan;
    }
  }
  plan.error = validate_corpus127(candidate);
  if (!plan.error.empty()) {
    plan.error = detail::err("CandidateInvalidRefused",
                             plan.error);
    plan.edits.clear();
    return plan;
  }
  if (validator) {
    const std::string verdict = validator(candidate);
    if (!verdict.empty()) {
      plan.error =
          detail::err("ValidatorRefused", verdict);
      plan.edits.clear();
      return plan;
    }
  }
  plan.after = std::move(candidate);
  return plan;
}

struct ReplaceResult127 {
  std::string error;
  std::size_t total_occurrences = 0;
  std::size_t entity_occurrences = 0;
  std::size_t script_occurrences = 0;
  std::size_t asset_occurrences = 0;
  std::size_t items_changed = 0;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline ReplaceResult127 result_of_plan127(
    const Plan127& plan) {
  ReplaceResult127 out;
  out.error = plan.error;
  out.total_occurrences = plan.total_occurrences;
  out.entity_occurrences = plan.entity_occurrences;
  out.script_occurrences = plan.script_occurrences;
  out.asset_occurrences = plan.asset_occurrences;
  out.items_changed = plan.edits.size();
  return out;
}
}  // namespace detail

// Land a validated plan whole. A corpus whose
// fingerprint moved since planning refuses by
// name, byte-identical.
inline ReplaceResult127 apply_plan127(Corpus127* corpus,
                                      const Plan127& plan) {
  ReplaceResult127 out = detail::result_of_plan127(plan);
  if (corpus == nullptr) {
    out.error = detail::err("NullTarget", "apply_plan127");
    return out;
  }
  if (!plan.ok()) return out;
  if (fingerprint127(*corpus) != plan.fingerprint_before) {
    out.error = detail::err(
        "StalePlanRefused",
        "plan_fingerprint=" +
            std::to_string(plan.fingerprint_before) +
            " corpus_fingerprint=" +
            std::to_string(fingerprint127(*corpus)));
    return out;
  }
  *corpus = plan.after;
  return out;
}

// Plan + apply in one call (no undo entry).
inline ReplaceResult127 replace_all127(
    Corpus127* corpus, const std::string& query,
    const std::string& replacement,
    const Options127& options,
    const Validator127& validator = nullptr) {
  if (corpus == nullptr) {
    ReplaceResult127 out;
    out.error = detail::err("NullTarget", "replace_all127");
    return out;
  }
  const Plan127 plan = plan_replace127(
      *corpus, query, replacement, options, validator);
  return apply_plan127(corpus, plan);
}

// Plan + apply as ONE History116 entry. A refused
// plan touches neither corpus nor history. The
// entry's closures hold before/after snapshots
// and refuse by name on a diverged corpus, so
// undo/redo never clobber outside edits. The
// corpus pointer must outlive the history entry.
inline ReplaceResult127 replace_all_undoable127(
    Corpus127* corpus,
    undohistory116::History116* history,
    const std::string& query,
    const std::string& replacement,
    const Options127& options,
    const Validator127& validator = nullptr) {
  ReplaceResult127 out;
  if (corpus == nullptr || history == nullptr) {
    out.error = detail::err(
        "NullTarget",
        std::string("replace_all_undoable127 corpus=") +
            (corpus != nullptr ? "set" : "null") +
            " history=" +
            (history != nullptr ? "set" : "null"));
    return out;
  }
  const Plan127 plan = plan_replace127(
      *corpus, query, replacement, options, validator);
  out = detail::result_of_plan127(plan);
  if (!plan.ok()) return out;
  const std::shared_ptr<Corpus127> before =
      std::make_shared<Corpus127>(*corpus);
  const std::shared_ptr<Corpus127> after =
      std::make_shared<Corpus127>(plan.after);
  std::string label = "Find/replace: " + query + " -> " +
                      replacement;
  if (label.size() >
      undohistory116::kMaxLabelLength116)
    label.resize(undohistory116::kMaxLabelLength116);
  const std::string detail_text =
      "occurrences=" +
      std::to_string(plan.total_occurrences) +
      " entities=" +
      std::to_string(plan.entity_occurrences) +
      " scripts=" +
      std::to_string(plan.script_occurrences) +
      " assets=" + std::to_string(plan.asset_occurrences);
  const undohistory116::Result116 executed =
      history->execute(
          label, detail_text,
          [corpus, before, after]() -> std::string {
            if (!(*corpus == *before))
              return detail::err(
                  "StaleCorpusRefused",
                  "apply expected=before_snapshot");
            *corpus = *after;
            return "";
          },
          [corpus, before, after]() -> std::string {
            if (!(*corpus == *after))
              return detail::err(
                  "StaleCorpusRefused",
                  "revert expected=after_snapshot");
            *corpus = *before;
            return "";
          });
  if (!executed.ok()) {
    out.error =
        detail::err("HistoryRefused", executed.error);
    return out;
  }
  return out;
}

// ---- Chord check ----------------------------------
// Ctrl+Shift+F (global) is this overlay's chord.
// Ctrl+F stays with search_content (content
// browser) and find_in_text (text editor). The
// check names the standing holder and dry-runs
// registering the action on a copy of the table;
// this cut registers nothing (mounting step).
struct ChordCheck127 {
  std::string error;
  std::string chord = kChord127;
  std::string holder;  // action id or ""
  bool free = false;
  bool registrable = false;
  std::string register_error;
  bool ok() const { return error.empty(); }
};

inline ChordCheck127 check_chord127(
    const shortcuts73::ShortcutTable& table) {
  ChordCheck127 out;
  const std::string valid =
      shortcuts73::validate_table(table);
  if (!valid.empty()) {
    out.error = detail::err("ShortcutTableRefused", valid);
    return out;
  }
  const shortcuts73::LookupResult lookup =
      shortcuts73::lookup_shortcut(
          table, kChord127,
          shortcuts73::ShortcutContext::Global);
  if (lookup.found) out.holder = lookup.entry.action_id;
  out.free = !lookup.found;
  if (!out.free) return out;
  shortcuts73::ShortcutTable copy = table;
  shortcuts73::ShortcutEntry entry;
  entry.action_id = kActionId127;
  entry.label = "Find and replace (global)";
  entry.chord = kChord127;
  entry.context = shortcuts73::ShortcutContext::Global;
  entry.panel_id = "shell";
  out.register_error =
      shortcuts73::register_shortcut(&copy, entry);
  out.registrable = out.register_error.empty();
  return out;
}

// ---- Overlay state machine ------------------------
struct State127 {
  bool open = false;
  std::string query;
  std::string replacement;
  Options127 options;
  std::vector<Hit127> hits;
  std::size_t total = 0;
  std::size_t entity_total = 0;
  std::size_t script_total = 0;
  std::size_t asset_total = 0;
  bool truncated = false;
  int selected = -1;  // index into hits, -1 = none
  std::uint64_t opens_total = 0;
  std::uint64_t searches_total = 0;
  std::uint64_t replaces_total = 0;
  std::uint64_t replaced_occurrences = 0;
  std::uint64_t refusals_total = 0;
  std::string last_error;
  std::string last_status = "initial";
};

namespace detail {
inline std::string refuse_state127(
    State127* state, const std::string& error) {
  if (state != nullptr) {
    state->refusals_total += 1;
    state->last_error = error;
    state->last_status = error;
  }
  return error;
}
// Re-run the preview search for the standing
// query / replacement / options. An empty query
// is named handling (hits cleared, no refusal).
// A search refusal (the corpus went invalid)
// clears the stale preview and names the error.
inline std::string refresh127(State127* state,
                              const Corpus127& corpus) {
  if (state->query.empty()) {
    state->hits.clear();
    state->total = 0;
    state->entity_total = 0;
    state->script_total = 0;
    state->asset_total = 0;
    state->truncated = false;
    state->selected = -1;
    state->last_status = "query_empty";
    return "";
  }
  const SearchResult127 search = search127(
      corpus, state->query, state->replacement,
      state->options);
  if (!search.ok()) {
    state->hits.clear();
    state->total = 0;
    state->entity_total = 0;
    state->script_total = 0;
    state->asset_total = 0;
    state->truncated = false;
    state->selected = -1;
    return refuse_state127(state, search.error);
  }
  state->hits = search.hits;
  state->total = search.total;
  state->entity_total = search.entity_total;
  state->script_total = search.script_total;
  state->asset_total = search.asset_total;
  state->truncated = search.truncated;
  state->selected = state->hits.empty() ? -1 : 0;
  state->searches_total += 1;
  state->last_error.clear();
  state->last_status =
      "hits:" + std::to_string(state->total);
  return "";
}
}  // namespace detail

inline std::string open127(State127* state,
                           const Corpus127& corpus) {
  if (state == nullptr)
    return detail::err("NullTarget", "open127");
  State127 candidate = *state;
  candidate.open = true;
  candidate.opens_total += 1;
  const std::string error =
      detail::refresh127(&candidate, corpus);
  if (!error.empty()) {
    // The overlay still opens (the refusal is
    // shown in the card); the preview is empty.
    *state = std::move(candidate);
    return error;
  }
  *state = std::move(candidate);
  return "";
}

inline std::string close127(State127* state) {
  if (state == nullptr)
    return detail::err("NullTarget", "close127");
  state->open = false;
  state->last_status = "closed";
  return "";
}

// Query edit: an illegal query (newline / too
// long / invalid UTF-8) refuses by name with the
// state untouched; empty clears the preview.
inline std::string set_query127(State127* state,
                                const Corpus127& corpus,
                                const std::string& query) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_query127");
  if (!state->open)
    return detail::refuse_state127(
        state, detail::err("OverlayClosedRefused",
                           "set_query127"));
  if (!query.empty()) {
    const std::string valid = validate_query127(query);
    if (!valid.empty())
      return detail::refuse_state127(state, valid);
  }
  State127 candidate = *state;
  candidate.query = query;
  const std::string error =
      detail::refresh127(&candidate, corpus);
  if (!error.empty() && query.empty())
    return detail::refuse_state127(state, error);
  *state = std::move(candidate);
  return error;
}

inline std::string set_replacement127(
    State127* state, const Corpus127& corpus,
    const std::string& replacement) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_replacement127");
  if (!state->open)
    return detail::refuse_state127(
        state, detail::err("OverlayClosedRefused",
                           "set_replacement127"));
  const std::string valid =
      validate_replacement127(replacement);
  if (!valid.empty())
    return detail::refuse_state127(state, valid);
  State127 candidate = *state;
  candidate.replacement = replacement;
  const std::string error =
      detail::refresh127(&candidate, corpus);
  *state = std::move(candidate);
  return error;
}

inline std::string set_options127(
    State127* state, const Corpus127& corpus,
    const Options127& options) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_options127");
  if (!state->open)
    return detail::refuse_state127(
        state, detail::err("OverlayClosedRefused",
                           "set_options127"));
  const std::string valid = validate_options127(options);
  if (!valid.empty())
    return detail::refuse_state127(state, valid);
  State127 candidate = *state;
  candidate.options = options;
  const std::string error =
      detail::refresh127(&candidate, corpus);
  *state = std::move(candidate);
  return error;
}

// Move the preview selection with wrap-around
// (kWrapAround127). No hits: named refusal.
inline std::string move127(State127* state, int delta) {
  if (state == nullptr)
    return detail::err("NullTarget", "move127");
  if (!state->open)
    return detail::refuse_state127(
        state,
        detail::err("OverlayClosedRefused", "move127"));
  if (state->hits.empty())
    return detail::refuse_state127(
        state, detail::err("NoSelectionRefused",
                           "reason=no_hits wrap=true"));
  const int count = static_cast<int>(state->hits.size());
  int next = (state->selected + delta) % count;
  if (next < 0) next += count;
  state->selected = next;
  state->last_status =
      "selected:" + std::to_string(next);
  return "";
}

enum class Key127 { Up, Down, Enter, Escape, Toggle };

struct KeyResult127 {
  std::string error;
  // opened / closed / moved / jump / ignored_closed
  std::string action;
  // Enter's jump-to-hit request for the host.
  bool has_hit = false;
  Hit127 hit;
  bool ok() const { return error.empty(); }
};

// One key through the state machine. Toggle
// consults the chord check: a chord held by
// another action refuses by name, open state
// unchanged. Enter reports the selected hit as a
// jump request; it never replaces.
inline KeyResult127 key127(State127* state,
                           const Corpus127& corpus,
                           const ChordCheck127& chord,
                           Key127 key) {
  KeyResult127 out;
  if (state == nullptr) {
    out.error = detail::err("NullTarget", "key127");
    return out;
  }
  switch (key) {
    case Key127::Toggle: {
      if (!chord.ok()) {
        out.error = detail::refuse_state127(state,
                                            chord.error);
        return out;
      }
      if (!chord.free) {
        out.error = detail::refuse_state127(
            state,
            detail::err("ChordHeldRefused",
                        std::string("chord=") + kChord127 +
                            " held_by=" + chord.holder));
        return out;
      }
      if (state->open) {
        out.error = close127(state);
        out.action = "closed";
      } else {
        out.error = open127(state, corpus);
        out.action = "opened";
      }
      return out;
    }
    case Key127::Escape:
      if (!state->open) {
        out.action = "ignored_closed";
        return out;
      }
      out.error = close127(state);
      out.action = "closed";
      return out;
    case Key127::Up:
    case Key127::Down:
      out.error =
          move127(state, key == Key127::Down ? 1 : -1);
      if (out.error.empty()) out.action = "moved";
      return out;
    case Key127::Enter: {
      if (!state->open) {
        out.error = detail::refuse_state127(
            state, detail::err("OverlayClosedRefused",
                               "enter"));
        return out;
      }
      if (state->selected < 0 ||
          state->selected >=
              static_cast<int>(state->hits.size())) {
        out.error = detail::refuse_state127(
            state,
            detail::err("NoSelectionRefused",
                        "reason=enter_without_hits"));
        return out;
      }
      out.has_hit = true;
      out.hit = state->hits[static_cast<std::size_t>(
          state->selected)];
      out.action = "jump";
      state->last_status =
          "jump:" +
          std::string(source_name127(out.hit.source)) +
          ":" + out.hit.item_label;
      return out;
    }
  }
  out.action = "ignored";
  return out;
}

// Replace-all from the overlay: one transaction
// (one history entry when a history is given).
// A refusal names itself in the card, corpus and
// history untouched, overlay stays open. On
// success the preview refreshes over the new
// corpus (a replacement containing the query
// legitimately shows fresh hits).
inline ReplaceResult127 replace_all_state127(
    State127* state, Corpus127* corpus,
    undohistory116::History116* history,
    const Validator127& validator = nullptr) {
  ReplaceResult127 out;
  if (state == nullptr || corpus == nullptr) {
    out.error = detail::err(
        "NullTarget",
        std::string("replace_all_state127 state=") +
            (state != nullptr ? "set" : "null") +
            " corpus=" +
            (corpus != nullptr ? "set" : "null"));
    return out;
  }
  if (!state->open) {
    out.error = detail::refuse_state127(
        state, detail::err("OverlayClosedRefused",
                           "replace_all_state127"));
    return out;
  }
  if (state->query.empty()) {
    out.error = detail::refuse_state127(
        state, detail::err("QueryEmptyRefused",
                           "replace_all_state127"));
    return out;
  }
  out = history != nullptr
            ? replace_all_undoable127(
                  corpus, history, state->query,
                  state->replacement, state->options,
                  validator)
            : replace_all127(corpus, state->query,
                             state->replacement,
                             state->options, validator);
  if (!out.ok()) {
    detail::refuse_state127(state, out.error);
    return out;
  }
  state->replaces_total += 1;
  state->replaced_occurrences += out.total_occurrences;
  const std::string refresh_error =
      detail::refresh127(state, *corpus);
  state->last_status =
      "replaced:" +
      std::to_string(out.total_occurrences) +
      " items:" + std::to_string(out.items_changed);
  if (!refresh_error.empty()) state->last_error =
      refresh_error;
  return out;
}

// ---- Bilingual copy -------------------------------
// The zh copy is composed only from glyphs
// already in the merged CJK atlas set (359 at
// the 126th cut), so this cut adds no authored
// -copy list and the merge count is unchanged
// (header note 6). test_editor127 asserts every
// drawn zh codepoint is covered and resolves in
// the UiContext font.
struct Copy127 {
  std::string title = "Find and Replace (global)";
  std::string find_label = "Find";
  std::string find_hint = "Type search text...";
  std::string replace_label = "Replace with";
  std::string replace_hint = "Replacement (empty deletes)";
  std::string match_case = "Match case";
  std::string whole_word = "Whole word";
  std::string source_entities = "Scene entities";
  std::string source_scripts = "Script files";
  std::string source_assets = "Asset names";
  std::string tag_entity = "entity";
  std::string tag_script = "script";
  std::string tag_asset = "asset";
  std::string locked_tag = "locked";
  std::string results_label = "Results";
  std::string no_results = "No results";
  std::string preview_label = "Preview";
  std::string replace_all = "Replace all";
  std::string close_label = "Close";
  std::string refused_prefix = "refused: ";
  std::string footer =
      "Up/Down move (wrap)  Enter jump  Esc close";
  std::string source_tag(Source127 source) const {
    switch (source) {
      case Source127::Entity: return tag_entity;
      case Source127::Script: return tag_script;
      case Source127::Asset: return tag_asset;
    }
    return tag_entity;
  }
};

inline Copy127 copy127(i18n106::Language language) {
  Copy127 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.title = "全局找与换";
  copy.find_label = "搜索";
  copy.find_hint = "输入搜索文本";
  copy.replace_label = "换为";
  copy.replace_hint = "换为文本（可为空）";
  copy.match_case = "分大小写";
  copy.whole_word = "全字匹配";
  copy.source_entities = "场景实体";
  copy.source_scripts = "脚本文件";
  copy.source_assets = "资产名";
  copy.tag_entity = "场景";
  copy.tag_script = "脚本";
  copy.tag_asset = "资产";
  copy.locked_tag = "不可改";
  copy.results_label = "结果";
  copy.no_results = "无结果";
  copy.preview_label = "预览";
  copy.replace_all = "全部换";
  copy.close_label = "关闭";
  copy.refused_prefix = "已拒绝：";
  copy.footer = "上下移动（循环）  回车定位  Esc 关闭";
  return copy;
}

inline std::vector<std::string> drawn_zh_copy127() {
  const Copy127 copy = copy127(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.title);
  out.push_back(copy.find_label);
  out.push_back(copy.find_hint);
  out.push_back(copy.replace_label);
  out.push_back(copy.replace_hint);
  out.push_back(copy.match_case);
  out.push_back(copy.whole_word);
  out.push_back(copy.source_entities);
  out.push_back(copy.source_scripts);
  out.push_back(copy.source_assets);
  out.push_back(copy.tag_entity);
  out.push_back(copy.tag_script);
  out.push_back(copy.tag_asset);
  out.push_back(copy.locked_tag);
  out.push_back(copy.results_label);
  out.push_back(copy.no_results);
  out.push_back(copy.preview_label);
  out.push_back(copy.replace_all);
  out.push_back(copy.close_label);
  out.push_back(copy.refused_prefix);
  out.push_back(copy.footer);
  return out;
}

inline std::string describe127(
    const State127& state,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  return "FindReplace127 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false overlay=true"
         " mounted=false chord=" +
         std::string(kChord127) +
         " chord_registered=false open=" +
         (state.open ? "true" : "false") +
         " hits=" + std::to_string(state.total) +
         " shown=" + std::to_string(state.hits.size()) +
         " truncated=" +
         (state.truncated ? "true" : "false") +
         " selected=" + std::to_string(state.selected) +
         " searches=" +
         std::to_string(state.searches_total) +
         " replaces=" +
         std::to_string(state.replaces_total) +
         " replaced_occurrences=" +
         std::to_string(state.replaced_occurrences) +
         " refusals=" +
         std::to_string(state.refusals_total) +
         " wrap=true"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " real_key=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Overlay rendering ----------------------------
inline constexpr float kCardWidth127 = 860.0f;
inline constexpr int kMaxRowsDrawn127 = 12;

struct RowRect127 {
  int index = -1;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  bool selected = false;
  std::string text;
};

struct Probe127 {
  std::string error;
  bool drawn = false;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  std::string title;
  std::string counts_label;
  int rows_drawn = 0;
  int highlighted_rows = 0;
  int selected_row = -1;
  std::vector<RowRect127> rows;
  float query_x0 = 0.0f;
  float query_y0 = 0.0f;
  float query_x1 = 0.0f;
  float query_y1 = 0.0f;
  float replace_x0 = 0.0f;
  float replace_y0 = 0.0f;
  float replace_x1 = 0.0f;
  float replace_y1 = 0.0f;
  float case_x0 = 0.0f;
  float case_y0 = 0.0f;
  float case_x1 = 0.0f;
  float case_y1 = 0.0f;
  float whole_x0 = 0.0f;
  float whole_y0 = 0.0f;
  float whole_x1 = 0.0f;
  float whole_y1 = 0.0f;
  float replace_all_x0 = 0.0f;
  float replace_all_y0 = 0.0f;
  float replace_all_x1 = 0.0f;
  float replace_all_y1 = 0.0f;
  float close_x0 = 0.0f;
  float close_y0 = 0.0f;
  float close_x1 = 0.0f;
  float close_y1 = 0.0f;
  // Click requests for the host to perform
  // (set_options127 / replace_all_state127 /
  // close127); rendering never searches or
  // replaces. A row click only moves the
  // selection, as in the palette114 body.
  bool case_clicked = false;
  bool whole_clicked = false;
  bool entities_clicked = false;
  bool scripts_clicked = false;
  bool assets_clicked = false;
  bool replace_all_clicked = false;
  bool close_clicked = false;
  int clicked_row = -1;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline ImVec4 token_color127(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
inline ImGuiWindowFlags overlay_flags127() {
  return ImGuiWindowFlags_NoTitleBar |
         ImGuiWindowFlags_NoResize |
         ImGuiWindowFlags_NoMove |
         ImGuiWindowFlags_NoScrollbar |
         ImGuiWindowFlags_NoSavedSettings |
         ImGuiWindowFlags_NoFocusOnAppearing |
         ImGuiWindowFlags_NoNav;
}
inline void begin_idle127(const char* name) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x - 32.0f, display.y - 32.0f),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(32.0f, 32.0f),
                           ImGuiCond_Always);
  ImGui::Begin(name, nullptr,
               overlay_flags127() |
                   ImGuiWindowFlags_NoInputs |
                   ImGuiWindowFlags_NoBackground);
  ImGui::End();
}
inline std::string hit_row_text127(const Hit127& hit,
                                   const Copy127& copy) {
  std::string text = "[" + copy.source_tag(hit.source) +
                     "] " + hit.item_label;
  if (hit.source == Source127::Script)
    text += ":" + std::to_string(hit.line) + ":" +
            std::to_string(hit.column_cp);
  else
    text += " @" + std::to_string(hit.column_cp);
  if (hit.locked) text += " (" + copy.locked_tag + ")";
  text += "  " + hit.context + "  ->  " +
          hit.context_after;
  return text;
}
}  // namespace detail

// Draw the overlay body inside an already-begun
// window. Typing is the state machine's
// set_query127 / set_replacement127, not claimed
// from real keys; the fields show the standing
// text. Real window / click / key / GPU
// NOT_VERIFIED.
inline std::string render_body127(
    State127* state, const theme108::Theme& theme,
    i18n106::Language language, Probe127* probe) {
  Probe127 local;
  Probe127& out = probe != nullptr ? *probe : local;
  out = Probe127();
  if (state == nullptr) {
    out.error = detail::err("NullTarget", "render_body127");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_body127");
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) return out.error;
  const Copy127 copy = copy127(language);
  out.title = copy.title;
  out.counts_label =
      copy.results_label + ": " +
      std::to_string(state->total) + " (" +
      copy.tag_entity + " " +
      std::to_string(state->entity_total) + " / " +
      copy.tag_script + " " +
      std::to_string(state->script_total) + " / " +
      copy.tag_asset + " " +
      std::to_string(state->asset_total) + ")" +
      (state->truncated ? " +" : "");

  const ImVec4 text_color = detail::token_color127(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color127(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));
  const ImVec4 warning = detail::token_color127(
      theme, theme108::Token::Warning,
      theme108::gray(184));
  const ImVec4 selection = detail::token_color127(
      theme, theme108::Token::Selection,
      theme108::gray(58));
  const ImVec4 selection_text = detail::token_color127(
      theme, theme108::Token::SelectionText,
      theme108::gray(242));

  ImGui::PushStyleColor(ImGuiCol_Text, text_color);
  ImGui::TextUnformatted(copy.title.c_str());
  ImGui::PopStyleColor();
  ImGui::SameLine();
  ImGui::PushStyleColor(ImGuiCol_Text, secondary);
  ImGui::Text("%s  %s", kChord127,
              out.counts_label.c_str());
  ImGui::PopStyleColor();

  char query_buffer[512];
  std::snprintf(query_buffer, sizeof(query_buffer), "%s",
                state->query.c_str());
  ImGui::TextUnformatted(copy.find_label.c_str());
  ImGui::SameLine();
  ImGui::SetNextItemWidth(-1.0f);
  ImGui::InputTextWithHint("##findreplace127_query",
                           copy.find_hint.c_str(),
                           query_buffer,
                           sizeof(query_buffer));
  out.query_x0 = ImGui::GetItemRectMin().x;
  out.query_y0 = ImGui::GetItemRectMin().y;
  out.query_x1 = ImGui::GetItemRectMax().x;
  out.query_y1 = ImGui::GetItemRectMax().y;

  char replace_buffer[512];
  std::snprintf(replace_buffer, sizeof(replace_buffer),
                "%s", state->replacement.c_str());
  ImGui::TextUnformatted(copy.replace_label.c_str());
  ImGui::SameLine();
  ImGui::SetNextItemWidth(-1.0f);
  ImGui::InputTextWithHint("##findreplace127_replace",
                           copy.replace_hint.c_str(),
                           replace_buffer,
                           sizeof(replace_buffer));
  out.replace_x0 = ImGui::GetItemRectMin().x;
  out.replace_y0 = ImGui::GetItemRectMin().y;
  out.replace_x1 = ImGui::GetItemRectMax().x;
  out.replace_y1 = ImGui::GetItemRectMax().y;

  bool case_value = state->options.case_sensitive;
  if (ImGui::Checkbox(copy.match_case.c_str(),
                      &case_value))
    out.case_clicked = true;
  out.case_x0 = ImGui::GetItemRectMin().x;
  out.case_y0 = ImGui::GetItemRectMin().y;
  out.case_x1 = ImGui::GetItemRectMax().x;
  out.case_y1 = ImGui::GetItemRectMax().y;
  ImGui::SameLine();
  bool whole_value = state->options.whole_word;
  if (ImGui::Checkbox(copy.whole_word.c_str(),
                      &whole_value))
    out.whole_clicked = true;
  out.whole_x0 = ImGui::GetItemRectMin().x;
  out.whole_y0 = ImGui::GetItemRectMin().y;
  out.whole_x1 = ImGui::GetItemRectMax().x;
  out.whole_y1 = ImGui::GetItemRectMax().y;
  ImGui::SameLine();
  bool entities_value = state->options.include_entities;
  if (ImGui::Checkbox(copy.source_entities.c_str(),
                      &entities_value))
    out.entities_clicked = true;
  ImGui::SameLine();
  bool scripts_value = state->options.include_scripts;
  if (ImGui::Checkbox(copy.source_scripts.c_str(),
                      &scripts_value))
    out.scripts_clicked = true;
  ImGui::SameLine();
  bool assets_value = state->options.include_assets;
  if (ImGui::Checkbox(copy.source_assets.c_str(),
                      &assets_value))
    out.assets_clicked = true;

  ImGui::Separator();
  ImGui::PushStyleColor(ImGuiCol_Text, secondary);
  ImGui::Text("%s  %s", copy.preview_label.c_str(),
              out.counts_label.c_str());
  ImGui::PopStyleColor();
  const int rows = std::min(
      kMaxRowsDrawn127,
      static_cast<int>(state->hits.size()));
  int first = 0;
  if (state->selected >= rows && rows > 0)
    first = state->selected - rows + 1;
  for (int i = 0; i < rows; ++i) {
    const int index = first + i;
    const Hit127& hit =
        state->hits[static_cast<std::size_t>(index)];
    const std::string text =
        detail::hit_row_text127(hit, copy);
    const std::string label =
        text + "###findreplace127_" +
        std::to_string(index);
    const bool selected = index == state->selected;
    if (selected) {
      ImGui::PushStyleColor(ImGuiCol_Header, selection);
      ImGui::PushStyleColor(ImGuiCol_Text, selection_text);
    }
    if (ImGui::Selectable(label.c_str(), selected) &&
        state->open) {
      state->selected = index;
      out.clicked_row = index;
    }
    if (selected) ImGui::PopStyleColor(2);
    RowRect127 rect;
    rect.index = index;
    rect.x0 = ImGui::GetItemRectMin().x;
    rect.y0 = ImGui::GetItemRectMin().y;
    rect.x1 = ImGui::GetItemRectMax().x;
    rect.y1 = ImGui::GetItemRectMax().y;
    rect.selected = selected;
    rect.text = text;
    if (selected) {
      ++out.highlighted_rows;
      out.selected_row = index;
    }
    out.rows.push_back(std::move(rect));
    ++out.rows_drawn;
  }
  if (state->hits.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::TextUnformatted(copy.no_results.c_str());
    ImGui::PopStyleColor();
  }
  ImGui::Separator();
  if (ImGui::Button(copy.replace_all.c_str()))
    out.replace_all_clicked = true;
  out.replace_all_x0 = ImGui::GetItemRectMin().x;
  out.replace_all_y0 = ImGui::GetItemRectMin().y;
  out.replace_all_x1 = ImGui::GetItemRectMax().x;
  out.replace_all_y1 = ImGui::GetItemRectMax().y;
  ImGui::SameLine();
  if (ImGui::Button(copy.close_label.c_str()))
    out.close_clicked = true;
  out.close_x0 = ImGui::GetItemRectMin().x;
  out.close_y0 = ImGui::GetItemRectMin().y;
  out.close_x1 = ImGui::GetItemRectMax().x;
  out.close_y1 = ImGui::GetItemRectMax().y;
  ImGui::SameLine();
  ImGui::PushStyleColor(ImGuiCol_Text, secondary);
  ImGui::TextUnformatted(copy.footer.c_str());
  ImGui::PopStyleColor();
  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text, warning);
    ImGui::TextWrapped(
        "%s%s", copy.refused_prefix.c_str(),
        state->last_error.c_str());
    ImGui::PopStyleColor();
  }
  out.drawn = true;
  return "";
}

// Draw the centred overlay card inside an
// already-begun frame. Closed draws no card and
// is not an error, but still Begins the idle
// window (display-order guard).
inline std::string render_overlay127(
    State127* state, const theme108::Theme& theme,
    i18n106::Language language, Probe127* probe) {
  Probe127 local;
  Probe127& out = probe != nullptr ? *probe : local;
  out = Probe127();
  if (state == nullptr) {
    out.error =
        detail::err("NullTarget", "render_overlay127");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_overlay127");
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    detail::begin_idle127("###findreplace127");
    return out.error;
  }
  if (!state->open) {
    detail::begin_idle127("###findreplace127");
    return "";
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float width =
      std::min(kCardWidth127,
               std::max(420.0f, display.x - 32.0f));
  const int drawn_rows = std::max(
      1, std::min(kMaxRowsDrawn127,
                  static_cast<int>(state->hits.size())));
  const float wanted_height =
      216.0f + static_cast<float>(drawn_rows) * 20.0f +
      (state->last_error.empty() ? 0.0f : 36.0f);
  const float height = std::min(
      wanted_height, std::max(320.0f, display.y - 96.0f));
  const float x = (display.x - width) * 0.5f;
  const float y = std::max(32.0f, display.y * 0.08f);
  out.x0 = x;
  out.y0 = y;
  out.x1 = x + width;
  out.y1 = y + height;
  const ImVec4 card_bg = detail::token_color127(
      theme, theme108::Token::PanelAlt,
      theme108::gray(28));
  const ImVec4 card_edge = detail::token_color127(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(width, height),
                           ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, card_bg);
  ImGui::PushStyleColor(ImGuiCol_Border, card_edge);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
  if (ImGui::Begin("###findreplace127", nullptr,
                   detail::overlay_flags127())) {
    if (ImGuiWindow* window =
            ImGui::FindWindowByName("###findreplace127");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);
    Probe127 body;
    out.error =
        render_body127(state, theme, language, &body);
    const float card_x0 = out.x0;
    const float card_y0 = out.y0;
    const float card_x1 = out.x1;
    const float card_y1 = out.y1;
    out = body;
    out.x0 = card_x0;
    out.y0 = card_y0;
    out.x1 = card_x1;
    out.y1 = card_y1;
  }
  ImGui::End();
  ImGui::PopStyleVar();
  ImGui::PopStyleColor(2);
  return out.error;
}

// ---- Whole-window evidence frame ------------------
// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). Menu bar, panels /
// viewport, status bar, and the real overlay card
// last. Real window / click / key / GPU
// NOT_VERIFIED.
struct WholeWindowProbe127 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  Probe127 overlay;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window127(
    State127* state,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme,
    WholeWindowProbe127* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe127 local;
  WholeWindowProbe127& out =
      probe != nullptr ? *probe : local;
  out = WholeWindowProbe127();
  if (state == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window127");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window127");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry,
                                settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry,
                                settings.visibility);
  if (!seed.ok()) {
    out.error = seed.error;
    return out.error;
  }
  out.dock_seed_entries = seed.entries.size();

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : recent118::kEvidenceMenuKeys118) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      ++out.menu_labels;
      if (open) {
        ImGui::MenuItem("Panels", nullptr, false, false);
        ImGui::EndMenu();
      }
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float left_width = 320.0f;
  const float status_height = 24.0f;
  const float body_height =
      display.y - menu_height - status_height;
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  if (ImGui::Begin("Panels###panels127", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped("%s",
                       describe127(*state, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport127", nullptr,
                   panel_flags)) {
    const Copy127 overlay_copy =
        copy127(settings.language.current);
    ImGui::TextWrapped("%s", overlay_copy.title.c_str());
    ImGui::TextWrapped("%s %s", kChord127,
                       state->open ? "open" : "closed");
    ImGui::TextWrapped(
        "%s", describe127(*state, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, status_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags status_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("StatusBar###status127", nullptr,
                   status_flags)) {
    ImGui::Text("FindReplace hits=%zu replaced=%llu "
                "Theme: %s",
                state->total,
                static_cast<unsigned long long>(
                    state->replaced_occurrences),
                theme.name.c_str());
  }
  ImGui::End();

  out.error = render_overlay127(
      state, theme, settings.language.current,
      &out.overlay);
  return out.error;
}

}  // namespace wf::editor::findreplace127
