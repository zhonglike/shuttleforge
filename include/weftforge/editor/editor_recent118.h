#pragma once

// Shuttleforge editor, 118th cut B group
// (2026-12-27): recent files / project browser
// data layer + panel, registered as the 68th
// app-registry panel and mounted in EditorApp.
// Registration verdict: full ripple, following
// the 117th cut's undo-history precedent (the
// ripple is mechanical and controlled: one
// registry entry on top of the 67, one i18n
// entry, the palette catalog grows by the same
// generic builder, authored zh copy joins the
// CJK atlas merge). Historical scopes stay true
// as scoped: registry73 default 65, settings111
// app registry 66, undohistory117 app registry
// 67 / i18n 113 / catalog 112 are unchanged;
// registry73::kLastCut moves 117 -> 118 so the
// new entry validates (test_editor117's gate
// check is relaxed to >= 117, its scoped 67
// assertions untouched).
//
//   1. Recent list: path / kind / last-opened
//      unix time / pinned / missing. Recording
//      de-duplicates on the lexically normalized
//      path (backslashes folded, "." and ".."
//      resolved without touching the disk),
//      pinned entries sort first, then newest
//      first, path ascending as the tiebreak, so
//      order is deterministic. Capacity is a hard
//      bound: overflow evicts the oldest unpinned
//      entries (never the just-recorded one) and
//      reports the eviction count; if every other
//      entry is pinned the record refuses by name
//      instead of evicting a pin or itself.
//      Refreshing existence only marks missing
//      entries, it never silently deletes them;
//      removal is an explicit caller action.
//      Serialization is a strict line format with
//      percent-escaped paths; parsing is
//      transactional (a malformed text refuses by
//      name and leaves the target list untouched).
//   2. Project browser: a file listing (fixture
//      or a real directory scan) classified into
//      scenes / scripts / assets / other with
//      counts, the project-root marker
//      (project.wfproj at the root, the format
//      project.h writes) probed by name, and a
//      deterministic sort (kind group, then
//      relative path) independent of input order.
//      The directory scan never follows directory
//      symlinks (counted as skipped) and refuses
//      by name past the entry cap instead of
//      silently truncating.
//   3. Display paths are desensitized: a home
//      prefix collapses to "~" and the user-name
//      segment of /home/<name>/, /Users/<name>/
//      and <drive>:/Users/<name>/ is masked, so
//      the panel and evidence never print the
//      owner's physical location; fixture paths
//      in tests/evidence are neutral placeholders.
//   4. EditorApp mount: opening / creating /
//      saving a project records its root in the
//      recent list and rescans the browser over
//      the real project directory; clicking a
//      project row reopens it through
//      EditorApp::open_project, pin buttons
//      toggle pins. The list is session state:
//      it is not persisted to disk yet (the
//      serializer is the persistence format, the
//      host wiring is a later cut).
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real panel body (the 111th/115th/117th cut
// pattern), it is not a captured EditorApp
// frame. Recent-list persistence to disk is NOT
// wired; a missing entry is marked, never
// auto-removed. A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_cmdpalette114.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_settings110.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_undohistory117.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::recent118 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRegisteredAsPanel = true;
inline constexpr bool kRecentPersistedToDisk = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

inline constexpr const char* kRecentPanelId =
    "recent_projects";
inline constexpr const char* kRecentPanelTitle =
    "Recent Files & Projects";
inline constexpr const char* kRecentPanelTitleZh =
    "最近文件与项目";
inline constexpr std::size_t kHistoricalPanelCount = 65;
inline constexpr std::size_t kSettingsPanelCount = 66;
inline constexpr std::size_t kUndoPanelCount = 67;
inline constexpr std::size_t kAppPanelCount = 68;

// Recent-list bounds. The default capacity is a
// product choice, not a silent truncation: every
// eviction is counted in the record result.
inline constexpr std::size_t kDefaultCapacity = 24;
inline constexpr std::size_t kMaxCapacity = 256;
inline constexpr std::size_t kMaxPathLength = 1024;
inline constexpr std::size_t kMaxScanEntries = 10000;
inline constexpr const char* kProjectMarkerFile =
    "project.wfproj";

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Recent118:") + name + ":" + ctx;
}
inline bool is_space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
inline std::string trim(const std::string& text) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && is_space(text[begin])) ++begin;
  while (end > begin && is_space(text[end - 1])) --end;
  return text.substr(begin, end - begin);
}
inline std::string lower(std::string text) {
  for (char& c : text)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return text;
}
}  // namespace detail

// ---- Entry kinds ----------------------------------
enum class EntryKind118 { Project, Scene, Script, Asset, Other };

inline const char* kind_name118(EntryKind118 kind) {
  switch (kind) {
    case EntryKind118::Project: return "project";
    case EntryKind118::Scene: return "scene";
    case EntryKind118::Script: return "script";
    case EntryKind118::Asset: return "asset";
    case EntryKind118::Other: return "other";
  }
  return "other";
}

inline bool parse_kind118(const std::string& name,
                          EntryKind118* kind) {
  if (kind == nullptr) return false;
  if (name == "project") *kind = EntryKind118::Project;
  else if (name == "scene") *kind = EntryKind118::Scene;
  else if (name == "script") *kind = EntryKind118::Script;
  else if (name == "asset") *kind = EntryKind118::Asset;
  else if (name == "other") *kind = EntryKind118::Other;
  else return false;
  return true;
}

// Extension of the final path component, lowercased
// with the dot; "" when there is none. A leading dot
// (dotfile) is not an extension.
inline std::string extension118(const std::string& path) {
  const std::size_t slash = path.find_last_of('/');
  const std::size_t begin =
      slash == std::string::npos ? 0 : slash + 1;
  const std::size_t dot = path.find_last_of('.');
  if (dot == std::string::npos || dot <= begin) return "";
  return detail::lower(path.substr(dot));
}

inline std::string file_name118(const std::string& path) {
  const std::size_t slash = path.find_last_of('/');
  if (slash == std::string::npos) return path;
  return path.substr(slash + 1);
}

// Classify by marker name / extension. A project
// root directory (no extension) classifies Other
// here; callers recording a project root pass
// EntryKind118::Project explicitly.
inline EntryKind118 classify_path118(const std::string& path) {
  if (file_name118(path) == kProjectMarkerFile)
    return EntryKind118::Project;
  const std::string ext = extension118(path);
  if (ext == ".wfproj") return EntryKind118::Project;
  if (ext == ".wfscene") return EntryKind118::Scene;
  if (ext == ".wfscript" || ext == ".aicl" || ext == ".aijs")
    return EntryKind118::Script;
  static const char* kAssetExts[] = {
      ".png",  ".jpg",  ".jpeg", ".tga",  ".bmp",  ".ktx2",
      ".gltf", ".glb",  ".obj",  ".fbx",  ".wav",  ".ogg",
      ".mp3",  ".flac", ".ttf",  ".otf",  ".wfmat", ".wfprefab"};
  for (const char* asset : kAssetExts)
    if (ext == asset) return EntryKind118::Asset;
  return EntryKind118::Other;
}

// ---- Path normalization ---------------------------
// Lexical only, no disk access: trim, fold
// backslashes, collapse duplicate slashes, resolve
// "." and ".." segments. A leading "~/" home anchor
// and a Windows drive prefix survive; ".." past an
// absolute root is clamped, past a relative start it
// is kept (it still names a real relative path).
// Control characters and empty paths refuse by name.
inline std::string normalize_path118(const std::string& raw,
                                     std::string* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "normalize_path118");
  const std::string trimmed = detail::trim(raw);
  if (trimmed.empty())
    return detail::err("EmptyPathRefused", "normalize_path118");
  if (trimmed.size() > kMaxPathLength)
    return detail::err("PathTooLongRefused",
                       "len=" + std::to_string(trimmed.size()));
  std::string folded;
  folded.reserve(trimmed.size());
  for (char c : trimmed) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (byte < 0x20 || byte == 0x7f)
      return detail::err("ControlCharInPathRefused",
                         "normalize_path118");
    folded += (c == '\\') ? '/' : c;
  }
  std::string prefix;
  std::string rest = folded;
  bool absolute = false;
  if (rest.size() >= 2 && rest[0] == '~' && rest[1] == '/') {
    prefix = "~/";
    rest = rest.substr(2);
    absolute = true;
  } else if (rest.size() >= 3 &&
             ((rest[0] >= 'A' && rest[0] <= 'Z') ||
              (rest[0] >= 'a' && rest[0] <= 'z')) &&
             rest[1] == ':' && rest[2] == '/') {
    prefix = rest.substr(0, 3);
    rest = rest.substr(3);
    absolute = true;
  } else if (!rest.empty() && rest[0] == '/') {
    prefix = "/";
    rest = rest.substr(1);
    absolute = true;
  }
  std::vector<std::string> segments;
  std::size_t at = 0;
  while (at <= rest.size()) {
    const std::size_t slash = rest.find('/', at);
    const std::string segment = rest.substr(
        at, slash == std::string::npos ? std::string::npos
                                       : slash - at);
    if (!segment.empty() && segment != ".") {
      if (segment == "..") {
        if (!segments.empty() && segments.back() != "..") {
          segments.pop_back();
        } else if (!absolute) {
          segments.push_back(segment);
        }
      } else {
        segments.push_back(segment);
      }
    }
    if (slash == std::string::npos) break;
    at = slash + 1;
  }
  std::string joined = prefix;
  for (std::size_t i = 0; i < segments.size(); ++i) {
    if (i != 0) joined += "/";
    joined += segments[i];
  }
  if (joined.empty()) joined = ".";
  if (joined.size() > 1 && joined.back() == '/' &&
      joined != "~/")
    joined.pop_back();
  *out = joined;
  return "";
}

inline bool is_normalized118(const std::string& path) {
  std::string normalized;
  return normalize_path118(path, &normalized).empty() &&
         normalized == path;
}

// Desensitized display form: an explicit home
// prefix collapses to "~", and the user-name
// segment of the usual home layouts is masked.
// Everything else prints as stored (fixture paths
// are neutral placeholders by construction).
inline std::string display_path118(
    const std::string& path,
    const std::string& home_prefix = "") {
  std::string normalized;
  if (!normalize_path118(path, &normalized).empty())
    return path;
  if (!home_prefix.empty()) {
    std::string home;
    if (normalize_path118(home_prefix, &home).empty() &&
        normalized.size() > home.size() &&
        normalized.compare(0, home.size(), home) == 0 &&
        normalized[home.size()] == '/') {
      return "~" + normalized.substr(home.size());
    }
    if (normalized == home) return "~";
  }
  static const char* kHomeRoots[] = {"/home/", "/Users/"};
  for (const char* root : kHomeRoots) {
    const std::string root_text = root;
    if (normalized.compare(0, root_text.size(), root_text) ==
        0) {
      const std::size_t slash =
          normalized.find('/', root_text.size());
      if (slash != std::string::npos)
        return root_text + "~" + normalized.substr(slash);
      return root_text + "~";
    }
  }
  // <drive>:/Users/<name>/...
  if (normalized.size() > 9 && normalized[1] == ':' &&
      normalized.compare(2, 7, "/Users/") == 0) {
    const std::size_t slash = normalized.find('/', 9);
    if (slash != std::string::npos)
      return normalized.substr(0, 9) + "~" +
             normalized.substr(slash);
    return normalized.substr(0, 9) + "~";
  }
  return normalized;
}

// ---- Recent list ----------------------------------
struct RecentEntry118 {
  std::string path;  // normalized form
  EntryKind118 kind = EntryKind118::Other;
  std::int64_t last_opened_unix = 0;  // 0 = unknown
  bool pinned = false;
  bool missing = false;  // marked, never auto-deleted
  bool operator==(const RecentEntry118& other) const {
    return path == other.path && kind == other.kind &&
           last_opened_unix == other.last_opened_unix &&
           pinned == other.pinned && missing == other.missing;
  }
};

struct RecentList118 {
  std::size_t capacity = kDefaultCapacity;
  std::vector<RecentEntry118> entries;  // sorted, see below
  bool operator==(const RecentList118& other) const {
    return capacity == other.capacity &&
           entries == other.entries;
  }
};

// Order invariant: pinned first; inside each group
// newest first; path ascending breaks ties, so the
// order never depends on insertion history alone.
inline bool recent_before118(const RecentEntry118& a,
                             const RecentEntry118& b) {
  if (a.pinned != b.pinned) return a.pinned;
  if (a.last_opened_unix != b.last_opened_unix)
    return a.last_opened_unix > b.last_opened_unix;
  return a.path < b.path;
}

inline void sort_recent118(RecentList118* list) {
  std::sort(list->entries.begin(), list->entries.end(),
            recent_before118);
}

inline std::string validate_recent118(
    const RecentList118& list) {
  if (list.capacity == 0 || list.capacity > kMaxCapacity)
    return detail::err(
        "CapacityOutOfRangeRefused",
        "capacity=" + std::to_string(list.capacity));
  if (list.entries.size() > list.capacity)
    return detail::err(
        "OverCapacityRefused",
        "entries=" + std::to_string(list.entries.size()) +
            " capacity=" + std::to_string(list.capacity));
  for (std::size_t i = 0; i < list.entries.size(); ++i) {
    const RecentEntry118& entry = list.entries[i];
    if (!is_normalized118(entry.path))
      return detail::err("PathNotNormalizedRefused", entry.path);
    if (entry.last_opened_unix < 0)
      return detail::err("NegativeTimestampRefused", entry.path);
    for (std::size_t j = i + 1; j < list.entries.size(); ++j)
      if (list.entries[j].path == entry.path)
        return detail::err("DuplicatePathRefused", entry.path);
    if (i != 0 && recent_before118(entry, list.entries[i - 1]))
      return detail::err("OrderInvariantRefused", entry.path);
  }
  return "";
}

struct RecordResult118 {
  std::string error;
  bool inserted = false;    // new entry vs de-duplicated
  std::size_t evicted = 0;  // oldest unpinned dropped
  bool ok() const { return error.empty(); }
};

// Record an open. De-duplicates on the normalized
// path: the pin and a known timestamp survive a
// re-record, an explicit non-Other kind replaces
// the stored kind, and a fresh record clears the
// missing mark (the file was just opened).
// Transactional: any refusal leaves *list untouched.
inline RecordResult118 record_recent118(
    RecentList118* list, const std::string& raw_path,
    EntryKind118 kind, std::int64_t last_opened_unix) {
  RecordResult118 out;
  if (list == nullptr) {
    out.error = detail::err("NullTarget", "record_recent118");
    return out;
  }
  if (last_opened_unix < 0) {
    out.error = detail::err("NegativeTimestampRefused",
                            "record_recent118");
    return out;
  }
  std::string path;
  out.error = normalize_path118(raw_path, &path);
  if (!out.error.empty()) return out;
  out.error = validate_recent118(*list);
  if (!out.error.empty()) return out;

  RecentList118 next = *list;
  bool found = false;
  for (RecentEntry118& entry : next.entries) {
    if (entry.path != path) continue;
    found = true;
    if (last_opened_unix > 0)
      entry.last_opened_unix = last_opened_unix;
    if (kind != EntryKind118::Other) entry.kind = kind;
    entry.missing = false;
    break;
  }
  if (!found) {
    RecentEntry118 entry;
    entry.path = path;
    entry.kind = kind;
    entry.last_opened_unix = last_opened_unix;
    next.entries.push_back(std::move(entry));
    out.inserted = true;
  }
  sort_recent118(&next);
  while (next.entries.size() > next.capacity) {
    // Evict the oldest unpinned entry other than
    // the one just recorded: a record never evicts
    // itself and never evicts a pin. When every
    // other entry is pinned there is no candidate
    // and the record refuses by name.
    std::size_t victim = next.entries.size();
    for (std::size_t i = next.entries.size(); i-- > 0;) {
      if (!next.entries[i].pinned &&
          next.entries[i].path != path) {
        victim = i;
        break;
      }
    }
    if (victim == next.entries.size()) {
      out.error = detail::err(
          "CapacityPinnedRefused",
          "capacity=" + std::to_string(next.capacity) +
              " all other entries pinned");
      out.inserted = false;
      out.evicted = 0;
      return out;
    }
    next.entries.erase(next.entries.begin() +
                       static_cast<std::ptrdiff_t>(victim));
    ++out.evicted;
  }
  out.error = validate_recent118(next);
  if (!out.error.empty()) return out;
  *list = std::move(next);
  return out;
}

inline std::string set_pinned118(RecentList118* list,
                                 const std::string& raw_path,
                                 bool pinned) {
  if (list == nullptr)
    return detail::err("NullTarget", "set_pinned118");
  std::string path;
  std::string error = normalize_path118(raw_path, &path);
  if (!error.empty()) return error;
  error = validate_recent118(*list);
  if (!error.empty()) return error;
  RecentList118 next = *list;
  bool found = false;
  for (RecentEntry118& entry : next.entries) {
    if (entry.path != path) continue;
    entry.pinned = pinned;
    found = true;
    break;
  }
  if (!found)
    return detail::err("EntryNotFoundRefused", path);
  sort_recent118(&next);
  *list = std::move(next);
  return "";
}

// Explicit removal only; refresh never calls this.
inline std::string remove_recent118(
    RecentList118* list, const std::string& raw_path) {
  if (list == nullptr)
    return detail::err("NullTarget", "remove_recent118");
  std::string path;
  std::string error = normalize_path118(raw_path, &path);
  if (!error.empty()) return error;
  RecentList118 next = *list;
  const std::size_t before = next.entries.size();
  next.entries.erase(
      std::remove_if(next.entries.begin(), next.entries.end(),
                     [&path](const RecentEntry118& entry) {
                       return entry.path == path;
                     }),
      next.entries.end());
  if (next.entries.size() == before)
    return detail::err("EntryNotFoundRefused", path);
  *list = std::move(next);
  return "";
}

struct RefreshResult118 {
  std::string error;
  std::size_t missing = 0;
  std::size_t present = 0;
  bool ok() const { return error.empty(); }
};

// Mark entries whose path no longer exists. The
// entries stay in the list, marked; nothing is
// silently deleted. The predicate receives the
// stored (normalized) path.
inline RefreshResult118 refresh_missing118(
    RecentList118* list,
    const std::function<bool(const std::string&)>& exists) {
  RefreshResult118 out;
  if (list == nullptr) {
    out.error = detail::err("NullTarget", "refresh_missing118");
    return out;
  }
  if (!exists) {
    out.error =
        detail::err("NullPredicateRefused", "refresh_missing118");
    return out;
  }
  out.error = validate_recent118(*list);
  if (!out.error.empty()) return out;
  for (RecentEntry118& entry : list->entries) {
    entry.missing = !exists(entry.path);
    if (entry.missing) ++out.missing;
    else ++out.present;
  }
  return out;
}

inline std::size_t pinned_count118(const RecentList118& list) {
  std::size_t count = 0;
  for (const RecentEntry118& entry : list.entries)
    if (entry.pinned) ++count;
  return count;
}

inline std::size_t missing_count118(const RecentList118& list) {
  std::size_t count = 0;
  for (const RecentEntry118& entry : list.entries)
    if (entry.missing) ++count;
  return count;
}

// ---- Serialization --------------------------------
// Strict line format:
//   shuttleforge-recent118 v1 capacity=<n>
//   entry kind=<kind> pinned=<0|1> missing=<0|1>
//         ts=<unix> path=<percent-escaped>
// Paths escape %, space, '=', control bytes and DEL
// as %XX; UTF-8 bytes pass through. Parsing is
// transactional and refuses malformed input by name.
inline std::string escape_path118(const std::string& path) {
  static const char* kHex = "0123456789ABCDEF";
  std::string out;
  for (char c : path) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (byte < 0x21 || byte == 0x7f || c == '%' || c == '=') {
      out += '%';
      out += kHex[byte >> 4];
      out += kHex[byte & 0x0f];
    } else {
      out += c;
    }
  }
  return out;
}

inline std::string serialize_recent118(
    const RecentList118& list, std::string* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "serialize_recent118");
  const std::string error = validate_recent118(list);
  if (!error.empty()) return error;
  std::string text = "shuttleforge-recent118 v1 capacity=" +
                     std::to_string(list.capacity) + "\n";
  for (const RecentEntry118& entry : list.entries) {
    text += "entry kind=";
    text += kind_name118(entry.kind);
    text += entry.pinned ? " pinned=1" : " pinned=0";
    text += entry.missing ? " missing=1" : " missing=0";
    text += " ts=" + std::to_string(entry.last_opened_unix);
    text += " path=" + escape_path118(entry.path) + "\n";
  }
  *out = std::move(text);
  return "";
}

namespace detail {
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty()) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    const std::uint64_t digit =
        static_cast<std::uint64_t>(c - '0');
    if (result > (UINT64_MAX - digit) / 10) return false;
    result = result * 10 + digit;
  }
  *value = result;
  return true;
}
inline int hex_value(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}
inline std::string unescape_path118(const std::string& text,
                                    std::string* out) {
  std::string result;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') {
      result += text[i];
      continue;
    }
    if (i + 2 >= text.size())
      return err("BadEscapeRefused", text);
    const int hi = hex_value(text[i + 1]);
    const int lo = hex_value(text[i + 2]);
    if (hi < 0 || lo < 0)
      return err("BadEscapeRefused", text);
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return "";
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t at = 0;
  while (at < text.size()) {
    const std::size_t newline = text.find('\n', at);
    if (newline == std::string::npos) {
      lines.push_back(text.substr(at));
      break;
    }
    lines.push_back(text.substr(at, newline - at));
    at = newline + 1;
  }
  return lines;
}
inline std::vector<std::string> split_spaces(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t at = 0;
  while (at < line.size()) {
    const std::size_t space = line.find(' ', at);
    if (space == std::string::npos) {
      fields.push_back(line.substr(at));
      break;
    }
    fields.push_back(line.substr(at, space - at));
    at = space + 1;
  }
  return fields;
}
}  // namespace detail

inline std::string parse_recent118(const std::string& text,
                                   RecentList118* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse_recent118");
  const std::vector<std::string> lines =
      detail::split_lines(text);
  if (lines.empty())
    return detail::err("EmptyDocumentRefused", "parse_recent118");
  const std::vector<std::string> header =
      detail::split_spaces(lines[0]);
  if (header.size() != 3 || header[0] != "shuttleforge-recent118" ||
      header[1] != "v1" ||
      header[2].compare(0, 9, "capacity=") != 0) {
    return detail::err("BadHeaderRefused", lines[0]);
  }
  std::uint64_t capacity = 0;
  if (!detail::parse_u64(header[2].substr(9), &capacity) ||
      capacity == 0 || capacity > kMaxCapacity) {
    return detail::err("BadCapacityRefused", header[2]);
  }
  RecentList118 next;
  next.capacity = static_cast<std::size_t>(capacity);
  for (std::size_t i = 1; i < lines.size(); ++i) {
    const std::string& line = lines[i];
    if (line.empty())
      return detail::err("BlankLineRefused",
                         "line=" + std::to_string(i + 1));
    const std::vector<std::string> fields =
        detail::split_spaces(line);
    if (fields.size() != 6 || fields[0] != "entry")
      return detail::err("BadEntryLineRefused", line);
    RecentEntry118 entry;
    bool seen_kind = false;
    bool seen_pinned = false;
    bool seen_missing = false;
    bool seen_ts = false;
    bool seen_path = false;
    for (std::size_t f = 1; f < fields.size(); ++f) {
      const std::string& field = fields[f];
      const std::size_t eq = field.find('=');
      if (eq == std::string::npos || eq == 0)
        return detail::err("BadFieldRefused", field);
      const std::string key = field.substr(0, eq);
      const std::string value = field.substr(eq + 1);
      if (key == "kind") {
        if (seen_kind)
          return detail::err("DuplicateFieldRefused", key);
        seen_kind = true;
        if (!parse_kind118(value, &entry.kind))
          return detail::err("UnknownKindRefused", value);
      } else if (key == "pinned" || key == "missing") {
        bool& seen = key == "pinned" ? seen_pinned : seen_missing;
        if (seen)
          return detail::err("DuplicateFieldRefused", key);
        seen = true;
        if (value != "0" && value != "1")
          return detail::err("BadFlagRefused", field);
        if (key == "pinned") entry.pinned = value == "1";
        else entry.missing = value == "1";
      } else if (key == "ts") {
        if (seen_ts)
          return detail::err("DuplicateFieldRefused", key);
        seen_ts = true;
        std::uint64_t ts = 0;
        if (!detail::parse_u64(value, &ts) ||
            ts > static_cast<std::uint64_t>(INT64_MAX))
          return detail::err("BadTimestampRefused", field);
        entry.last_opened_unix = static_cast<std::int64_t>(ts);
      } else if (key == "path") {
        if (seen_path)
          return detail::err("DuplicateFieldRefused", key);
        seen_path = true;
        std::string unescaped;
        const std::string error =
            detail::unescape_path118(value, &unescaped);
        if (!error.empty()) return error;
        std::string normalized;
        const std::string norm_error =
            normalize_path118(unescaped, &normalized);
        if (!norm_error.empty()) return norm_error;
        if (normalized != unescaped)
          return detail::err("PathNotNormalizedRefused",
                             unescaped);
        entry.path = normalized;
      } else {
        return detail::err("UnknownFieldRefused", key);
      }
    }
    if (!seen_kind || !seen_pinned || !seen_missing || !seen_ts ||
        !seen_path) {
      return detail::err("MissingFieldRefused", line);
    }
    next.entries.push_back(std::move(entry));
  }
  sort_recent118(&next);
  const std::string error = validate_recent118(next);
  if (!error.empty()) return error;
  *out = std::move(next);
  return "";
}

// ---- Project browser ------------------------------
struct ProjectFile118 {
  std::string rel_path;  // normalized, root-relative
  EntryKind118 kind = EntryKind118::Other;
  std::uint64_t size_bytes = 0;
  bool operator==(const ProjectFile118& other) const {
    return rel_path == other.rel_path && kind == other.kind &&
           size_bytes == other.size_bytes;
  }
};

struct ProjectBrowser118 {
  std::string error;
  std::string root_label;  // display form, desensitized
  bool marker_found = false;  // project.wfproj at root
  std::size_t scene_count = 0;
  std::size_t script_count = 0;
  std::size_t asset_count = 0;
  std::size_t other_count = 0;
  std::size_t skipped_symlinks = 0;  // scan only
  std::vector<ProjectFile118> files;  // deterministic sort
  bool ok() const { return error.empty(); }
  std::size_t total() const { return files.size(); }
};

inline int kind_group118(EntryKind118 kind) {
  switch (kind) {
    case EntryKind118::Project: return 0;
    case EntryKind118::Scene: return 1;
    case EntryKind118::Script: return 2;
    case EntryKind118::Asset: return 3;
    case EntryKind118::Other: return 4;
  }
  return 4;
}

// Classify a root-relative listing. Relative paths
// must stay inside the root: absolute paths and
// ".." escapes refuse by name, duplicates refuse,
// and the result sort (kind group, then path) is
// independent of the input order. The marker probe
// is exact: only a root-level project.wfproj counts,
// a nested one is just a project-kind file.
inline ProjectBrowser118 browse_project118(
    const std::string& root_label,
    const std::vector<ProjectFile118>& listing) {
  ProjectBrowser118 out;
  out.root_label = display_path118(root_label);
  if (listing.size() > kMaxScanEntries) {
    out.error = detail::err(
        "ScanCapExceededRefused",
        "entries=" + std::to_string(listing.size()));
    return out;
  }
  for (const ProjectFile118& file : listing) {
    std::string normalized;
    const std::string error =
        normalize_path118(file.rel_path, &normalized);
    if (!error.empty()) {
      out.error = error;
      out.files.clear();
      return out;
    }
    const bool absolute =
        (!normalized.empty() && normalized[0] == '/') ||
        normalized.compare(0, 2, "~/") == 0 ||
        (normalized.size() >= 3 && normalized[1] == ':' &&
         normalized[2] == '/');
    const bool escapes =
        normalized == ".." ||
        normalized.compare(0, 3, "../") == 0;
    if (absolute || escapes) {
      out.error =
          detail::err("RelPathEscapesRootRefused", file.rel_path);
      out.files.clear();
      return out;
    }
    ProjectFile118 entry;
    entry.rel_path = normalized;
    entry.kind = classify_path118(normalized);
    entry.size_bytes = file.size_bytes;
    out.files.push_back(std::move(entry));
  }
  std::sort(out.files.begin(), out.files.end(),
            [](const ProjectFile118& a,
               const ProjectFile118& b) {
              const int group_a = kind_group118(a.kind);
              const int group_b = kind_group118(b.kind);
              if (group_a != group_b) return group_a < group_b;
              return a.rel_path < b.rel_path;
            });
  for (std::size_t i = 0; i < out.files.size(); ++i) {
    const ProjectFile118& file = out.files[i];
    if (i != 0 && out.files[i - 1].rel_path == file.rel_path) {
      out.error =
          detail::err("DuplicateRelPathRefused", file.rel_path);
      out.files.clear();
      return out;
    }
    if (file.rel_path == kProjectMarkerFile)
      out.marker_found = true;
    switch (file.kind) {
      case EntryKind118::Scene: ++out.scene_count; break;
      case EntryKind118::Script: ++out.script_count; break;
      case EntryKind118::Asset: ++out.asset_count; break;
      case EntryKind118::Project:
      case EntryKind118::Other: ++out.other_count; break;
    }
  }
  return out;
}

// Real directory scan (EditorApp's open project).
// Recursive, directory symlinks are skipped and
// counted (never followed), files past the cap
// refuse by name instead of truncating silently.
// root_label is what the panel prints; pass a
// desensitized label when the root is private.
inline ProjectBrowser118 scan_project_dir118(
    const std::string& root_path,
    const std::string& root_label) {
  namespace fs = std::filesystem;
  ProjectBrowser118 out;
  out.root_label = display_path118(root_label);
  std::error_code ec;
  const fs::path root(root_path);
  if (!fs::is_directory(root, ec)) {
    out.error = detail::err("ProjectRootNotDirectoryRefused",
                            display_path118(root_path));
    return out;
  }
  std::vector<ProjectFile118> listing;
  fs::recursive_directory_iterator it(
      root, fs::directory_options::skip_permission_denied, ec);
  if (ec) {
    out.error = detail::err("ScanOpenRefused", ec.message());
    return out;
  }
  const fs::recursive_directory_iterator end;
  std::size_t skipped = 0;
  for (; it != end; it.increment(ec)) {
    if (ec) {
      out.error = detail::err("ScanWalkRefused", ec.message());
      return out;
    }
    std::error_code entry_ec;
    if (it->is_symlink(entry_ec) &&
        it->is_directory(entry_ec)) {
      ++skipped;
      it.disable_recursion_pending();
      continue;
    }
    if (!it->is_regular_file(entry_ec)) continue;
    if (listing.size() >= kMaxScanEntries) {
      out.error = detail::err(
          "ScanCapExceededRefused",
          "cap=" + std::to_string(kMaxScanEntries));
      return out;
    }
    const fs::path rel = fs::relative(it->path(), root, entry_ec);
    if (entry_ec) {
      out.error =
          detail::err("ScanRelPathRefused", entry_ec.message());
      return out;
    }
    ProjectFile118 file;
    file.rel_path = rel.generic_string();
    const std::uintmax_t size = it->file_size(entry_ec);
    file.size_bytes =
        entry_ec ? 0 : static_cast<std::uint64_t>(size);
    listing.push_back(std::move(file));
  }
  ProjectBrowser118 browsed =
      browse_project118(root_label, listing);
  browsed.skipped_symlinks = skipped;
  return browsed;
}

// ---- App registry (68 panels) ---------------------
inline registry73::PanelEntry recent_panel_entry118() {
  registry73::PanelEntry entry;
  entry.panel_id = kRecentPanelId;
  entry.title = kRecentPanelTitle;
  entry.category = registry73::PanelCategory::Content;
  entry.introduced_cut = 118;
  entry.header_file = "editor_recent118.h";
  entry.keywords =
      "recent files projects browser open pinned missing";
  return entry;
}

// The registry EditorApp runs: the 67-panel app
// registry of the 117th cut plus the recent files
// / project browser panel, registered through the
// transactional register_panel.
inline registry73::PanelRegistry app_registry118() {
  registry73::PanelRegistry registry =
      undohistory117::app_registry117();
  const std::string error = registry73::register_panel(
      &registry, recent_panel_entry118());
  if (!error.empty()) {
    // Deterministic construction cannot refuse;
    // keep the 67-panel registry rather than a
    // half-registered one if it ever does. The
    // count assertions in the tests name this.
    return undohistory117::app_registry117();
  }
  return registry;
}

inline bool is_recent_panel118(const std::string& panel_id) {
  return panel_id == kRecentPanelId;
}

inline bool is_rendered118(const std::string& panel_id) {
  return undohistory117::is_rendered117(panel_id) ||
         is_recent_panel118(panel_id);
}

inline std::size_t stub_remaining118(
    const registry73::PanelRegistry& registry) {
  std::size_t stubs = 0;
  for (const registry73::PanelEntry& entry : registry.panels)
    if (!is_rendered118(entry.panel_id)) ++stubs;
  return stubs;
}

// ---- App i18n table (114 entries) -----------------
inline i18n106::Table app_i18n_table118() {
  i18n106::Table table = undohistory117::app_i18n_table117();
  i18n106::Entry entry;
  entry.key = "panel.recent_projects";
  entry.kind = i18n106::EntryKind::Panel;
  entry.en = kRecentPanelTitle;
  entry.zh = kRecentPanelTitleZh;
  table.entries.push_back(std::move(entry));
  return table;
}

// ---- Command palette catalog over 68 panels -------
inline cmdpalette114::Catalog114 catalog118(
    const settings110::EditorSettings110& settings) {
  return cmdpalette114::build_catalog114(
      app_registry118(), settings, app_i18n_table118());
}

inline cmdpalette114::Catalog114 default_catalog118() {
  return catalog118(settings111::default_app_settings111());
}

// ---- Localized panel copy -------------------------
struct Copy118 {
  std::string header = kRecentPanelTitle;
  std::string recent_header = "Recent";
  std::string browser_header = "Project Browser";
  std::string pinned_mark = "[pinned]";
  std::string missing_mark = "[missing]";
  std::string pin_button = "Pin";
  std::string unpin_button = "Unpin";
  std::string empty_recent = "(no recent files)";
  std::string no_project = "(no project open)";
  std::string marker_found = "project marker: found";
  std::string marker_missing = "project marker: not found";
  std::string scenes_label = "scenes";
  std::string scripts_label = "scripts";
  std::string assets_label = "assets";
  std::string other_label = "other";
  std::string footer =
      "panels=68 registered=true mounted=true "
      "persisted=false real_window=NOT_VERIFIED";
};

inline Copy118 copy118(i18n106::Language language) {
  Copy118 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.header = kRecentPanelTitleZh;
  copy.recent_header = "最近文件";
  copy.browser_header = "项目浏览器";
  copy.pinned_mark = "[置顶]";
  copy.missing_mark = "[已失效]";
  copy.pin_button = "置顶";
  copy.unpin_button = "取消置顶";
  copy.empty_recent = "(暂无最近文件)";
  copy.no_project = "(未打开项目)";
  copy.marker_found = "项目标记: 已找到";
  copy.marker_missing = "项目标记: 未找到";
  copy.scenes_label = "场景";
  copy.scripts_label = "脚本";
  copy.assets_label = "资产";
  copy.other_label = "其他";
  return copy;
}

// Every zh string this layer draws, for the atlas
// coverage check in the tests.
inline std::vector<std::string> drawn_zh_copy118() {
  const Copy118 copy = copy118(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(kRecentPanelTitleZh);
  out.push_back(copy.header);
  out.push_back(copy.recent_header);
  out.push_back(copy.browser_header);
  out.push_back(copy.pinned_mark);
  out.push_back(copy.missing_mark);
  out.push_back(copy.pin_button);
  out.push_back(copy.unpin_button);
  out.push_back(copy.empty_recent);
  out.push_back(copy.no_project);
  out.push_back(copy.marker_found);
  out.push_back(copy.marker_missing);
  out.push_back(copy.scenes_label);
  out.push_back(copy.scripts_label);
  out.push_back(copy.assets_label);
  out.push_back(copy.other_label);
  return out;
}

inline std::string describe118(
    const RecentList118& list,
    const ProjectBrowser118& browser,
    const registry73::PanelRegistry& registry =
        app_registry118()) {
  return "Recent118 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" +
         std::to_string(registry.panels.size() -
                        stub_remaining118(registry)) +
         " stubs=" +
         std::to_string(stub_remaining118(registry)) +
         " recent=" + std::to_string(list.entries.size()) +
         " pinned=" + std::to_string(pinned_count118(list)) +
         " missing=" + std::to_string(missing_count118(list)) +
         " browser_files=" + std::to_string(browser.total()) +
         " scenes=" + std::to_string(browser.scene_count) +
         " scripts=" + std::to_string(browser.script_count) +
         " assets=" + std::to_string(browser.asset_count) +
         " marker=" +
         (browser.marker_found ? "found" : "not_found") +
         " registered=true mounted=true persisted=false"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Panel body -----------------------------------
struct RowRect118 {
  std::string path;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
};

struct Probe118 {
  int recent_rows = 0;
  int pinned_rows = 0;
  int missing_rows = 0;
  int browser_rows = 0;
  int pin_toggles = 0;
  bool clicked = false;
  std::string clicked_path;  // stored path, not display
  EntryKind118 clicked_kind = EntryKind118::Other;
  bool clicked_missing = false;
  std::vector<RowRect118> row_rects;
};

// Recent rows (click = open request, pin button =
// toggle) over the project browser listing. The
// caller owns what a click does (EditorApp reopens
// project rows); this body only reports it through
// the probe and applies pin toggles to the list.
inline std::string render_recent_body118(
    RecentList118* list, const ProjectBrowser118& browser,
    const Copy118& copy, Probe118* probe) {
  Probe118 local;
  Probe118& out = probe != nullptr ? *probe : local;
  out = Probe118();
  if (list == nullptr)
    return detail::err("NullTarget", "render_recent_body118");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_recent_body118");
  const std::string valid = validate_recent118(*list);
  if (!valid.empty()) return valid;
  if (!browser.ok()) return browser.error;

  ImGui::Text("%s (%zu)", copy.recent_header.c_str(),
              list->entries.size());
  if (list->entries.empty())
    ImGui::TextDisabled("%s", copy.empty_recent.c_str());
  // Snapshot: a pin toggle re-sorts the list, and
  // iterating the live vector across that mutation
  // would draw rows twice or skip them.
  const std::vector<RecentEntry118> rows = list->entries;
  for (const RecentEntry118& entry : rows) {
    ImGui::PushID(entry.path.c_str());
    std::string label = display_path118(entry.path);
    label += "  [";
    label += kind_name118(entry.kind);
    label += "]";
    if (entry.pinned) label += " " + copy.pinned_mark;
    if (entry.missing) label += " " + copy.missing_mark;
    const std::string button_label =
        entry.pinned ? copy.unpin_button : copy.pin_button;
    const float button_width =
        ImGui::CalcTextSize(button_label.c_str()).x +
        ImGui::GetStyle().FramePadding.x * 2.0f +
        ImGui::GetStyle().ItemSpacing.x;
    const float row_width = std::max(
        40.0f, ImGui::GetContentRegionAvail().x - button_width);
    const bool selected = ImGui::Selectable(
        label.c_str(), false, 0, ImVec2(row_width, 0.0f));
    const ImVec2 rect_min = ImGui::GetItemRectMin();
    const ImVec2 rect_max = ImGui::GetItemRectMax();
    RowRect118 rect;
    rect.path = entry.path;
    rect.x0 = rect_min.x;
    rect.y0 = rect_min.y;
    rect.x1 = rect_max.x;
    rect.y1 = rect_max.y;
    out.row_rects.push_back(rect);
    ++out.recent_rows;
    if (entry.pinned) ++out.pinned_rows;
    if (entry.missing) ++out.missing_rows;
    if (selected) {
      out.clicked = true;
      out.clicked_path = entry.path;
      out.clicked_kind = entry.kind;
      out.clicked_missing = entry.missing;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton(button_label.c_str())) {
      const std::string error =
          set_pinned118(list, entry.path, !entry.pinned);
      if (!error.empty()) {
        ImGui::PopID();
        return error;
      }
      ++out.pin_toggles;
    }
    ImGui::PopID();
  }

  ImGui::Separator();
  ImGui::Text("%s", copy.browser_header.c_str());
  if (browser.root_label.empty()) {
    ImGui::TextDisabled("%s", copy.no_project.c_str());
  } else {
    ImGui::Text("%s", browser.root_label.c_str());
    ImGui::Text("%s",
                browser.marker_found ? copy.marker_found.c_str()
                                     : copy.marker_missing.c_str());
    ImGui::Text("%s=%zu %s=%zu %s=%zu %s=%zu",
                copy.scenes_label.c_str(), browser.scene_count,
                copy.scripts_label.c_str(), browser.script_count,
                copy.assets_label.c_str(), browser.asset_count,
                copy.other_label.c_str(), browser.other_count);
    for (const ProjectFile118& file : browser.files) {
      ImGui::Text("  [%s] %s", kind_name118(file.kind),
                  file.rel_path.c_str());
      ++out.browser_rows;
    }
  }
  ImGui::Separator();
  ImGui::TextDisabled("%s", copy.footer.c_str());
  return "";
}

// The window EditorApp submits when the panel is
// visible: localized title over the stable
// ###recent_projects id (dock seed matches the id).
inline std::string render_recent_window118(
    RecentList118* list, const ProjectBrowser118& browser,
    const std::string& localized_title,
    i18n106::Language language, bool* open, Probe118* probe) {
  if (list == nullptr)
    return detail::err("NullTarget", "render_recent_window118");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_recent_window118");
  const std::string title =
      (localized_title.empty()
           ? std::string(kRecentPanelTitle)
           : localized_title) +
      "###recent_projects";
  std::string error;
  if (ImGui::Begin(title.c_str(), open,
                   ImGuiWindowFlags_NoCollapse)) {
    error = render_recent_body118(list, browser,
                                  copy118(language), probe);
  } else if (probe != nullptr) {
    *probe = Probe118();
  }
  ImGui::End();
  return error;
}

// ---- Whole-window evidence frame ------------------
inline constexpr const char* kEvidencePanelIds118[] = {
    "outliner_drag", "details_extract", "viewport_panel",
    "content_thumb", "script_vm",       "settings",
    "undo_history",  "recent_projects"};
inline constexpr const char* kEvidenceMenuKeys118[] = {
    "menu.file", "menu.edit", "menu.view"};

struct WholeWindowProbe118 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  Probe118 recent;
  bool ok() const { return error.empty(); }
};

// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). Real window / real
// click / GPU NOT_VERIFIED.
inline std::string render_whole_window118(
    RecentList118* list, const ProjectBrowser118& browser,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    WholeWindowProbe118* probe,
    const registry73::PanelRegistry& registry =
        app_registry118()) {
  WholeWindowProbe118 local;
  WholeWindowProbe118& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe118();
  if (list == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window118");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window118");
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
      window75::build_view_menu(registry, settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry, settings.visibility);
  if (!seed.ok()) {
    out.error = seed.error;
    return out.error;
  }
  out.dock_seed_entries = seed.entries.size();

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : kEvidenceMenuKeys118) {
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
  const float body_height = display.y - menu_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels118", nullptr, panel_flags)) {
    for (const char* id : kEvidencePanelIds118) {
      const std::string title = copy.panel_title(id);
      const bool is_recent = is_recent_panel118(id);
      ImGui::Text("%s%s", is_recent ? "> " : "  ",
                  title.c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                stub_remaining118(registry));
    ImGui::TextWrapped(
        "%s", describe118(*list, browser, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  bool open = true;
  const std::string error = render_recent_window118(
      list, browser, copy.panel_title(kRecentPanelId),
      settings.language.current, &open, &out.recent);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::recent118
