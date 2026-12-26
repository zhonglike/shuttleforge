#pragma once

// Shuttleforge editor panel data adapters (fifty-second cut,
// 2026-12-26): bind the editor_shell panel models to real engine
// data -- ECS world (Outliner/Details), editor document +
// asset manifest/scan (Details/Content Browser) and the AICL
// console registry (AICL panel). Header-only; no ImGui/GPU.
// EditorApp renders through these adapters; tests feed real
// ECS entities / manifest records / console rows and assert.
// Honest scope: ECS is not the editor document's source of
// truth (document is; ECS adapter serves runtime/PIE worlds),
// AICL online stays denied (A3 not authorized), real-window
// GUI NOT_VERIFIED headless.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/editor/asset_library.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"
#include "weftforge/editor/editor_shell.h"
#include "weftforge/framework/aicl_console.h"
#include "weftforge/framework/ecs.h"

namespace wf::editor::panels {

using shell::AiclPanelModel;
using shell::AiclScriptStatus;
using shell::AssetKind2;
using shell::ContentEntry;
using shell::ObjectSnapshot;
using shell::OutlinerNode;
using shell::PropertyRow;
using shell::PropertyType;

// ---- ECS -> Outliner --------------------------------------------
// OutlinerNode id encoding: (generation << 32) | (index + 1);
// 0 stays the root sentinel, stale generations stay distinct.
inline std::uint64_t encode_entity(ecs::Entity e) {
  return (static_cast<std::uint64_t>(e.generation) << 32) |
         static_cast<std::uint64_t>(e.index + 1u);
}
inline ecs::Entity decode_entity(std::uint64_t id) {
  if (id == 0) return ecs::kNullEntity;
  return ecs::Entity{static_cast<std::uint32_t>(id & 0xffffffffu) - 1u,
                     static_cast<std::uint32_t>(id >> 32)};
}

// Component names present on an entity, registration order,
// excluding the built-in Parent relation.
inline std::vector<std::string> ecs_component_names(
    const ecs::World& world, ecs::Entity e) {
  std::vector<std::string> out;
  if (!world.alive(e)) return out;
  for (ecs::ComponentId id = 0; id < world.component_count(); ++id) {
    const std::string* name = world.component_name(id);
    if (name == nullptr || *name == "wf.Parent") continue;
    if (world.has(e, id)) out.push_back(*name);
  }
  return out;
}

using EcsNameFn =
    std::function<std::string(const ecs::World&, ecs::Entity)>;
using EcsKindFn = EcsNameFn;

// All alive entities as Outliner nodes, parent links from the
// ECS Parent relation (dead/absent parent -> root, never lost).
// Default name "Entity <index>", default kind = first component
// name or "Entity". Callers with Name/Tag components pass fns.
inline std::vector<OutlinerNode> outliner_from_ecs(
    const ecs::World& world, const EcsNameFn& name_fn = nullptr,
    const EcsKindFn& kind_fn = nullptr) {
  std::vector<OutlinerNode> out;
  const ecs::QueryResult all = world.query(ecs::QuerySpec{});
  if (all.error != ecs::EcsError::None) return out;
  for (ecs::Entity e : all.entities) {
    OutlinerNode n;
    n.id = encode_entity(e);
    const ecs::Entity parent = world.parent_of(e);
    n.parent = (parent.valid() && world.alive(parent))
                   ? encode_entity(parent)
                   : 0;
    n.name = name_fn ? name_fn(world, e)
                     : "Entity " + std::to_string(e.index);
    if (kind_fn) {
      n.kind = kind_fn(world, e);
    } else {
      const auto comps = ecs_component_names(world, e);
      n.kind = comps.empty() ? "Entity" : comps.front();
    }
    out.push_back(std::move(n));
  }
  return out;
}

// ---- ECS -> Details ---------------------------------------------
// Actor rows + optional transform + one read-only row per
// present component (type-erased storage exposes presence, not
// fields; typed field rows are the caller's extractor job and
// are appended via extra_rows).
inline std::vector<PropertyRow> details_from_ecs(
    const ecs::World& world, ecs::Entity e, const std::string& name,
    const std::optional<Transform>& transform = std::nullopt,
    const std::vector<PropertyRow>& extra_rows = {}) {
  std::vector<PropertyRow> rows;
  if (!world.alive(e)) {
    rows.push_back({"Actor", "State", PropertyType::String,
                    "stale_or_dead_entity", false});
    return rows;
  }
  ObjectSnapshot snap;
  snap.name = name;
  const auto comps = ecs_component_names(world, e);
  snap.kind = comps.empty() ? "Entity" : comps.front();
  if (transform) {
    snap.position[0] = transform->position.x;
    snap.position[1] = transform->position.y;
    snap.position[2] = transform->position.z;
    snap.scale[0] = transform->scale.x;
    snap.scale[1] = transform->scale.y;
    snap.scale[2] = transform->scale.z;
    // Rotation left at 0 in snapshot; exact euler row below.
  }
  rows = shell::build_details_rows(snap);
  if (transform) {
    const Quat& q = transform->rotation;
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%.4g,%.4g,%.4g,%.4g",
                  static_cast<double>(q.x), static_cast<double>(q.y),
                  static_cast<double>(q.z), static_cast<double>(q.w));
    rows.push_back({"Transform", "RotationQuat", PropertyType::String,
                    buf, false});
  }
  rows.push_back({"Actor", "EntityIndex", PropertyType::Int,
                  std::to_string(e.index), false});
  rows.push_back({"Actor", "Generation", PropertyType::Int,
                  std::to_string(e.generation), false});
  for (const std::string& c : comps)
    rows.push_back({"Components", c, PropertyType::String, "present",
                    false});
  rows.insert(rows.end(), extra_rows.begin(), extra_rows.end());
  return rows;
}

// ---- Editor document -> Outliner / Details ----------------------
// Document is the editor's source of truth. Node id = low counter
// (unique within a document, never 0 for allocated objects);
// full 128-bit id stays in kind-adjacent detail rows.
inline std::uint64_t encode_object(ObjectId id) {
  return id.valid() ? (id.low != 0 ? id.low : id.high) : 0;
}
inline std::vector<OutlinerNode> outliner_from_document(
    const EditorDocument& doc) {
  std::vector<OutlinerNode> out;
  for (ObjectId id : doc.traversal_order()) {
    const SceneObject* obj = doc.find(id);
    if (obj == nullptr) continue;
    OutlinerNode n;
    n.id = encode_object(obj->id);
    n.parent = obj->parent.valid() ? encode_object(obj->parent) : 0;
    n.name = obj->name;
    n.kind = obj->components.camera ? "Camera"
             : obj->components.mesh ? "StaticMesh"
                                    : "Actor";
    n.hidden = obj->hidden;
    n.locked = obj->locked;
    out.push_back(std::move(n));
  }
  return out;
}

inline ObjectSnapshot snapshot_from_document_object(
    const SceneObject& obj, const AssetManifest* manifest = nullptr) {
  ObjectSnapshot s;
  s.name = obj.name;
  s.kind = obj.components.camera ? "Camera"
           : obj.components.mesh ? "StaticMesh"
                                 : "Actor";
  s.position[0] = obj.transform.position.x;
  s.position[1] = obj.transform.position.y;
  s.position[2] = obj.transform.position.z;
  s.scale[0] = obj.transform.scale.x;
  s.scale[1] = obj.transform.scale.y;
  s.scale[2] = obj.transform.scale.z;
  // Euler XYZ degrees, same convention as EditorApp inspector.
  const Mat4 m = obj.transform.rotation.to_mat4();
  const float sy = std::clamp(m.m[8], -1.0f, 1.0f);
  const float y = std::asin(sy);
  float x = 0.0f, z = 0.0f;
  if (std::abs(std::cos(y)) > 1e-4f) {
    x = std::atan2(-m.m[9], m.m[10]);
    z = std::atan2(-m.m[4], m.m[0]);
  } else {
    x = std::atan2(m.m[6], m.m[5]);
  }
  constexpr float kRadToDeg = 57.29577951308232f;
  s.rotation_deg[0] = x * kRadToDeg;
  s.rotation_deg[1] = y * kRadToDeg;
  s.rotation_deg[2] = z * kRadToDeg;
  s.hidden = obj.hidden;
  s.locked = obj.locked;
  if (obj.components.mesh) {
    s.has_mesh = true;
    const AssetRecord* rec =
        manifest ? manifest->find(obj.components.mesh->asset)
                 : nullptr;
    s.mesh_asset = rec ? rec->relative_path
                       : obj.components.mesh->asset.to_string();
  }
  if (obj.components.material) {
    const MaterialComponent& mat = *obj.components.material;
    s.has_material = true;
    s.base_color[0] = mat.base_color.x;
    s.base_color[1] = mat.base_color.y;
    s.base_color[2] = mat.base_color.z;
    s.base_color[3] = mat.base_color.w;
    s.metallic = mat.metallic;
    s.roughness = mat.roughness;
  }
  return s;
}

// ---- Asset scan/manifest -> Content Browser ---------------------
inline AssetKind2 map_asset_kind(AssetKind kind,
                                 const std::string& path) {
  switch (kind) {
    case AssetKind::Mesh: return AssetKind2::Mesh;
    case AssetKind::Texture: return AssetKind2::Texture;
    case AssetKind::Material: return AssetKind2::Material;
    case AssetKind::Other: break;
  }
  // Manifest kinds are coarse; extension refines Script/Scene/
  // Audio (.aicl/.aijs identical format) for the browser.
  return shell::classify_asset(path);
}
inline std::vector<ContentEntry> content_from_scan(
    const std::vector<AssetFileInfo>& scan) {
  std::vector<ContentEntry> out;
  out.reserve(scan.size());
  for (const AssetFileInfo& info : scan) {
    ContentEntry e;
    e.path = info.relative_path;
    e.kind = map_asset_kind(info.kind, info.relative_path);
    e.size_bytes = info.size_bytes;
    e.registered = info.registered;
    out.push_back(std::move(e));
  }
  return out;
}
inline std::vector<ContentEntry> content_from_manifest(
    const AssetManifest& manifest) {
  std::vector<ContentEntry> out;
  for (const auto& [id, rec] : manifest.records()) {
    (void)id;
    ContentEntry e;
    e.path = rec.relative_path;
    e.kind = map_asset_kind(rec.kind, rec.relative_path);
    e.size_bytes = rec.size_bytes;
    e.registered = true;
    out.push_back(std::move(e));
  }
  return out;
}
// Merge scan + manifest by path; manifest record wins
// (registered state + recorded size), scan-only files stay
// visible as not imported. Sorted by path.
inline std::vector<ContentEntry> content_merged(
    const std::vector<AssetFileInfo>& scan,
    const AssetManifest& manifest) {
  std::map<std::string, ContentEntry> by_path;
  for (ContentEntry& e : content_from_scan(scan))
    by_path[e.path] = std::move(e);
  for (ContentEntry& e : content_from_manifest(manifest))
    by_path[e.path] = std::move(e);
  std::vector<ContentEntry> out;
  for (auto& [path, e] : by_path) {
    (void)path;
    out.push_back(std::move(e));
  }
  return out;
}

// ---- AICL console registry -> AICL panel ------------------------
struct AiclPanelRow {
  std::string name;
  std::string script_path;
  AiclScriptStatus status = AiclScriptStatus::Unloaded;
  std::uint64_t version = 0;
  std::string outcome;
  std::string message;
  std::string content_hash_hex;
  bool healthy = false;
  std::vector<std::string> log_tail;
};
inline AiclScriptStatus aicl_status_from_console(
    const aicl_host::AiclConsoleRow& row) {
  if (row.outcome == "AICL_HOT_RELOAD_LOAD_FAILED" ||
      row.outcome == "AICL_HOT_RELOAD_ROLLED_BACK" ||
      row.outcome == "AICL_HOT_RELOAD_FILE_MISSING" ||
      row.outcome == "AICL_HOT_RELOAD_READ_FAILED" ||
      row.outcome.rfind("AICL_CONSOLE_", 0) == 0)
    return AiclScriptStatus::Error;
  if (row.has_active) return AiclScriptStatus::Loaded;
  return AiclScriptStatus::Unloaded;
}
inline std::vector<AiclPanelRow> aicl_rows_from_console(
    const std::vector<aicl_host::AiclConsoleRow>& rows) {
  std::vector<AiclPanelRow> out;
  out.reserve(rows.size());
  for (const auto& r : rows) {
    AiclPanelRow p;
    p.name = r.name;
    p.script_path = r.script_path;
    p.status = aicl_status_from_console(r);
    p.version = r.version;
    p.outcome = r.outcome;
    p.message = r.message;
    p.content_hash_hex = r.content_hash_hex;
    p.healthy = r.healthy();
    p.log_tail = r.log_tail;
    out.push_back(std::move(p));
  }
  return out;
}
// Shell panel model mirror (script list + log ring). Online
// authorization is NOT widened: authorize_online() still denies.
inline AiclPanelModel aicl_model_from_console(
    const aicl_host::AiclConsoleModel& console) {
  AiclPanelModel model;
  for (const AiclPanelRow& row :
       aicl_rows_from_console(console.rows())) {
    if (!model.add_script(row.script_path)) {
      // Non-.aicl/.aijs registry paths are surfaced in the log,
      // never silently dropped or misclassified as scripts.
      model.push_log("AICL_PANEL_NON_SCRIPT_PATH:" + row.script_path);
      continue;
    }
    model.scripts.back().status = row.status;
    if (row.status == AiclScriptStatus::Error)
      model.scripts.back().last_error = row.message;
    for (const std::string& line : row.log_tail)
      model.push_log(row.name + ": " + line);
  }
  const aicl_host::AiclConsoleSummary s = console.summary();
  model.push_log("console scripts=" + std::to_string(s.scripts) +
                 " active=" + std::to_string(s.active) +
                 " healthy=" + std::to_string(s.healthy) +
                 " rolled_back=" + std::to_string(s.rolled_back) +
                 " load_failed=" + std::to_string(s.load_failed) +
                 " missing=" + std::to_string(s.missing));
  return model;
}
// Scripts discovered in the asset scan when no console registry
// is attached: listed Unloaded, never executed by the panel.
inline AiclPanelModel aicl_model_from_content(
    const std::vector<ContentEntry>& entries) {
  AiclPanelModel model;
  for (const ContentEntry& e : entries)
    if (e.kind == AssetKind2::Script) model.add_script(e.path);
  return model;
}

}  // namespace wf::editor::panels
