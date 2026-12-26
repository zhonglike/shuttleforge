#pragma once

// Shuttleforge editor step 5 (fifty-fifth cut, 2026-12-26):
// Details edit writeback + undo/redo, data layer. Step 3
// (details53) validated edits but applied none ("through
// the command stack, not here"); step 4 showed <mixed>
// multi-select fields read-only. This header is the apply
// path for a single object: validate against the details53
// reflection table (unknown/read-only/locked/type/range),
// parse the typed value, check cross-field rules on a
// copy, then commit to the document SceneObject (the
// editor's source of truth) and mirror into the bound ECS
// entity (Transform + editor mirror components) in the
// same step. Validation of both sides happens before any
// mutation: a dead ECS entity, an unregistered mirror
// component, or an invalid value refuses by name with the
// document untouched. Document-only edits (no ECS bound)
// are allowed and reported mirrored_to_ecs=false, never
// faked as mirrored. Undo/redo records carry typed
// before/after snapshots of the edited field (the %.4g
// display string is only the stale-check key, restoring
// from it would lose precision); a field changed outside
// the stack, a wrong object, an empty stack, a redo
// invalidated by a newer edit, and capacity eviction are
// all named. Header-only; real-window GUI NOT_VERIFIED.

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "weftforge/editor/document.h"
#include "weftforge/editor/editor_details_extract53.h"
#include "weftforge/framework/ecs.h"

namespace wf::editor::writeback55 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr std::size_t kDefaultUndoCapacity = 128;

// ECS mirror components (editor-owned names; the runtime
// scene projection is scene_builder's job, not this).
struct EcsActorMirror {
  std::string name;
  bool hidden = false;
  bool locked = false;
};
struct EcsMaterialMirror {
  Vec4 base_color{1.0f, 1.0f, 1.0f, 1.0f};
  float metallic = 0.0f;
  float roughness = 1.0f;
  Vec3 emissive{0.0f, 0.0f, 0.0f};
};
struct EcsCameraMirror {
  float fov_y_degrees = 45.0f;
  float near_plane = 0.05f;
  float far_plane = 200.0f;
};

// Idempotent registration of the mirror component types.
// Already-registered is success; a name taken by another
// type is a named refusal.
inline std::string register_writeback_components(
    ecs::World& world) {
  auto reg = [&world](auto tag, const char* name) {
    using T = decltype(tag);
    const auto [id, err] = world.register_component<T>(name);
    (void)id;
    if (err == ecs::EcsError::None ||
        err == ecs::EcsError::ComponentAlreadyRegistered)
      return std::string();
    return "DetailsMirrorRegisterFailed:component=" +
           std::string(name);
  };
  std::string err = reg(Transform{}, "wf.Transform");
  if (!err.empty()) return err;
  err = reg(EcsActorMirror{}, "wf.EditorActorMirror");
  if (!err.empty()) return err;
  err = reg(EcsMaterialMirror{}, "wf.EditorMaterialMirror");
  if (!err.empty()) return err;
  return reg(EcsCameraMirror{}, "wf.EditorCameraMirror");
}

namespace detail55 {
inline bool parse_floats(const std::string& v, float* out,
                         int want) {
  int count = 0;
  std::size_t pos = 0;
  while (pos <= v.size()) {
    const std::size_t comma = v.find(',', pos);
    const std::string part = v.substr(
        pos, comma == std::string::npos
                 ? std::string::npos
                 : comma - pos);
    char* end = nullptr;
    const double d = std::strtod(part.c_str(), &end);
    if (end == part.c_str() || *end != '\0' ||
        !std::isfinite(d) || count >= want)
      return false;
    out[count++] = static_cast<float>(d);
    if (comma == std::string::npos) break;
    pos = comma + 1;
  }
  return count == want;
}

// Canonical display string of one field, via the step-3
// extractor (same text the Details panel shows).
inline std::string field_value_string(const SceneObject& obj,
                                      const std::string& component,
                                      const std::string& field) {
  const details53::ExtractResult all =
      details53::extract_details(obj);
  for (const shell::PropertyRow& r : all.rows)
    if (r.category == component && r.name == field)
      return r.value;
  return "";
}

// Apply a validated edit string to a copy. Returns "" or
// a named refusal for the semantic rules the shape/range
// validation cannot see (empty name, zero quaternion,
// zero scale component, absent component).
inline std::string apply_value_string(SceneObject& obj,
                                      const std::string& component,
                                      const std::string& field,
                                      const std::string& value) {
  float f[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  if (component == "Actor") {
    if (field == "Name") {
      if (value.empty()) return "DetailsNameEmpty";
      obj.name = value;
      return "";
    }
    if (field == "Hidden") {
      obj.hidden = value == "true";
      return "";
    }
    if (field == "Locked") {
      obj.locked = value == "true";
      return "";
    }
  }
  if (component == "Transform") {
    if (field == "Location" && parse_floats(value, f, 3)) {
      obj.transform.position = {f[0], f[1], f[2]};
      return "";
    }
    if (field == "Scale" && parse_floats(value, f, 3)) {
      if (f[0] == 0.0f || f[1] == 0.0f || f[2] == 0.0f)
        return "DetailsScaleZeroComponent:value=" + value;
      obj.transform.scale = {f[0], f[1], f[2]};
      return "";
    }
    if (field == "RotationQuat" && parse_floats(value, f, 4)) {
      const double len = std::sqrt(
          static_cast<double>(f[0]) * f[0] +
          static_cast<double>(f[1]) * f[1] +
          static_cast<double>(f[2]) * f[2] +
          static_cast<double>(f[3]) * f[3]);
      if (!(len > 0.0))
        return "DetailsRotationQuatZero:value=" + value;
      obj.transform.rotation = {
          static_cast<float>(f[0] / len),
          static_cast<float>(f[1] / len),
          static_cast<float>(f[2] / len),
          static_cast<float>(f[3] / len)};
      return "";
    }
  }
  if (component == "Material") {
    if (!obj.components.material)
      return "DetailsComponentAbsent:component=Material"
             ":object=" +
             obj.name;
    MaterialComponent& m = *obj.components.material;
    if (field == "BaseColor" && parse_floats(value, f, 4)) {
      m.base_color = {f[0], f[1], f[2], f[3]};
      return "";
    }
    if (field == "Metallic" && parse_floats(value, f, 1)) {
      m.metallic = f[0];
      return "";
    }
    if (field == "Roughness" && parse_floats(value, f, 1)) {
      m.roughness = f[0];
      return "";
    }
    if (field == "Emissive" && parse_floats(value, f, 3)) {
      m.emissive = {f[0], f[1], f[2]};
      return "";
    }
  }
  if (component == "Camera") {
    if (!obj.components.camera)
      return "DetailsComponentAbsent:component=Camera"
             ":object=" +
             obj.name;
    CameraComponent& c = *obj.components.camera;
    if (field == "FovYDegrees" && parse_floats(value, f, 1)) {
      c.fov_y_degrees = f[0];
      return "";
    }
    if (field == "NearPlane" && parse_floats(value, f, 1)) {
      c.near_plane = f[0];
      return "";
    }
    if (field == "FarPlane" && parse_floats(value, f, 1)) {
      c.far_plane = f[0];
      return "";
    }
  }
  return "DetailsFieldNotWritable:field=" + component + "." +
         field + ":value=" + value;
}

// Typed restore of one field from a snapshot (undo/redo).
inline void restore_field(SceneObject& dst,
                          const SceneObject& src,
                          const std::string& component,
                          const std::string& field) {
  if (component == "Actor") {
    if (field == "Name") dst.name = src.name;
    if (field == "Hidden") dst.hidden = src.hidden;
    if (field == "Locked") dst.locked = src.locked;
  } else if (component == "Transform") {
    if (field == "Location")
      dst.transform.position = src.transform.position;
    if (field == "RotationQuat")
      dst.transform.rotation = src.transform.rotation;
    if (field == "Scale")
      dst.transform.scale = src.transform.scale;
  } else if (component == "Material" &&
             dst.components.material &&
             src.components.material) {
    MaterialComponent& d = *dst.components.material;
    const MaterialComponent& s = *src.components.material;
    if (field == "BaseColor") d.base_color = s.base_color;
    if (field == "Metallic") d.metallic = s.metallic;
    if (field == "Roughness") d.roughness = s.roughness;
    if (field == "Emissive") d.emissive = s.emissive;
  } else if (component == "Camera" && dst.components.camera &&
             src.components.camera) {
    CameraComponent& d = *dst.components.camera;
    const CameraComponent& s = *src.components.camera;
    if (field == "FovYDegrees") d.fov_y_degrees = s.fov_y_degrees;
    if (field == "NearPlane") d.near_plane = s.near_plane;
    if (field == "FarPlane") d.far_plane = s.far_plane;
  }
}

// Pre-flight for the ECS mirror: entity alive and every
// mirror type the object needs is registered.
inline std::string check_mirror_target(
    const ecs::World& world, ecs::Entity entity,
    const SceneObject& obj) {
  if (!entity.valid() || !world.alive(entity))
    return "DetailsEcsEntityStale:index=" +
           std::to_string(entity.index) +
           ":generation=" + std::to_string(entity.generation);
  if (world.component_id<Transform>() ==
      ecs::kInvalidComponent)
    return "DetailsMirrorUnregistered:component=wf.Transform";
  if (world.component_id<EcsActorMirror>() ==
      ecs::kInvalidComponent)
    return "DetailsMirrorUnregistered:component="
           "wf.EditorActorMirror";
  if (obj.components.material &&
      world.component_id<EcsMaterialMirror>() ==
          ecs::kInvalidComponent)
    return "DetailsMirrorUnregistered:component="
           "wf.EditorMaterialMirror";
  if (obj.components.camera &&
      world.component_id<EcsCameraMirror>() ==
          ecs::kInvalidComponent)
    return "DetailsMirrorUnregistered:component="
           "wf.EditorCameraMirror";
  return "";
}

// Mirror the committed object into ECS. Pre-flighted by
// check_mirror_target, so upserts cannot fail here; the
// error return is kept honest anyway.
inline std::string mirror_to_ecs(ecs::World& world,
                                 ecs::Entity entity,
                                 const SceneObject& obj) {
  if (world.upsert<Transform>(entity, obj.transform) !=
      ecs::EcsError::None)
    return "DetailsMirrorWriteFailed:component=wf.Transform";
  EcsActorMirror actor;
  actor.name = obj.name;
  actor.hidden = obj.hidden;
  actor.locked = obj.locked;
  if (world.upsert<EcsActorMirror>(entity, actor) !=
      ecs::EcsError::None)
    return "DetailsMirrorWriteFailed:component="
           "wf.EditorActorMirror";
  if (obj.components.material) {
    const MaterialComponent& m = *obj.components.material;
    EcsMaterialMirror mm;
    mm.base_color = m.base_color;
    mm.metallic = m.metallic;
    mm.roughness = m.roughness;
    mm.emissive = m.emissive;
    if (world.upsert<EcsMaterialMirror>(entity, mm) !=
        ecs::EcsError::None)
      return "DetailsMirrorWriteFailed:component="
             "wf.EditorMaterialMirror";
  }
  if (obj.components.camera) {
    const CameraComponent& c = *obj.components.camera;
    EcsCameraMirror cm;
    cm.fov_y_degrees = c.fov_y_degrees;
    cm.near_plane = c.near_plane;
    cm.far_plane = c.far_plane;
    if (world.upsert<EcsCameraMirror>(entity, cm) !=
        ecs::EcsError::None)
      return "DetailsMirrorWriteFailed:component="
             "wf.EditorCameraMirror";
  }
  return "";
}
}  // namespace detail55

struct EditRecord {
  ObjectId object_id = kInvalidObjectId;
  std::string component;
  std::string field;
  std::string old_value;  // canonical display strings
  std::string new_value;
  SceneObject before;  // typed snapshots for exact restore
  SceneObject after;
};

struct EditResult {
  std::string error;  // "" when committed
  std::string component;
  std::string field;
  std::string old_value;
  std::string new_value;
  bool mirrored_to_ecs = false;
  bool evicted_oldest = false;  // undo capacity eviction
  bool ok() const { return error.empty(); }
};

// Undo/redo stack for Details edits. A fresh edit clears
// the redo side (redo() then refuses by name as
// invalidated, distinct from never-had-redo). Capacity
// eviction drops the oldest record and is counted; undo
// past the retained history is UndoStackEmpty, never a
// silent no-op.
class DetailsUndoStack {
 public:
  explicit DetailsUndoStack(
      std::size_t capacity = kDefaultUndoCapacity)
      : capacity_(capacity) {}

  std::size_t capacity() const { return capacity_; }
  std::size_t undo_depth() const { return undo_.size(); }
  std::size_t redo_depth() const { return redo_.size(); }
  std::uint64_t evicted_count() const { return evicted_; }
  bool can_undo() const { return !undo_.empty(); }
  bool can_redo() const { return !redo_.empty(); }

  // Validate + commit one edit and record it. world may
  // be nullptr (document-only, mirrored_to_ecs=false);
  // when given, entity must be alive and mirror types
  // registered, checked before the document changes.
  EditResult apply_edit(SceneObject& obj, ecs::World* world,
                        ecs::Entity entity,
                        const std::string& component,
                        const std::string& field,
                        const std::string& value) {
    EditResult out;
    out.component = component;
    out.field = field;
    if (capacity_ == 0) {
      out.error = "UndoStackCapacityZero";
      return out;
    }
    const details53::FieldRegistry reg =
        details53::builtin_field_registry();
    out.error = details53::validate_field_edit(
        reg, component, field, value, obj.locked);
    if (!out.error.empty()) return out;
    SceneObject next = obj;
    out.error = detail55::apply_value_string(next, component,
                                             field, value);
    if (!out.error.empty()) return out;
    out.error = details53::validate_extracted_rows(
        details53::extract_details(next).rows);
    if (!out.error.empty()) return out;
    if (world != nullptr) {
      out.error =
          detail55::check_mirror_target(*world, entity, next);
      if (!out.error.empty()) return out;
    }
    EditRecord rec;
    rec.object_id = obj.id;
    rec.component = component;
    rec.field = field;
    rec.old_value =
        detail55::field_value_string(obj, component, field);
    rec.new_value =
        detail55::field_value_string(next, component, field);
    rec.before = obj;
    rec.after = next;
    obj = next;
    if (world != nullptr) {
      out.error = detail55::mirror_to_ecs(*world, entity, obj);
      if (!out.error.empty()) return out;  // pre-flighted
      out.mirrored_to_ecs = true;
    }
    out.old_value = rec.old_value;
    out.new_value = rec.new_value;
    if (!redo_.empty()) redo_invalidated_ = true;
    redo_.clear();
    undo_.push_back(std::move(rec));
    if (undo_.size() > capacity_) {
      undo_.erase(undo_.begin());
      ++evicted_;
      out.evicted_oldest = true;
    }
    return out;
  }

  EditResult undo(SceneObject& obj, ecs::World* world,
                  ecs::Entity entity) {
    return step(obj, world, entity, /*is_undo=*/true);
  }
  EditResult redo(SceneObject& obj, ecs::World* world,
                  ecs::Entity entity) {
    return step(obj, world, entity, /*is_undo=*/false);
  }

 private:
  EditResult step(SceneObject& obj, ecs::World* world,
                  ecs::Entity entity, bool is_undo) {
    EditResult out;
    std::vector<EditRecord>& from = is_undo ? undo_ : redo_;
    std::vector<EditRecord>& to = is_undo ? redo_ : undo_;
    if (from.empty()) {
      out.error = is_undo
                      ? "UndoStackEmpty"
                      : (redo_invalidated_
                             ? "RedoInvalidatedByNewEdit"
                             : "RedoStackEmpty");
      return out;
    }
    const EditRecord& rec = from.back();
    out.component = rec.component;
    out.field = rec.field;
    if (obj.id != rec.object_id) {
      out.error = std::string(is_undo ? "Undo" : "Redo") +
                  "ObjectMismatch:field=" + rec.component +
                  "." + rec.field;
      return out;
    }
    // The field must still hold the value this record
    // expects; an outside edit makes the record stale
    // and it stays on the stack for the caller to see.
    const std::string current = detail55::field_value_string(
        obj, rec.component, rec.field);
    const std::string& expected =
        is_undo ? rec.new_value : rec.old_value;
    if (current != expected) {
      out.error = std::string(is_undo ? "Undo" : "Redo") +
                  "StaleFieldValue:field=" + rec.component +
                  "." + rec.field + ":current=" + current +
                  ":expected=" + expected;
      return out;
    }
    if (world != nullptr) {
      out.error =
          detail55::check_mirror_target(*world, entity, obj);
      if (!out.error.empty()) return out;
    }
    EditRecord moved = rec;
    detail55::restore_field(
        obj, is_undo ? moved.before : moved.after,
        moved.component, moved.field);
    if (world != nullptr) {
      out.error = detail55::mirror_to_ecs(*world, entity, obj);
      if (!out.error.empty()) return out;  // pre-flighted
      out.mirrored_to_ecs = true;
    }
    out.old_value = is_undo ? moved.new_value : moved.old_value;
    out.new_value = is_undo ? moved.old_value : moved.new_value;
    from.pop_back();
    to.push_back(std::move(moved));
    if (!is_undo) redo_invalidated_ = false;
    return out;
  }

  std::size_t capacity_;
  std::vector<EditRecord> undo_;
  std::vector<EditRecord> redo_;
  std::uint64_t evicted_ = 0;
  bool redo_invalidated_ = false;
};

inline std::string describe_edit(const EditResult& r) {
  return "DetailsEdit field=" + r.component + "." + r.field +
         " value=" + r.old_value + "->" + r.new_value +
         " mirrored_to_ecs=" +
         (r.mirrored_to_ecs ? "true" : "false") +
         " real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::writeback55
