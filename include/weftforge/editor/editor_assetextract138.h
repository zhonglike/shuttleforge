#pragma once

// Shuttleforge editor, 138th cut B group
// (2026-12-27): asset edge extractor -- parses
// reference fields out of text asset files and
// feeds the 137 asset reference graph
// (editor_assetrefs137.h), closing its
// kEdgeExtractionDone=false gap for text
// formats. Mounted as a section of the existing
// Content Browser panel (panels76
// draw_content_browser) under the 137 section;
// a section, not a panel -- nothing registers,
// the app registry stays at 68 panels, the i18n
// app table stays 114 entries, section copy is
// English only matching the panel, so the CJK
// merge count stays 359: ripple zero.
//
// Text formats understood (by extension, scene
// sniffed by content):
//   1. Material (.wfmat / .material): key=value
//      lines, '#' comments. Reference fields
//      base_color_map / roughness_map /
//      metallic_map / normal_map / emissive_map /
//      occlusion_map / detail_map / height_map
//      (relation uses_texture), parent
//      (parent_material) and shader
//      (uses_shader). A value of "-" is an
//      explicit none: no edge, counted. Known
//      scalar fields (name, base_color,
//      metallic, roughness, ...) are counted and
//      ignored; an unknown field is a named
//      refusal, never silently skipped. An
//      optional "shuttleforge-material" header
//      must be followed by version=1.
//   2. Prefab (.wfprefab): header
//      "shuttleforge-prefab", version=1, id=...,
//      node lines mirroring prefab59 (name,
//      parent, nested, mesh, material) plus
//      "ref <node> <field> <target>" asset
//      property lines, closed by "end".
//      Relations nested_prefab / uses_mesh /
//      uses_material / prefab_property.
//   3. Scene document text (.wfscene with the
//      scenedoc59 "shuttleforge-scene-doc"
//      header, versions 1..3): entity assets=
//      lists become scene_asset edges; asset
//      declarations alone are not references.
//      Field sets per version mirror scenedoc59
//      exactly. A declared asset whose path is
//      a graph node resolves to that node; an
//      undeclared id stands as a dangling edge.
//   4. Scene JSON (.wfscene / .json with
//      format "weftforge-scene", schema_version
//      1, the document_io form): objects[]
//      components.mesh.asset /
//      components.material.asset become
//      uses_mesh / uses_material edges. Parsed
//      by a strict in-header JSON reader
//      (duplicate keys, bad escapes, trailing
//      content and wrong types at reference
//      paths are named refusals; unknown keys
//      elsewhere are ignored, JSON being
//      extensible).
//
// Resolution: a reference value first matches a
// graph node id, then a graph node path
// (project-relative, then relative to the
// referencing file's folder, ".." allowed while
// it stays inside the project). Unresolved
// references are kept as dangling edges whose
// to_id is the normalized path (or raw id) --
// never dropped, never invented. Self
// references stand; cycle naming is the 137
// graph's job.
//
// Transactions: extract138 parses the whole
// batch first; any malformed source refuses the
// batch by name (file, line, field) and leaves
// the graph byte-identical. On success it
// replaces each source's previously extracted
// edges (same from_id, source_location under
// the source path) so re-extraction after an
// edit cannot leave stale edges, collapses
// duplicate identical edges with a count, and
// returns a receipt. EditorApp re-extracts
// manifest material/scene/prefab files when the
// asset scan is dirty, one source per batch so
// one malformed file cannot block the rest;
// failures land named in the section state.
//
// Honest gaps: binary asset formats (glTF,
// textures, audio) are not parsed -- edges out
// of them are NOT_DONE and shown as absent,
// never invented. Real window / real click /
// GPU upload NOT_VERIFIED (injected ImGui IO +
// CPU rasterisation only); EditorApp::frame
// needs an RHI device, so whole-window evidence
// mirrors the editor chrome around the real
// Content Browser panel. A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_assetrefs137.h"

namespace wf::editor::assetextract138 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
// Text-format edge extraction lands in this cut;
// binary formats remain NOT_DONE.
inline constexpr bool kTextEdgeExtractionDone = true;
inline constexpr bool kBinaryEdgeExtractionDone = false;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInContentBrowser = true;
inline constexpr std::size_t kAppPanelCount138 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxSources138 = 4096;
inline constexpr std::size_t kMaxSourceBytes138 = 1048576;
inline constexpr std::size_t kMaxRefsPerSource138 = 8192;
inline constexpr std::size_t kMaxLineBytes138 = 4096;
inline constexpr std::size_t kMaxJsonDepth138 = 64;

namespace ar = assetrefs137;

enum class SourceKind138 {
  Material,
  Prefab,
  SceneDoc,
  SceneJson,
};

inline const char* source_kind_name138(SourceKind138 kind) {
  switch (kind) {
    case SourceKind138::Material: return "material";
    case SourceKind138::Prefab: return "prefab";
    case SourceKind138::SceneDoc: return "scene_doc";
    case SourceKind138::SceneJson: return "scene_json";
  }
  return "unknown";
}

struct Source138 {
  std::string id;    // graph node id of the file
  std::string path;  // project-relative, forward slashes
  std::string text;  // whole file content
};

struct RawRef138 {
  std::string target;          // as written in the file
  std::string relation;        // graph relation token
  std::string source_location; // path:field / path:node=..
  std::size_t line = 0;        // 1-based, 0 for JSON
};

struct Parsed138 {
  SourceKind138 kind = SourceKind138::Material;
  std::vector<RawRef138> refs;
  std::size_t skipped_none = 0;   // explicit "-" values
  std::size_t scalar_fields = 0;  // material scalars
  std::size_t declared_assets = 0;  // scene-doc assets
  // Scene-doc asset declarations: id -> path.
  std::map<std::string, std::string> declared;
};

struct Receipt138 {
  std::size_t sources = 0;
  std::size_t material_sources = 0;
  std::size_t prefab_sources = 0;
  std::size_t scene_sources = 0;
  std::size_t refs_found = 0;
  std::size_t edges_added = 0;
  std::size_t stale_removed = 0;
  std::size_t duplicates_collapsed = 0;
  std::size_t unresolved = 0;  // dangling-to edges kept
  std::size_t resolved_by_id = 0;
  std::size_t resolved_by_path = 0;
  std::size_t skipped_none = 0;
  std::size_t unregistered_sources = 0;
  bool operator==(const Receipt138& other) const {
    return sources == other.sources &&
           material_sources == other.material_sources &&
           prefab_sources == other.prefab_sources &&
           scene_sources == other.scene_sources &&
           refs_found == other.refs_found &&
           edges_added == other.edges_added &&
           stale_removed == other.stale_removed &&
           duplicates_collapsed ==
               other.duplicates_collapsed &&
           unresolved == other.unresolved &&
           resolved_by_id == other.resolved_by_id &&
           resolved_by_path == other.resolved_by_path &&
           skipped_none == other.skipped_none &&
           unregistered_sources ==
               other.unregistered_sources;
  }
};

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("AssetExtract138:") + name + ":" + ctx;
}
inline std::string at(const Source138& source,
                      std::size_t line) {
  return "path=" + source.path +
         ":line=" + std::to_string(line);
}
inline bool has_control(const std::string& text) {
  for (char c : text)
    if ((static_cast<unsigned char>(c) < 0x20 &&
         c != '\n' && c != '\t' && c != '\r') ||
        static_cast<unsigned char>(c) == 0x7f)
      return true;
  return false;
}
inline std::string trim(const std::string& text) {
  const std::size_t first =
      text.find_first_not_of(" \t\r");
  if (first == std::string::npos) return "";
  const std::size_t last =
      text.find_last_not_of(" \t\r");
  return text.substr(first, last - first + 1);
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t nl = text.find('\n', start);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, nl - start));
    start = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_char(
    const std::string& text, char sep) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t at_pos = text.find(sep, start);
    if (at_pos == std::string::npos) {
      parts.push_back(text.substr(start));
      break;
    }
    parts.push_back(text.substr(start, at_pos - start));
    start = at_pos + 1;
  }
  return parts;
}
inline std::string lower_ascii(std::string text) {
  for (char& c : text)
    if (c >= 'A' && c <= 'Z')
      c = static_cast<char>(c - 'A' + 'a');
  return text;
}
inline std::string extension_of(const std::string& path) {
  const std::size_t slash = path.rfind('/');
  const std::size_t dot = path.rfind('.');
  if (dot == std::string::npos ||
      (slash != std::string::npos && dot < slash))
    return "";
  return lower_ascii(path.substr(dot));
}
inline bool is_token(const std::string& text) {
  if (text.empty()) return false;
  for (char c : text) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline bool is_name(const std::string& text) {
  if (text.empty() || text.size() > 64) return false;
  for (char c : text) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return text != "-" &&
         text.find("..") == std::string::npos;
}
// A reference value as written: an asset id token
// or a relative path. Absolute paths, backslashes,
// drive colons, spaces and control bytes refuse.
inline bool valid_ref_value(const std::string& value) {
  if (value.empty() || value.size() > 512) return false;
  if (value.front() == '/' || value.back() == '/')
    return false;
  for (char c : value) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.' || c == '/';
    if (!ok) return false;
  }
  return value.find("//") == std::string::npos;
}
inline bool valid_source_path(const std::string& path) {
  ar::Node137 probe;
  probe.id = "probe";
  probe.path = path;
  probe.kind = "other";
  return ar::validate_node137(probe).empty();
}
inline bool valid_source_id(const std::string& id) {
  ar::Node137 probe;
  probe.id = id;
  probe.path = "assets/probe";
  probe.kind = "other";
  return ar::validate_node137(probe).empty();
}
}  // namespace detail

// Kind by extension; scene files are sniffed by
// content (JSON object vs scene-doc header).
// Returns "" and sets *kind, or a named refusal.
inline std::string detect_kind138(const Source138& source,
                                  SourceKind138* kind) {
  if (kind == nullptr)
    return detail::err("NullOutput", "detect_kind");
  const std::string ext = detail::extension_of(source.path);
  if (ext == ".wfmat" || ext == ".material") {
    *kind = SourceKind138::Material;
    return "";
  }
  if (ext == ".wfprefab") {
    *kind = SourceKind138::Prefab;
    return "";
  }
  if (ext == ".wfscene" || ext == ".json") {
    const std::size_t first =
        source.text.find_first_not_of(" \t\r\n");
    if (first != std::string::npos &&
        source.text[first] == '{') {
      *kind = SourceKind138::SceneJson;
      return "";
    }
    *kind = SourceKind138::SceneDoc;
    return "";
  }
  return detail::err("UnsupportedSourceKind",
                     "path=" + source.path + ":ext=" +
                         (ext.empty() ? std::string("-")
                                      : ext));
}

inline bool extractable_path138(const std::string& path) {
  Source138 probe;
  probe.path = path;
  SourceKind138 kind = SourceKind138::Material;
  return detect_kind138(probe, &kind).empty();
}

namespace detail {
// Material reference field -> relation, "" if the
// field is not a reference field.
inline const char* material_ref_relation(
    const std::string& field) {
  if (field == "base_color_map" ||
      field == "roughness_map" ||
      field == "metallic_map" ||
      field == "normal_map" ||
      field == "emissive_map" ||
      field == "occlusion_map" ||
      field == "detail_map" || field == "height_map")
    return "uses_texture";
  if (field == "parent") return "parent_material";
  if (field == "shader") return "uses_shader";
  return "";
}
inline bool material_scalar_field(const std::string& field) {
  return field == "name" || field == "shading_model" ||
         field == "blend_mode" || field == "base_color" ||
         field == "metallic" || field == "roughness" ||
         field == "emissive" ||
         field == "emissive_intensity" ||
         field == "alpha" || field == "alpha_cutoff" ||
         field == "double_sided" ||
         field == "two_sided" || field == "uv_scale" ||
         field == "uv_offset" ||
         field == "normal_strength" ||
         field == "clearcoat" || field == "specular";
}

inline std::string parse_material(const Source138& source,
                                  Parsed138* out) {
  Parsed138 parsed;
  parsed.kind = SourceKind138::Material;
  const std::vector<std::string> lines =
      split_lines(source.text);
  std::set<std::string> seen_fields;
  bool saw_content = false;
  bool header_pending_version = false;
  for (std::size_t i = 0; i < lines.size(); ++i) {
    const std::size_t line_no = i + 1;
    if (lines[i].size() > kMaxLineBytes138)
      return err("LineTooLong", at(source, line_no));
    std::string line = trim(lines[i]);
    if (line.empty() || line[0] == '#') continue;
    if (!saw_content && line == "shuttleforge-material") {
      saw_content = true;
      header_pending_version = true;
      continue;
    }
    saw_content = true;
    const std::size_t eq = line.find('=');
    if (eq == std::string::npos || eq == 0)
      return err("MaterialLineMalformed",
                 at(source, line_no) + ":text=" + line);
    const std::string field = trim(line.substr(0, eq));
    const std::string value = trim(line.substr(eq + 1));
    if (!is_token(field))
      return err("MaterialFieldInvalid",
                 at(source, line_no) + ":field=" + field);
    if (!seen_fields.insert(field).second)
      return err("MaterialFieldDuplicate",
                 at(source, line_no) + ":field=" + field);
    if (header_pending_version) {
      header_pending_version = false;
      if (field != "version")
        return err("MaterialVersionMissing",
                   at(source, line_no) +
                       ":field=" + field);
      if (value != "1")
        return err("MaterialVersionUnsupported",
                   at(source, line_no) +
                       ":version=" + value);
      continue;
    }
    const char* relation = material_ref_relation(field);
    if (relation[0] != '\0') {
      if (value == "-") {
        ++parsed.skipped_none;
        continue;
      }
      if (!valid_ref_value(value))
        return err("MaterialRefInvalid",
                   at(source, line_no) + ":field=" + field +
                       ":value=" + value);
      RawRef138 ref;
      ref.target = value;
      ref.relation = relation;
      ref.source_location = source.path + ":" + field;
      ref.line = line_no;
      parsed.refs.push_back(ref);
      continue;
    }
    if (material_scalar_field(field)) {
      if (value.empty())
        return err("MaterialScalarEmpty",
                   at(source, line_no) + ":field=" + field);
      ++parsed.scalar_fields;
      continue;
    }
    return err("MaterialFieldUnknown",
               at(source, line_no) + ":field=" + field);
  }
  if (header_pending_version)
    return err("MaterialVersionMissing",
               "path=" + source.path);
  if (!saw_content)
    return err("SourceEmpty", "path=" + source.path);
  *out = std::move(parsed);
  return "";
}

// key=value tokens after a record word; exact field
// set required by the caller.
inline bool parse_kv_tokens(
    const std::vector<std::string>& tokens,
    std::map<std::string, std::string>* fields) {
  for (const std::string& token : tokens) {
    const std::size_t eq = token.find('=');
    if (eq == std::string::npos || eq == 0) return false;
    if (!fields->insert({token.substr(0, eq),
                         token.substr(eq + 1)})
             .second)
      return false;
  }
  return true;
}
inline bool fields_exact(
    const std::map<std::string, std::string>& fields,
    const std::vector<const char*>& keys) {
  if (fields.size() != keys.size()) return false;
  for (const char* key : keys)
    if (fields.find(key) == fields.end()) return false;
  return true;
}

inline std::string parse_prefab(const Source138& source,
                                Parsed138* out) {
  Parsed138 parsed;
  parsed.kind = SourceKind138::Prefab;
  std::vector<std::string> lines = split_lines(source.text);
  while (!lines.empty() && trim(lines.back()).empty())
    lines.pop_back();
  if (lines.size() < 4 ||
      trim(lines[0]) != "shuttleforge-prefab")
    return err("PrefabHeaderInvalid",
               "path=" + source.path);
  if (trim(lines[1]) != "version=1")
    return err("PrefabVersionUnsupported",
               at(source, 2) + ":text=" + trim(lines[1]));
  const std::string id_line = trim(lines[2]);
  if (id_line.rfind("id=", 0) != 0 ||
      !is_name(id_line.substr(3)))
    return err("PrefabIdInvalid",
               at(source, 3) + ":text=" + id_line);
  if (trim(lines.back()) != "end")
    return err("PrefabTruncated",
               "path=" + source.path + ":missing=end");
  struct NodeInfo {
    std::string parent;
    std::size_t line = 0;
  };
  std::map<std::string, NodeInfo> nodes;
  std::set<std::string> ref_slots;  // node + '\n' + field
  std::size_t roots = 0;
  for (std::size_t i = 3; i + 1 < lines.size(); ++i) {
    const std::size_t line_no = i + 1;
    if (lines[i].size() > kMaxLineBytes138)
      return err("LineTooLong", at(source, line_no));
    const std::string line = trim(lines[i]);
    if (line.empty() || line[0] == '#') continue;
    const std::vector<std::string> tokens =
        split_char(line, ' ');
    for (const std::string& token : tokens)
      if (token.empty())
        return err("PrefabLineMalformed",
                   at(source, line_no) + ":text=" + line);
    if (tokens[0] == "node") {
      if (tokens.size() != 6 || !is_name(tokens[1]))
        return err("PrefabNodeMalformed",
                   at(source, line_no) + ":text=" + line);
      std::map<std::string, std::string> fields;
      if (!parse_kv_tokens(
              std::vector<std::string>(tokens.begin() + 2,
                                       tokens.end()),
              &fields) ||
          !fields_exact(fields, {"parent", "nested",
                                 "mesh", "material"}))
        return err("PrefabNodeMalformed",
                   at(source, line_no) + ":text=" + line);
      const std::string& name = tokens[1];
      NodeInfo info;
      info.parent =
          fields["parent"] == "-" ? "" : fields["parent"];
      info.line = line_no;
      if (!info.parent.empty() && !is_name(info.parent))
        return err("PrefabParentInvalid",
                   at(source, line_no) + ":node=" + name +
                       ":parent=" + fields["parent"]);
      if (info.parent == name)
        return err("PrefabParentSelf",
                   at(source, line_no) + ":node=" + name);
      if (!nodes.insert({name, info}).second)
        return err("PrefabNodeDuplicate",
                   at(source, line_no) + ":node=" + name);
      if (info.parent.empty()) ++roots;
      const char* ref_fields[3] = {"nested", "mesh",
                                   "material"};
      const char* relations[3] = {"nested_prefab",
                                  "uses_mesh",
                                  "uses_material"};
      for (int k = 0; k < 3; ++k) {
        const std::string& value = fields[ref_fields[k]];
        ref_slots.insert(name + "\n" + ref_fields[k]);
        if (value == "-") {
          ++parsed.skipped_none;
          continue;
        }
        if (!valid_ref_value(value))
          return err("PrefabRefInvalid",
                     at(source, line_no) + ":node=" + name +
                         ":field=" + ref_fields[k] +
                         ":value=" + value);
        RawRef138 ref;
        ref.target = value;
        ref.relation = relations[k];
        ref.source_location = source.path + ":node=" +
                              name + ":" + ref_fields[k];
        ref.line = line_no;
        parsed.refs.push_back(ref);
      }
    } else if (tokens[0] == "ref") {
      if (tokens.size() != 4 || !is_name(tokens[1]) ||
          !is_token(tokens[2]))
        return err("PrefabRefLineMalformed",
                   at(source, line_no) + ":text=" + line);
      if (!ref_slots.insert(tokens[1] + "\n" + tokens[2])
               .second)
        return err("PrefabRefDuplicate",
                   at(source, line_no) +
                       ":node=" + tokens[1] +
                       ":field=" + tokens[2]);
      if (tokens[3] == "-") {
        ++parsed.skipped_none;
        continue;
      }
      if (!valid_ref_value(tokens[3]))
        return err("PrefabRefInvalid",
                   at(source, line_no) +
                       ":node=" + tokens[1] +
                       ":field=" + tokens[2] +
                       ":value=" + tokens[3]);
      RawRef138 ref;
      ref.target = tokens[3];
      ref.relation = "prefab_property";
      ref.source_location = source.path + ":node=" +
                            tokens[1] + ":" + tokens[2];
      ref.line = line_no;
      parsed.refs.push_back(ref);
    } else {
      return err("PrefabRecordUnknown",
                 at(source, line_no) +
                     ":record=" + tokens[0]);
    }
  }
  if (nodes.empty())
    return err("PrefabNodesEmpty", "path=" + source.path);
  if (roots != 1)
    return err("PrefabRootCountInvalid",
               "path=" + source.path +
                   ":roots=" + std::to_string(roots));
  for (const auto& entry : nodes) {
    if (!entry.second.parent.empty() &&
        nodes.find(entry.second.parent) == nodes.end())
      return err("PrefabParentMissing",
                 at(source, entry.second.line) +
                     ":node=" + entry.first +
                     ":parent=" + entry.second.parent);
  }
  // Parent cycle walk (structural malformation).
  for (const auto& entry : nodes) {
    std::set<std::string> chain;
    std::string current = entry.first;
    while (!current.empty()) {
      if (!chain.insert(current).second)
        return err("PrefabParentCycle",
                   "path=" + source.path +
                       ":node=" + entry.first);
      current = nodes[current].parent;
    }
  }
  // ref lines must name a declared node; checked
  // after the pass so node order stays free.
  for (const RawRef138& ref : parsed.refs) {
    if (ref.relation != "prefab_property") continue;
    const std::size_t begin =
        ref.source_location.find(":node=");
    const std::size_t colon =
        ref.source_location.find(':', begin + 6);
    const std::string node_name =
        ref.source_location.substr(
            begin + 6, colon - (begin + 6));
    if (nodes.find(node_name) == nodes.end())
      return err("PrefabRefNodeMissing",
                 at(source, ref.line) +
                     ":node=" + node_name);
  }
  *out = std::move(parsed);
  return "";
}
}  // namespace detail

namespace detail {
inline bool unescape_percent(const std::string& text,
                             std::string* out) {
  auto hex_val = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  };
  std::string result;
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') {
      result += text[i];
      continue;
    }
    if (i + 2 >= text.size()) return false;
    const int hi = hex_val(text[i + 1]);
    const int lo = hex_val(text[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = std::move(result);
  return true;
}
inline bool parse_double_strict(const std::string& text) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double value = std::strtod(text.c_str(), &end);
  return end != text.c_str() && *end == '\0' &&
         std::isfinite(value);
}
inline bool parse_ref_list(const std::string& value,
                           std::vector<std::string>* out) {
  out->clear();
  if (value == "-") return true;
  if (value.empty()) return false;
  for (const std::string& ref : split_char(value, ',')) {
    if (!is_name(ref)) return false;
    out->push_back(ref);
  }
  return true;
}

// scenedoc59 text form, versions 1..3. Field sets
// mirror editor_scene_doc59.h; reference integrity
// is NOT enforced here -- a dangling asset id is
// exactly what the graph must stand named.
inline std::string parse_scene_doc(const Source138& source,
                                   Parsed138* out) {
  Parsed138 parsed;
  parsed.kind = SourceKind138::SceneDoc;
  std::vector<std::string> lines = split_lines(source.text);
  while (!lines.empty() && trim(lines.back()).empty())
    lines.pop_back();
  if (lines.empty() ||
      trim(lines[0]) != "shuttleforge-scene-doc")
    return err("SceneDocHeaderInvalid",
               "path=" + source.path);
  if (lines.size() < 4 || trim(lines.back()) != "end")
    return err("SceneDocTruncated",
               "path=" + source.path + ":missing=end");
  const std::string version_line = trim(lines[1]);
  if (version_line.rfind("version=", 0) != 0)
    return err("SceneDocVersionMissing", at(source, 2));
  const std::string version_text = version_line.substr(8);
  std::size_t version = 0;
  bool version_ok = !version_text.empty();
  for (char c : version_text) {
    if (c < '0' || c > '9') version_ok = false;
    version = version * 10 +
              static_cast<std::size_t>(c - '0');
    if (version > 1000) version_ok = false;
  }
  if (!version_ok || version < 1 || version > 3)
    return err("SceneDocVersionUnsupported",
               at(source, 2) + ":version=" + version_text);
  const std::string name_line = trim(lines[2]);
  std::string scene_name;
  if (name_line.rfind("name=", 0) != 0 ||
      !unescape_percent(name_line.substr(5), &scene_name))
    return err("SceneDocNameInvalid", at(source, 3));
  std::set<std::string> entity_ids;
  for (std::size_t i = 3; i + 1 < lines.size(); ++i) {
    const std::size_t line_no = i + 1;
    if (lines[i].size() > kMaxLineBytes138)
      return err("LineTooLong", at(source, line_no));
    const std::string line = trim(lines[i]);
    if (line.empty())
      return err("SceneDocLineMalformed",
                 at(source, line_no));
    const std::vector<std::string> tokens =
        split_char(line, ' ');
    for (const std::string& token : tokens)
      if (token.empty())
        return err("SceneDocLineMalformed",
                   at(source, line_no) + ":text=" + line);
    if (tokens.size() < 2 || !is_name(tokens[1]))
      return err("SceneDocLineMalformed",
                 at(source, line_no) + ":text=" + line);
    std::map<std::string, std::string> fields;
    if (!parse_kv_tokens(
            std::vector<std::string>(tokens.begin() + 2,
                                     tokens.end()),
            &fields))
      return err("SceneDocLineMalformed",
                 at(source, line_no) + ":text=" + line);
    if (tokens[0] == "asset") {
      std::vector<const char*> keys = {"path"};
      if (version >= 2) keys.push_back("kind");
      if (!fields_exact(fields, keys))
        return err("SceneDocAssetMalformed",
                   at(source, line_no) + ":id=" + tokens[1]);
      if (version >= 2) {
        const std::string& kind = fields["kind"];
        if (kind != "mesh" && kind != "texture" &&
            kind != "material" && kind != "audio" &&
            kind != "other")
          return err("SceneDocAssetKindUnknown",
                     at(source, line_no) +
                         ":id=" + tokens[1] +
                         ":kind=" + kind);
      }
      std::string asset_path;
      if (!unescape_percent(fields["path"], &asset_path) ||
          !valid_source_path(asset_path))
        return err("SceneDocAssetPathInvalid",
                   at(source, line_no) + ":id=" + tokens[1] +
                       ":path=" + fields["path"]);
      if (!parsed.declared.insert({tokens[1], asset_path})
               .second)
        return err("SceneDocAssetDuplicate",
                   at(source, line_no) + ":id=" + tokens[1]);
      ++parsed.declared_assets;
    } else if (tokens[0] == "entity") {
      std::vector<const char*> keys = {"parent", "pos",
                                       "assets", "name"};
      if (version >= 2) keys.push_back("visible");
      if (version >= 3) {
        keys.push_back("layer");
        keys.push_back("refs");
      }
      if (!fields_exact(fields, keys))
        return err("SceneDocEntityMalformed",
                   at(source, line_no) + ":id=" + tokens[1]);
      if (!entity_ids.insert(tokens[1]).second)
        return err("SceneDocEntityDuplicate",
                   at(source, line_no) + ":id=" + tokens[1]);
      if (fields["parent"] != "-" &&
          !is_name(fields["parent"]))
        return err("SceneDocParentInvalid",
                   at(source, line_no) + ":id=" + tokens[1]);
      const std::vector<std::string> pos =
          split_char(fields["pos"], ',');
      if (pos.size() != 3 ||
          !parse_double_strict(pos[0]) ||
          !parse_double_strict(pos[1]) ||
          !parse_double_strict(pos[2]))
        return err("SceneDocPosInvalid",
                   at(source, line_no) + ":id=" + tokens[1]);
      std::string entity_name;
      if (!unescape_percent(fields["name"], &entity_name))
        return err("SceneDocNameInvalid",
                   at(source, line_no) + ":id=" + tokens[1]);
      if (version >= 2 && fields["visible"] != "0" &&
          fields["visible"] != "1")
        return err("SceneDocVisibleInvalid",
                   at(source, line_no) + ":id=" + tokens[1]);
      if (version >= 3) {
        std::vector<std::string> entity_refs;
        if (!is_token(fields["layer"]) ||
            !parse_ref_list(fields["refs"], &entity_refs))
          return err("SceneDocEntityMalformed",
                     at(source, line_no) +
                         ":id=" + tokens[1]);
      }
      std::vector<std::string> asset_refs;
      if (!parse_ref_list(fields["assets"], &asset_refs))
        return err("SceneDocAssetsInvalid",
                   at(source, line_no) + ":id=" + tokens[1] +
                       ":assets=" + fields["assets"]);
      std::set<std::string> seen_refs;
      for (const std::string& target : asset_refs) {
        if (!seen_refs.insert(target).second)
          return err("SceneDocAssetRefDuplicate",
                     at(source, line_no) +
                         ":id=" + tokens[1] +
                         ":asset=" + target);
        RawRef138 ref;
        ref.target = target;
        ref.relation = "scene_asset";
        ref.source_location = source.path + ":entity=" +
                              tokens[1] + ":assets";
        ref.line = line_no;
        parsed.refs.push_back(ref);
      }
    } else {
      return err("SceneDocRecordUnknown",
                 at(source, line_no) +
                     ":record=" + tokens[0]);
    }
  }
  *out = std::move(parsed);
  return "";
}

// ---- Strict JSON reader (scene JSON form) --------
struct Json138 {
  enum class Type {
    Null,
    Bool,
    Number,
    String,
    Array,
    Object
  };
  Type type = Type::Null;
  bool boolean = false;
  double number = 0.0;
  std::string text;  // string value / number literal
  std::vector<Json138> items;
  std::vector<std::pair<std::string, Json138>> fields;
  const Json138* find(const char* key) const {
    for (const auto& field : fields)
      if (field.first == key) return &field.second;
    return nullptr;
  }
};

struct JsonParser138 {
  const std::string& text;
  const Source138& source;
  std::size_t pos = 0;
  std::string error;
  JsonParser138(const std::string& input,
                const Source138& src)
      : text(input), source(src) {}
  std::string fail(const char* name) {
    if (error.empty())
      error = err(name, "path=" + source.path +
                            ":offset=" +
                            std::to_string(pos));
    return error;
  }
  void skip_ws() {
    while (pos < text.size() &&
           (text[pos] == ' ' || text[pos] == '\t' ||
            text[pos] == '\n' || text[pos] == '\r'))
      ++pos;
  }
  bool consume(char c) {
    skip_ws();
    if (pos < text.size() && text[pos] == c) {
      ++pos;
      return true;
    }
    return false;
  }
  bool parse_value(Json138* out, std::size_t depth) {
    if (depth > kMaxJsonDepth138) {
      fail("JsonDepthExceeded");
      return false;
    }
    skip_ws();
    if (pos >= text.size()) {
      fail("JsonTruncated");
      return false;
    }
    const char c = text[pos];
    if (c == '{') return parse_object(out, depth);
    if (c == '[') return parse_array(out, depth);
    if (c == '"') {
      out->type = Json138::Type::String;
      return parse_string(&out->text);
    }
    if (c == 't' || c == 'f') return parse_bool(out);
    if (c == 'n') return parse_null(out);
    return parse_number(out);
  }
  bool parse_literal(const char* word) {
    const std::size_t len = std::string(word).size();
    if (text.compare(pos, len, word) != 0) {
      fail("JsonLiteralInvalid");
      return false;
    }
    pos += len;
    return true;
  }
  bool parse_bool(Json138* out) {
    out->type = Json138::Type::Bool;
    if (text[pos] == 't') {
      out->boolean = true;
      return parse_literal("true");
    }
    out->boolean = false;
    return parse_literal("false");
  }
  bool parse_null(Json138* out) {
    out->type = Json138::Type::Null;
    return parse_literal("null");
  }
  bool parse_number(Json138* out) {
    const std::size_t start = pos;
    if (pos < text.size() && text[pos] == '-') ++pos;
    if (pos >= text.size() || text[pos] < '0' ||
        text[pos] > '9') {
      fail("JsonNumberInvalid");
      return false;
    }
    if (text[pos] == '0') {
      ++pos;
    } else {
      while (pos < text.size() && text[pos] >= '0' &&
             text[pos] <= '9')
        ++pos;
    }
    if (pos < text.size() && text[pos] == '.') {
      ++pos;
      if (pos >= text.size() || text[pos] < '0' ||
          text[pos] > '9') {
        fail("JsonNumberInvalid");
        return false;
      }
      while (pos < text.size() && text[pos] >= '0' &&
             text[pos] <= '9')
        ++pos;
    }
    if (pos < text.size() &&
        (text[pos] == 'e' || text[pos] == 'E')) {
      ++pos;
      if (pos < text.size() &&
          (text[pos] == '+' || text[pos] == '-'))
        ++pos;
      if (pos >= text.size() || text[pos] < '0' ||
          text[pos] > '9') {
        fail("JsonNumberInvalid");
        return false;
      }
      while (pos < text.size() && text[pos] >= '0' &&
             text[pos] <= '9')
        ++pos;
    }
    out->type = Json138::Type::Number;
    out->text = text.substr(start, pos - start);
    out->number = std::strtod(out->text.c_str(), nullptr);
    if (!std::isfinite(out->number)) {
      fail("JsonNumberInvalid");
      return false;
    }
    return true;
  }
  bool parse_hex4(unsigned int* value) {
    if (pos + 4 > text.size()) {
      fail("JsonStringEscapeInvalid");
      return false;
    }
    unsigned int result = 0;
    for (int i = 0; i < 4; ++i) {
      const char c = text[pos++];
      result <<= 4;
      if (c >= '0' && c <= '9')
        result += static_cast<unsigned int>(c - '0');
      else if (c >= 'a' && c <= 'f')
        result += static_cast<unsigned int>(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F')
        result += static_cast<unsigned int>(c - 'A' + 10);
      else {
        fail("JsonStringEscapeInvalid");
        return false;
      }
    }
    *value = result;
    return true;
  }
  static void append_utf8(std::string* out,
                          unsigned int cp) {
    if (cp < 0x80) {
      *out += static_cast<char>(cp);
    } else if (cp < 0x800) {
      *out += static_cast<char>(0xc0 | (cp >> 6));
      *out += static_cast<char>(0x80 | (cp & 0x3f));
    } else if (cp < 0x10000) {
      *out += static_cast<char>(0xe0 | (cp >> 12));
      *out += static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
      *out += static_cast<char>(0x80 | (cp & 0x3f));
    } else {
      *out += static_cast<char>(0xf0 | (cp >> 18));
      *out += static_cast<char>(0x80 | ((cp >> 12) & 0x3f));
      *out += static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
      *out += static_cast<char>(0x80 | (cp & 0x3f));
    }
  }
  bool parse_string(std::string* out) {
    // Caller verified the opening quote.
    ++pos;
    std::string result;
    while (true) {
      if (pos >= text.size()) {
        fail("JsonStringTruncated");
        return false;
      }
      const unsigned char c =
          static_cast<unsigned char>(text[pos++]);
      if (c == '"') break;
      if (c < 0x20) {
        fail("JsonStringControlChar");
        return false;
      }
      if (c != '\\') {
        result += static_cast<char>(c);
        continue;
      }
      if (pos >= text.size()) {
        fail("JsonStringEscapeInvalid");
        return false;
      }
      const char esc = text[pos++];
      switch (esc) {
        case '"': result += '"'; break;
        case '\\': result += '\\'; break;
        case '/': result += '/'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        case 'u': {
          unsigned int cp = 0;
          if (!parse_hex4(&cp)) return false;
          if (cp >= 0xd800 && cp <= 0xdbff) {
            if (pos + 1 >= text.size() ||
                text[pos] != '\\' || text[pos + 1] != 'u') {
              fail("JsonStringSurrogateInvalid");
              return false;
            }
            pos += 2;
            unsigned int low = 0;
            if (!parse_hex4(&low)) return false;
            if (low < 0xdc00 || low > 0xdfff) {
              fail("JsonStringSurrogateInvalid");
              return false;
            }
            cp = 0x10000 + ((cp - 0xd800) << 10) +
                 (low - 0xdc00);
          } else if (cp >= 0xdc00 && cp <= 0xdfff) {
            fail("JsonStringSurrogateInvalid");
            return false;
          }
          append_utf8(&result, cp);
          break;
        }
        default:
          fail("JsonStringEscapeInvalid");
          return false;
      }
    }
    *out = std::move(result);
    return true;
  }
  bool parse_array(Json138* out, std::size_t depth) {
    out->type = Json138::Type::Array;
    ++pos;  // '['
    if (consume(']')) return true;
    while (true) {
      Json138 item;
      if (!parse_value(&item, depth + 1)) return false;
      out->items.push_back(std::move(item));
      if (consume(']')) return true;
      if (!consume(',')) {
        fail("JsonArrayMalformed");
        return false;
      }
    }
  }
  bool parse_object(Json138* out, std::size_t depth) {
    out->type = Json138::Type::Object;
    ++pos;  // '{'
    if (consume('}')) return true;
    while (true) {
      skip_ws();
      if (pos >= text.size() || text[pos] != '"') {
        fail("JsonObjectKeyInvalid");
        return false;
      }
      std::string key;
      if (!parse_string(&key)) return false;
      for (const auto& field : out->fields)
        if (field.first == key) {
          fail("JsonDuplicateKey");
          error += ":key=" + key;
          return false;
        }
      if (!consume(':')) {
        fail("JsonObjectMalformed");
        return false;
      }
      Json138 value;
      if (!parse_value(&value, depth + 1)) return false;
      out->fields.push_back({key, std::move(value)});
      if (consume('}')) return true;
      if (!consume(',')) {
        fail("JsonObjectMalformed");
        return false;
      }
    }
  }
};

inline std::string parse_scene_json(const Source138& source,
                                    Parsed138* out) {
  Parsed138 parsed;
  parsed.kind = SourceKind138::SceneJson;
  JsonParser138 parser(source.text, source);
  Json138 root;
  if (!parser.parse_value(&root, 0)) return parser.error;
  parser.skip_ws();
  if (parser.pos != source.text.size())
    return err("JsonTrailingContent",
               "path=" + source.path + ":offset=" +
                   std::to_string(parser.pos));
  if (root.type != Json138::Type::Object)
    return err("SceneJsonRootInvalid",
               "path=" + source.path);
  const Json138* format = root.find("format");
  if (format == nullptr ||
      format->type != Json138::Type::String ||
      format->text != "weftforge-scene")
    return err("SceneJsonFormatInvalid",
               "path=" + source.path);
  const Json138* version = root.find("schema_version");
  if (version == nullptr ||
      version->type != Json138::Type::Number ||
      version->number != std::floor(version->number) ||
      version->number < 1)
    return err("SceneJsonVersionInvalid",
               "path=" + source.path);
  if (version->number > 1)
    return err("SceneJsonVersionUnsupported",
               "path=" + source.path + ":version=" +
                   version->text);
  const Json138* objects = root.find("objects");
  if (objects == nullptr ||
      objects->type != Json138::Type::Array)
    return err("SceneJsonObjectsInvalid",
               "path=" + source.path);
  for (std::size_t i = 0; i < objects->items.size(); ++i) {
    const Json138& object = objects->items[i];
    const std::string where =
        "path=" + source.path +
        ":object_index=" + std::to_string(i);
    if (object.type != Json138::Type::Object)
      return err("SceneJsonObjectInvalid", where);
    const Json138* id = object.find("id");
    if (id == nullptr || id->type != Json138::Type::String ||
        id->text.empty() || has_control(id->text))
      return err("SceneJsonObjectIdInvalid", where);
    const Json138* components = object.find("components");
    if (components == nullptr) continue;
    if (components->type != Json138::Type::Object)
      return err("SceneJsonComponentsInvalid",
                 where + ":id=" + id->text);
    const char* slots[2] = {"mesh", "material"};
    const char* relations[2] = {"uses_mesh",
                                "uses_material"};
    for (int k = 0; k < 2; ++k) {
      const Json138* slot = components->find(slots[k]);
      if (slot == nullptr) continue;
      if (slot->type != Json138::Type::Object)
        return err("SceneJsonComponentInvalid",
                   where + ":id=" + id->text +
                       ":component=" + slots[k]);
      const Json138* asset = slot->find("asset");
      if (asset == nullptr)
        return err("SceneJsonAssetMissing",
                   where + ":id=" + id->text +
                       ":component=" + slots[k]);
      if (asset->type == Json138::Type::Null) {
        ++parsed.skipped_none;
        continue;
      }
      if (asset->type != Json138::Type::String ||
          !valid_ref_value(asset->text))
        return err("SceneJsonAssetInvalid",
                   where + ":id=" + id->text +
                       ":component=" + slots[k]);
      RawRef138 ref;
      ref.target = asset->text;
      ref.relation = relations[k];
      ref.source_location = source.path + ":object=" +
                            id->text + ":" + slots[k] +
                            ".asset";
      ref.line = 0;
      parsed.refs.push_back(ref);
    }
  }
  *out = std::move(parsed);
  return "";
}
}  // namespace detail

// Parse one source file's reference fields. On a
// named refusal *out is untouched.
inline std::string parse_source138(const Source138& source,
                                   Parsed138* out) {
  if (out == nullptr)
    return detail::err("NullOutput", "parse_source");
  if (!detail::valid_source_id(source.id))
    return detail::err("SourceIdInvalid",
                       "id=" + source.id);
  if (!detail::valid_source_path(source.path))
    return detail::err("SourcePathInvalid",
                       "path=" + source.path);
  if (source.text.empty())
    return detail::err("SourceEmpty",
                       "path=" + source.path);
  if (source.text.size() > kMaxSourceBytes138)
    return detail::err("SourceTooLarge",
                       "path=" + source.path + ":bytes=" +
                           std::to_string(
                               source.text.size()));
  if (detail::has_control(source.text))
    return detail::err("SourceControlChar",
                       "path=" + source.path);
  SourceKind138 kind = SourceKind138::Material;
  const std::string detect_error =
      detect_kind138(source, &kind);
  if (!detect_error.empty()) return detect_error;
  Parsed138 parsed;
  std::string error;
  switch (kind) {
    case SourceKind138::Material:
      error = detail::parse_material(source, &parsed);
      break;
    case SourceKind138::Prefab:
      error = detail::parse_prefab(source, &parsed);
      break;
    case SourceKind138::SceneDoc:
      error = detail::parse_scene_doc(source, &parsed);
      break;
    case SourceKind138::SceneJson:
      error = detail::parse_scene_json(source, &parsed);
      break;
  }
  if (!error.empty()) return error;
  if (parsed.refs.size() > kMaxRefsPerSource138)
    return detail::err("TooManyRefs",
                       "path=" + source.path + ":refs=" +
                           std::to_string(
                               parsed.refs.size()));
  *out = std::move(parsed);
  return "";
}

namespace detail {
// Normalize a path against a base folder ("" =
// project root). Returns "" when it escapes the
// project or names the root itself.
inline std::string normalize_path(
    const std::string& base_dir,
    const std::string& target) {
  std::vector<std::string> parts;
  if (!base_dir.empty())
    for (const std::string& part : split_char(base_dir, '/'))
      if (!part.empty() && part != ".")
        parts.push_back(part);
  for (const std::string& part : split_char(target, '/')) {
    if (part.empty() || part == ".") continue;
    if (part == "..") {
      if (parts.empty()) return "";
      parts.pop_back();
      continue;
    }
    parts.push_back(part);
  }
  std::string out;
  for (const std::string& part : parts) {
    if (!out.empty()) out += "/";
    out += part;
  }
  return out;
}
inline std::string dir_of(const std::string& path) {
  const std::size_t slash = path.rfind('/');
  return slash == std::string::npos
             ? ""
             : path.substr(0, slash);
}
}  // namespace detail

// Extract a batch of text sources into the graph,
// replacing each source's previously extracted
// edges. All-or-nothing: a named refusal leaves
// the graph byte-identical and *receipt untouched
// (receipt may be nullptr).
inline std::string extract138(
    ar::Graph137* graph,
    const std::vector<Source138>& sources,
    Receipt138* receipt) {
  if (graph == nullptr)
    return detail::err("NullGraph", "extract");
  if (sources.empty())
    return detail::err("EmptyBatch", "extract");
  if (sources.size() > kMaxSources138)
    return detail::err("TooManySources",
                       "count=" +
                           std::to_string(sources.size()));
  const std::string graph_error =
      ar::validate_graph137(*graph);
  if (!graph_error.empty())
    return detail::err("GraphInvalid", graph_error);
  std::set<std::string> batch_ids;
  std::set<std::string> batch_paths;
  std::vector<Parsed138> parsed_all;
  for (const Source138& source : sources) {
    if (!batch_ids.insert(source.id).second)
      return detail::err("DuplicateSourceId",
                         "id=" + source.id);
    if (!batch_paths.insert(source.path).second)
      return detail::err("DuplicateSourcePath",
                         "path=" + source.path);
    Parsed138 parsed;
    const std::string error =
        parse_source138(source, &parsed);
    if (!error.empty()) return error;
    const ar::Node137* node =
        ar::find_node137(*graph, source.id);
    if (node != nullptr) {
      const bool compatible =
          (parsed.kind == SourceKind138::Material &&
           node->kind == "material") ||
          (parsed.kind == SourceKind138::Prefab &&
           (node->kind == "prefab" ||
            node->kind == "other")) ||
          ((parsed.kind == SourceKind138::SceneDoc ||
            parsed.kind == SourceKind138::SceneJson) &&
           node->kind == "scene");
      if (!compatible)
        return detail::err(
            "SourceKindMismatch",
            "id=" + source.id + ":node_kind=" + node->kind +
                ":source_kind=" +
                source_kind_name138(parsed.kind));
      if (node->path != source.path)
        return detail::err("SourcePathMismatch",
                           "id=" + source.id +
                               ":node_path=" + node->path +
                               ":source_path=" +
                               source.path);
    }
    parsed_all.push_back(std::move(parsed));
  }

  // Node lookup by path for resolution.
  std::map<std::string, std::string> id_by_path;
  for (const auto& entry : graph->nodes)
    id_by_path[entry.second.path] = entry.first;

  Receipt138 made;
  made.sources = sources.size();
  std::vector<ar::Edge137> new_edges;
  for (std::size_t s = 0; s < sources.size(); ++s) {
    const Source138& source = sources[s];
    const Parsed138& parsed = parsed_all[s];
    switch (parsed.kind) {
      case SourceKind138::Material:
        ++made.material_sources;
        break;
      case SourceKind138::Prefab:
        ++made.prefab_sources;
        break;
      case SourceKind138::SceneDoc:
      case SourceKind138::SceneJson:
        ++made.scene_sources;
        break;
    }
    if (ar::find_node137(*graph, source.id) == nullptr)
      ++made.unregistered_sources;
    made.skipped_none += parsed.skipped_none;
    made.refs_found += parsed.refs.size();
    for (const RawRef138& ref : parsed.refs) {
      std::string to_id;
      // 1. Direct node id.
      if (ar::find_node137(*graph, ref.target) != nullptr) {
        to_id = ref.target;
        ++made.resolved_by_id;
      }
      // 2. Scene-doc declaration path -> node.
      if (to_id.empty()) {
        const auto declared =
            parsed.declared.find(ref.target);
        if (declared != parsed.declared.end()) {
          const auto by_path =
              id_by_path.find(declared->second);
          if (by_path != id_by_path.end()) {
            to_id = by_path->second;
            ++made.resolved_by_path;
          } else {
            to_id = declared->second;
            ++made.unresolved;
          }
        }
      }
      // 3. Path forms: project-relative, then
      //    relative to the referencing folder.
      if (to_id.empty() &&
          ref.target.find('/') != std::string::npos) {
        const std::string as_project =
            detail::normalize_path("", ref.target);
        const std::string as_relative =
            detail::normalize_path(
                detail::dir_of(source.path), ref.target);
        if (as_project.empty() && as_relative.empty())
          return detail::err(
              "ReferenceEscapesProject",
              "path=" + source.path + ":field_ref=" +
                  ref.source_location +
                  ":target=" + ref.target);
        const auto project_hit =
            id_by_path.find(as_project);
        const auto relative_hit =
            id_by_path.find(as_relative);
        if (project_hit != id_by_path.end()) {
          to_id = project_hit->second;
          ++made.resolved_by_path;
        } else if (relative_hit != id_by_path.end()) {
          to_id = relative_hit->second;
          ++made.resolved_by_path;
        } else {
          // Dangling: a value under assets/ is
          // project-relative by convention and
          // stands as written (normalized); other
          // values stand folder-relative.
          if (ref.target.rfind("assets/", 0) == 0 &&
              !as_project.empty())
            to_id = as_project;
          else
            to_id = as_relative.empty() ? as_project
                                        : as_relative;
          ++made.unresolved;
        }
      }
      // 4. Bare id / filename: folder-relative path
      //    lookup, else dangling under the raw id.
      if (to_id.empty()) {
        const std::string as_relative =
            detail::normalize_path(
                detail::dir_of(source.path), ref.target);
        const auto relative_hit =
            id_by_path.find(as_relative);
        if (relative_hit != id_by_path.end()) {
          to_id = relative_hit->second;
          ++made.resolved_by_path;
        } else {
          to_id = ref.target;
          ++made.unresolved;
        }
      }
      ar::Edge137 edge;
      edge.from_id = source.id;
      edge.to_id = to_id;
      edge.relation = ref.relation;
      edge.source_location = ref.source_location;
      const std::string edge_error =
          ar::validate_edge137(edge);
      if (!edge_error.empty())
        return detail::err("ExtractedEdgeInvalid",
                           edge_error);
      new_edges.push_back(edge);
    }
  }

  // Candidate commit: drop stale extracted edges
  // of these sources, add the fresh set deduped.
  ar::Graph137 candidate = *graph;
  std::vector<ar::Edge137> kept;
  for (const ar::Edge137& edge : candidate.edges) {
    bool stale = false;
    for (const Source138& source : sources) {
      if (edge.from_id == source.id &&
          edge.source_location.rfind(source.path + ":",
                                     0) == 0) {
        stale = true;
        break;
      }
    }
    if (stale)
      ++made.stale_removed;
    else
      kept.push_back(edge);
  }
  candidate.edges = kept;
  std::set<ar::Edge137> present(candidate.edges.begin(),
                                candidate.edges.end());
  for (const ar::Edge137& edge : new_edges) {
    if (!present.insert(edge).second) {
      ++made.duplicates_collapsed;
      continue;
    }
    candidate.edges.push_back(edge);
    ++made.edges_added;
  }
  std::sort(candidate.edges.begin(), candidate.edges.end());
  const std::string candidate_error =
      ar::validate_graph137(candidate);
  if (!candidate_error.empty())
    return detail::err("CandidateInvalid",
                       candidate_error);
  *graph = std::move(candidate);
  if (receipt != nullptr) *receipt = made;
  return "";
}

inline std::string describe138(const Receipt138& receipt) {
  return "AssetExtract138 sources=" +
         std::to_string(receipt.sources) +
         " material=" +
         std::to_string(receipt.material_sources) +
         " prefab=" +
         std::to_string(receipt.prefab_sources) +
         " scene=" +
         std::to_string(receipt.scene_sources) +
         " refs=" + std::to_string(receipt.refs_found) +
         " edges_added=" +
         std::to_string(receipt.edges_added) +
         " stale_removed=" +
         std::to_string(receipt.stale_removed) +
         " duplicates_collapsed=" +
         std::to_string(receipt.duplicates_collapsed) +
         " unresolved_dangling=" +
         std::to_string(receipt.unresolved) +
         " resolved_by_id=" +
         std::to_string(receipt.resolved_by_id) +
         " resolved_by_path=" +
         std::to_string(receipt.resolved_by_path) +
         " skipped_none=" +
         std::to_string(receipt.skipped_none) +
         " unregistered_sources=" +
         std::to_string(receipt.unregistered_sources) +
         " binary_extraction=NOT_DONE" +
         " real_window=NOT_VERIFIED" +
         " real_click=NOT_VERIFIED" +
         " gpu=NOT_VERIFIED registry=68";
}

// ---- Section render -------------------------------
// English copy matching the Content Browser
// panel; drawn under the 137 section.

struct SectionState138 {
  Receipt138 last_receipt;
  bool has_receipt = false;
  std::size_t extract_runs = 0;
  std::size_t failed_sources = 0;
  std::string last_error;
  std::string last_status;
};

struct Probe138 {
  bool drawn = false;
  std::string title;
  std::string footer;
};

struct SectionResult138 {
  std::string error;
  bool has_receipt = false;
};

inline SectionResult138 render_section138(
    SectionState138* state, Probe138* probe = nullptr) {
  SectionResult138 result;
  Probe138 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe138();
  if (state == nullptr) {
    result.error = detail::err("NullTarget",
                               "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Asset edge extraction";
  result.has_receipt = state->has_receipt;
  ImGui::PushTextWrapPos(0.0f);
  ImGui::Separator();
  ImGui::TextUnformatted("Asset edge extraction");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(material/scene/prefab text files; binary "
      "NOT_DONE; real window NOT_VERIFIED)");
  if (!state->has_receipt) {
    ImGui::TextDisabled(
        "No extraction run yet -- edges appear "
        "after the next asset scan");
  } else {
    const Receipt138& receipt = state->last_receipt;
    ImGui::Text(
        "  last run: %zu sources (%zu material, "
        "%zu prefab, %zu scene), %zu refs, "
        "%zu edges added, %zu stale removed",
        receipt.sources, receipt.material_sources,
        receipt.prefab_sources, receipt.scene_sources,
        receipt.refs_found, receipt.edges_added,
        receipt.stale_removed);
    ImGui::Text(
        "  resolved by id %zu, by path %zu; "
        "unresolved dangling kept %zu; "
        "duplicates collapsed %zu; "
        "explicit none skipped %zu",
        receipt.resolved_by_id,
        receipt.resolved_by_path, receipt.unresolved,
        receipt.duplicates_collapsed,
        receipt.skipped_none);
    if (receipt.unresolved > 0)
      ImGui::TextColored(
          ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
          "  %zu extracted references point at "
          "unregistered assets (dangling rows "
          "above, kept named)",
          receipt.unresolved);
  }
  if (state->failed_sources > 0)
    ImGui::TextColored(
        ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
        "  %zu source files refused by name; "
        "their previous edges stand",
        state->failed_sources);
  if (!state->last_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                       "%s", state->last_error.c_str());
  if (!state->last_status.empty())
    ImGui::TextDisabled("%s",
                        state->last_status.c_str());
  probe->footer = state->has_receipt
                      ? describe138(state->last_receipt)
                      : describe138(Receipt138());
  ImGui::TextDisabled("%s", probe->footer.c_str());
  ImGui::PopTextWrapPos();
  return result;
}

}  // namespace wf::editor::assetextract138
