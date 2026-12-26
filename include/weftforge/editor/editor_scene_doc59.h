#pragma once

// Shuttleforge editor step 9 (fifty-ninth cut,
// 2026-12-26): level / scene document save-load, data
// layer. A document carries an explicit schema version;
// saving serializes the current version to a deterministic
// text form and loading parses it back, migrating older
// versions forward one step at a time (v1 -> v2 -> v3)
// with each step named in the result. Reference integrity
// is checked on both directions: dangling parent, entity
// and asset references, parent cycles and duplicate ids
// are refused by name, never silently dropped or
// replaced. This is the editor-panel document model; it
// does not replace the ADR-0009 document_io persistence,
// and real-window save dialogs / file IO / GPU scene
// upload NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::scenedoc59 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kFileIoVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr std::uint32_t kCurrentVersion = 3;
inline constexpr std::uint32_t kMinSupportedVersion = 1;
inline constexpr std::size_t kMaxEntities = 65536;
inline constexpr std::size_t kMaxAssets = 16384;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxNameLength = 256;
inline constexpr std::size_t kMaxPathLength = 512;
inline constexpr std::size_t kMaxRefsPerEntity = 256;

struct AssetEntry {
  std::string id;
  std::string kind = "other";  // mesh/texture/material/other
  std::string path;            // project-relative, forward slashes
  bool operator==(const AssetEntry& o) const {
    return id == o.id && kind == o.kind && path == o.path;
  }
};

struct EntityEntry {
  std::string id;
  std::string name;
  std::string parent_id;  // empty = scene root
  std::string layer = "default";        // added in v3
  bool visible = true;                  // added in v2
  double position[3] = {0.0, 0.0, 0.0};
  std::vector<std::string> asset_refs;   // ids into assets
  std::vector<std::string> entity_refs;  // ids into entities, v3
  bool operator==(const EntityEntry& o) const {
    return id == o.id && name == o.name &&
           parent_id == o.parent_id && layer == o.layer &&
           visible == o.visible &&
           position[0] == o.position[0] &&
           position[1] == o.position[1] &&
           position[2] == o.position[2] &&
           asset_refs == o.asset_refs &&
           entity_refs == o.entity_refs;
  }
};

struct SceneDocument {
  std::uint32_t version = kCurrentVersion;
  std::string name;
  std::vector<AssetEntry> assets;
  std::vector<EntityEntry> entities;
  bool operator==(const SceneDocument& o) const {
    return version == o.version && name == o.name &&
           assets == o.assets && entities == o.entities;
  }
  const EntityEntry* find_entity(const std::string& id) const {
    for (const EntityEntry& e : entities)
      if (e.id == id) return &e;
    return nullptr;
  }
  const AssetEntry* find_asset(const std::string& id) const {
    for (const AssetEntry& a : assets)
      if (a.id == id) return &a;
    return nullptr;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id != "-" && id.find("..") == std::string::npos;
}
inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n") == std::string::npos;
}
inline bool valid_kind(const std::string& kind) {
  return kind == "mesh" || kind == "texture" ||
         kind == "material" || kind == "audio" ||
         kind == "other";
}
// Percent-encode everything outside a small safe set so
// names/paths with spaces, '=' or ',' survive one line.
inline std::string escape(const std::string& s) {
  static const char* kHex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : s) {
    const bool safe = (c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' ||
                      c == '-' || c == '.' || c == '/';
    if (safe) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += kHex[c >> 4];
      out += kHex[c & 0xf];
    }
  }
  return out;
}
inline bool unescape(const std::string& s, std::string* out) {
  auto hex_val = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  };
  std::string result;
  for (std::size_t i = 0; i < s.size(); ++i) {
    if (s[i] != '%') {
      result += s[i];
      continue;
    }
    if (i + 2 >= s.size()) return false;
    const int hi = hex_val(s[i + 1]);
    const int lo = hex_val(s[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = std::move(result);
  return true;
}
inline std::string format_double(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.17g", v);
  return buf;
}
inline bool parse_double(const std::string& s, double* out) {
  if (s.empty()) return false;
  char* end = nullptr;
  const double v = std::strtod(s.c_str(), &end);
  if (end == s.c_str() || *end != '\0') return false;
  if (!std::isfinite(v)) return false;
  *out = v;
  return true;
}
inline std::vector<std::string> split(const std::string& s,
                                      char sep) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t at = s.find(sep, start);
    if (at == std::string::npos) {
      parts.push_back(s.substr(start));
      break;
    }
    parts.push_back(s.substr(start, at - start));
    start = at + 1;
  }
  return parts;
}
inline std::string join_refs(
    const std::vector<std::string>& refs) {
  if (refs.empty()) return "-";
  std::string out;
  for (std::size_t i = 0; i < refs.size(); ++i) {
    if (i) out += ",";
    out += refs[i];
  }
  return out;
}
}  // namespace detail

// Full document validation: version, fields, duplicate
// ids and every reference (parent / entity / asset),
// including parent cycles. Returns "" or the first named
// refusal. Field checks run before reference checks so a
// malformed id is never reported as a dangling reference.
inline std::string validate_document(const SceneDocument& doc) {
  if (doc.version < kMinSupportedVersion ||
      doc.version > kCurrentVersion)
    return "SceneDocVersionUnsupported:version=" +
           std::to_string(doc.version) + ":supported=" +
           std::to_string(kMinSupportedVersion) + ".." +
           std::to_string(kCurrentVersion);
  if (detail::blank(doc.name) ||
      doc.name.size() > kMaxNameLength)
    return "SceneDocNameInvalid";
  if (doc.entities.size() > kMaxEntities)
    return "SceneDocEntityCountInvalid:count=" +
           std::to_string(doc.entities.size());
  if (doc.assets.size() > kMaxAssets)
    return "SceneDocAssetCountInvalid:count=" +
           std::to_string(doc.assets.size());
  for (std::size_t i = 0; i < doc.assets.size(); ++i) {
    const AssetEntry& a = doc.assets[i];
    if (!detail::valid_id(a.id))
      return "SceneDocAssetIdInvalid:id=" + a.id;
    if (!detail::valid_kind(a.kind))
      return "SceneDocAssetKindInvalid:id=" + a.id +
             ":kind=" + a.kind;
    if (a.path.empty() || a.path.size() > kMaxPathLength ||
        a.path.front() == '/' || a.path.front() == '\\' ||
        a.path.find("..") != std::string::npos ||
        a.path.find('\\') != std::string::npos ||
        a.path.find(':') != std::string::npos)
      return "SceneDocAssetPathInvalid:id=" + a.id +
             ":path=" + a.path;
    for (std::size_t j = i + 1; j < doc.assets.size(); ++j)
      if (doc.assets[j].id == a.id)
        return "SceneDocAssetIdDuplicate:id=" + a.id;
  }
  for (std::size_t i = 0; i < doc.entities.size(); ++i) {
    const EntityEntry& e = doc.entities[i];
    if (!detail::valid_id(e.id))
      return "SceneDocEntityIdInvalid:id=" + e.id;
    if (detail::blank(e.name) ||
        e.name.size() > kMaxNameLength)
      return "SceneDocEntityNameInvalid:id=" + e.id;
    if (!detail::valid_id(e.layer))
      return "SceneDocEntityLayerInvalid:id=" + e.id +
             ":layer=" + e.layer;
    for (double v : e.position)
      if (!std::isfinite(v))
        return "SceneDocEntityPositionNotFinite:id=" + e.id;
    if (e.asset_refs.size() > kMaxRefsPerEntity ||
        e.entity_refs.size() > kMaxRefsPerEntity)
      return "SceneDocEntityRefCountInvalid:id=" + e.id;
    for (std::size_t j = i + 1; j < doc.entities.size(); ++j)
      if (doc.entities[j].id == e.id)
        return "SceneDocEntityIdDuplicate:id=" + e.id;
  }
  // Reference integrity.
  for (const EntityEntry& e : doc.entities) {
    if (!e.parent_id.empty()) {
      if (e.parent_id == e.id)
        return "SceneDocParentSelf:id=" + e.id;
      if (doc.find_entity(e.parent_id) == nullptr)
        return "SceneDocParentDangling:id=" + e.id +
               ":parent=" + e.parent_id;
    }
    for (std::size_t i = 0; i < e.asset_refs.size(); ++i) {
      if (doc.find_asset(e.asset_refs[i]) == nullptr)
        return "SceneDocAssetRefDangling:id=" + e.id +
               ":asset=" + e.asset_refs[i];
      for (std::size_t j = i + 1; j < e.asset_refs.size(); ++j)
        if (e.asset_refs[j] == e.asset_refs[i])
          return "SceneDocAssetRefDuplicate:id=" + e.id +
                 ":asset=" + e.asset_refs[i];
    }
    for (std::size_t i = 0; i < e.entity_refs.size(); ++i) {
      if (e.entity_refs[i] == e.id)
        return "SceneDocEntityRefSelf:id=" + e.id;
      if (doc.find_entity(e.entity_refs[i]) == nullptr)
        return "SceneDocEntityRefDangling:id=" + e.id +
               ":ref=" + e.entity_refs[i];
      for (std::size_t j = i + 1; j < e.entity_refs.size();
           ++j)
        if (e.entity_refs[j] == e.entity_refs[i])
          return "SceneDocEntityRefDuplicate:id=" + e.id +
                 ":ref=" + e.entity_refs[i];
    }
  }
  // Parent cycle: walk each chain to the root; the walk is
  // bounded by the entity count, so a repeat is a cycle.
  for (const EntityEntry& e : doc.entities) {
    std::vector<std::string> chain;
    std::string cur = e.id;
    while (!cur.empty()) {
      if (std::find(chain.begin(), chain.end(), cur) !=
          chain.end()) {
        std::string path;
        for (const std::string& step : chain) {
          if (!path.empty()) path += "->";
          path += step;
        }
        return "SceneDocParentCycle:cycle=" + path + "->" +
               cur;
      }
      chain.push_back(cur);
      cur = doc.find_entity(cur)->parent_id;
    }
  }
  return "";
}

// ---- migration chain -------------------------------------
// One function per version step; each only fills the
// fields that version introduced, with the documented
// defaults, and stamps the new version. Loading composes
// them, so a v1 file passes through v2 exactly as a real
// v2 file would.

inline void migrate_v1_to_v2(SceneDocument* doc) {
  // v2 added asset kinds and entity visibility.
  for (AssetEntry& a : doc->assets)
    if (a.kind.empty()) a.kind = "other";
  for (EntityEntry& e : doc->entities) e.visible = true;
  doc->version = 2;
}

inline void migrate_v2_to_v3(SceneDocument* doc) {
  // v3 added entity layers and entity references.
  for (EntityEntry& e : doc->entities) {
    if (e.layer.empty()) e.layer = "default";
    e.entity_refs.clear();
  }
  doc->version = 3;
}

// Migrate `doc` up to the current version, appending each
// applied step ("1->2", "2->3") to `steps` when given.
// Refuses versions outside the supported range by name
// and leaves the document untouched then.
inline std::string migrate_to_current(
    SceneDocument* doc, std::vector<std::string>* steps) {
  if (doc->version < kMinSupportedVersion ||
      doc->version > kCurrentVersion)
    return "SceneDocVersionUnsupported:version=" +
           std::to_string(doc->version) + ":supported=" +
           std::to_string(kMinSupportedVersion) + ".." +
           std::to_string(kCurrentVersion);
  while (doc->version < kCurrentVersion) {
    const std::uint32_t from = doc->version;
    if (from == 1) migrate_v1_to_v2(doc);
    if (from == 2) migrate_v2_to_v3(doc);
    if (steps)
      steps->push_back(std::to_string(from) + "->" +
                       std::to_string(doc->version));
  }
  return "";
}

// ---- save / load (text form) -----------------------------

struct SaveResult {
  std::string error;
  std::string text;
  bool ok() const { return error.empty(); }
};

struct LoadResult {
  std::string error;
  SceneDocument document;
  std::uint32_t from_version = 0;
  std::vector<std::string> migrations;
  bool ok() const { return error.empty(); }
};

// Serialize a current-version document. Older documents
// must be migrated first (named refusal, no silent
// upgrade on save); invalid documents are refused by the
// same names validate_document uses.
inline SaveResult save_to_text(const SceneDocument& doc) {
  SaveResult out;
  if (doc.version != kCurrentVersion) {
    out.error = "SceneDocSaveVersionNotCurrent:version=" +
                std::to_string(doc.version) + ":current=" +
                std::to_string(kCurrentVersion);
    return out;
  }
  out.error = validate_document(doc);
  if (!out.error.empty()) return out;
  std::string text = "shuttleforge-scene-doc\n";
  text += "version=" + std::to_string(doc.version) + "\n";
  text += "name=" + detail::escape(doc.name) + "\n";
  for (const AssetEntry& a : doc.assets)
    text += "asset " + a.id + " kind=" + a.kind +
            " path=" + detail::escape(a.path) + "\n";
  for (const EntityEntry& e : doc.entities) {
    text += "entity " + e.id + " parent=" +
            (e.parent_id.empty() ? "-" : e.parent_id) +
            " layer=" + e.layer +
            " visible=" + (e.visible ? "1" : "0") + " pos=" +
            detail::format_double(e.position[0]) + "," +
            detail::format_double(e.position[1]) + "," +
            detail::format_double(e.position[2]) +
            " assets=" + detail::join_refs(e.asset_refs) +
            " refs=" + detail::join_refs(e.entity_refs) +
            " name=" + detail::escape(e.name) + "\n";
  }
  text += "end\n";
  out.text = std::move(text);
  return out;
}

namespace detail {
// Parse "key=value" tokens after the record id. Unknown or
// duplicate keys and bare tokens are refused by the
// caller with the line number attached.
inline bool parse_fields(
    const std::vector<std::string>& tokens,
    std::vector<std::pair<std::string, std::string>>* fields) {
  for (const std::string& token : tokens) {
    const std::size_t eq = token.find('=');
    if (eq == std::string::npos || eq == 0) return false;
    const std::string key = token.substr(0, eq);
    for (const auto& f : *fields)
      if (f.first == key) return false;
    fields->push_back({key, token.substr(eq + 1)});
  }
  return true;
}
inline const std::string* field_value(
    const std::vector<std::pair<std::string, std::string>>&
        fields,
    const char* key) {
  for (const auto& f : fields)
    if (f.first == key) return &f.second;
  return nullptr;
}
inline bool parse_refs(const std::string& value,
                       std::vector<std::string>* out) {
  out->clear();
  if (value == "-") return true;
  if (value.empty()) return false;
  for (const std::string& ref : split(value, ',')) {
    if (ref.empty()) return false;
    out->push_back(ref);
  }
  return true;
}
}  // namespace detail

// Parse any supported version, migrate to current, then
// validate reference integrity on the migrated document.
// On refusal `document` is default and the error names
// the line or the dangling reference.
inline LoadResult load_from_text(const std::string& text) {
  LoadResult out;
  auto fail = [&out](const std::string& error) {
    out.error = error;
    out.document = SceneDocument{};
    out.migrations.clear();
    return out;
  };
  std::vector<std::string> lines = detail::split(text, '\n');
  // A single trailing newline is part of the format.
  if (!lines.empty() && lines.back().empty()) lines.pop_back();
  if (lines.empty() || lines[0] != "shuttleforge-scene-doc")
    return fail("SceneDocHeaderInvalid");
  if (lines.back() != "end")
    return fail("SceneDocTruncated:missing=end");
  if (lines.size() < 4)
    return fail("SceneDocTruncated:lines=" +
                std::to_string(lines.size()));
  if (lines[1].rfind("version=", 0) != 0)
    return fail("SceneDocVersionMissing:line=2");
  const std::string version_text = lines[1].substr(8);
  std::uint64_t version = 0;
  bool version_ok = !version_text.empty();
  for (char c : version_text) {
    if (c < '0' || c > '9') version_ok = false;
    version = version * 10 +
              static_cast<std::uint64_t>(c - '0');
    if (version > 1000000) version_ok = false;
  }
  if (!version_ok)
    return fail("SceneDocVersionInvalid:version=" +
                version_text);
  if (version < kMinSupportedVersion ||
      version > kCurrentVersion)
    return fail("SceneDocVersionUnsupported:version=" +
                std::to_string(version) + ":supported=" +
                std::to_string(kMinSupportedVersion) + ".." +
                std::to_string(kCurrentVersion));
  out.from_version = static_cast<std::uint32_t>(version);
  SceneDocument doc;
  doc.version = out.from_version;
  if (lines[2].rfind("name=", 0) != 0 ||
      !detail::unescape(lines[2].substr(5), &doc.name))
    return fail("SceneDocNameInvalid:line=3");
  for (std::size_t li = 3; li + 1 < lines.size(); ++li) {
    const std::string& line = lines[li];
    const std::string where =
        ":line=" + std::to_string(li + 1);
    const std::vector<std::string> tokens =
        detail::split(line, ' ');
    if (tokens.size() < 2)
      return fail("SceneDocParseInvalid" + where);
    std::vector<std::pair<std::string, std::string>> fields;
    if (!detail::parse_fields(
            std::vector<std::string>(tokens.begin() + 2,
                                     tokens.end()),
            &fields))
      return fail("SceneDocParseInvalid" + where);
    auto require_only = [&fields](std::vector<const char*> keys) {
      if (fields.size() != keys.size()) return false;
      for (const char* key : keys)
        if (detail::field_value(fields, key) == nullptr)
          return false;
      return true;
    };
    if (tokens[0] == "asset") {
      AssetEntry asset;
      asset.id = tokens[1];
      if (version == 1) {
        // v1 asset: path only, kind arrives via migration.
        if (!require_only({"path"}) ||
            !detail::unescape(
                *detail::field_value(fields, "path"),
                &asset.path))
          return fail("SceneDocParseInvalid" + where);
        asset.kind.clear();
      } else {
        if (!require_only({"kind", "path"}) ||
            !detail::unescape(
                *detail::field_value(fields, "path"),
                &asset.path))
          return fail("SceneDocParseInvalid" + where);
        asset.kind = *detail::field_value(fields, "kind");
      }
      doc.assets.push_back(std::move(asset));
    } else if (tokens[0] == "entity") {
      EntityEntry entity;
      entity.id = tokens[1];
      // Fields present depend on the file version; a v1
      // file carrying v3 fields (or vice versa) is a
      // malformed file, not a migration shortcut.
      std::vector<const char*> keys = {"parent", "pos",
                                       "assets", "name"};
      if (version >= 2) keys.push_back("visible");
      if (version >= 3) {
        keys.push_back("layer");
        keys.push_back("refs");
      }
      if (!require_only(keys))
        return fail("SceneDocParseInvalid" + where);
      const std::string& parent =
          *detail::field_value(fields, "parent");
      entity.parent_id = parent == "-" ? "" : parent;
      const std::vector<std::string> pos =
          detail::split(*detail::field_value(fields, "pos"),
                        ',');
      if (pos.size() != 3 ||
          !detail::parse_double(pos[0], &entity.position[0]) ||
          !detail::parse_double(pos[1], &entity.position[1]) ||
          !detail::parse_double(pos[2], &entity.position[2]))
        return fail("SceneDocParseInvalid" + where);
      if (!detail::parse_refs(
              *detail::field_value(fields, "assets"),
              &entity.asset_refs))
        return fail("SceneDocParseInvalid" + where);
      if (!detail::unescape(
              *detail::field_value(fields, "name"),
              &entity.name))
        return fail("SceneDocParseInvalid" + where);
      if (version >= 2) {
        const std::string& visible =
            *detail::field_value(fields, "visible");
        if (visible != "0" && visible != "1")
          return fail("SceneDocParseInvalid" + where);
        entity.visible = visible == "1";
      }
      if (version >= 3) {
        entity.layer = *detail::field_value(fields, "layer");
        if (!detail::parse_refs(
                *detail::field_value(fields, "refs"),
                &entity.entity_refs))
          return fail("SceneDocParseInvalid" + where);
      } else {
        entity.layer.clear();  // filled by migration
      }
      doc.entities.push_back(std::move(entity));
    } else {
      return fail("SceneDocParseInvalid" + where +
                  ":record=" + tokens[0]);
    }
  }
  const std::string migrate_error =
      migrate_to_current(&doc, &out.migrations);
  if (!migrate_error.empty()) return fail(migrate_error);
  const std::string validate_error = validate_document(doc);
  if (!validate_error.empty()) return fail(validate_error);
  out.document = std::move(doc);
  return out;
}

inline std::string describe_document(const SceneDocument& doc) {
  return "SceneDocument version=" +
         std::to_string(doc.version) +
         " entities=" + std::to_string(doc.entities.size()) +
         " assets=" + std::to_string(doc.assets.size()) +
         " real_window=NOT_VERIFIED file_io=NOT_VERIFIED"
         " real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::scenedoc59
