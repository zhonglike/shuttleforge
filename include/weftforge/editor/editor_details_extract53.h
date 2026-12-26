#pragma once

// Shuttleforge editor step 3 (fifty-third cut, 2026-12-26):
// Details field-level extractor. Step 2 bound Details to
// real data but ECS rows were presence-only ("type-erased
// storage exposes presence, not fields; typed field rows
// are the caller's extractor job"). This header is that
// extractor for the editor document (source of truth): a
// component field reflection table (component/field/type/
// read-only/range), extraction of a SceneObject into
// field-level shell::PropertyRows, and typed edit
// validation (type shape via shell::validate_property_
// edit plus per-field ranges and camera cross-field
// rules). Locked objects extract read-only. Unknown
// component/field and absent components are named
// refusals, never empty success. Header-only.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "weftforge/editor/document.h"
#include "weftforge/editor/editor_shell.h"

namespace wf::editor::details53 {

using shell::PropertyRow;
using shell::PropertyType;

struct FieldDesc {
  std::string component;  // Actor/Transform/Mesh/...
  std::string field;
  PropertyType type = PropertyType::String;
  bool read_only = false;
  // Numeric range for Float/Int fields; NaN = unbounded
  // on that side. Exclusive bounds for camera fov/planes.
  float range_lo = 0.0f;
  float range_hi = 0.0f;
  bool has_range = false;
  bool range_exclusive = false;
};

class FieldRegistry {
 public:
  // Duplicate component.field registration is refused by
  // name; the table is append-only once built.
  std::string add(FieldDesc desc) {
    if (desc.component.empty() || desc.field.empty())
      return "DetailsFieldDescEmpty";
    if (find(desc.component, desc.field) != nullptr)
      return "DetailsFieldDuplicate:field=" + desc.component +
             "." + desc.field;
    fields_.push_back(std::move(desc));
    return "";
  }
  const FieldDesc* find(const std::string& component,
                        const std::string& field) const {
    for (const FieldDesc& f : fields_)
      if (f.component == component && f.field == field)
        return &f;
    return nullptr;
  }
  std::vector<FieldDesc> for_component(
      const std::string& component) const {
    std::vector<FieldDesc> out;
    for (const FieldDesc& f : fields_)
      if (f.component == component) out.push_back(f);
    return out;
  }
  std::size_t size() const { return fields_.size(); }
  const std::vector<FieldDesc>& fields() const { return fields_; }

 private:
  std::vector<FieldDesc> fields_;
};

inline FieldDesc ranged(const char* component, const char* field,
                        PropertyType type, float lo, float hi,
                        bool exclusive = false) {
  FieldDesc d;
  d.component = component;
  d.field = field;
  d.type = type;
  d.range_lo = lo;
  d.range_hi = hi;
  d.has_range = true;
  d.range_exclusive = exclusive;
  return d;
}
inline FieldDesc plain(const char* component, const char* field,
                       PropertyType type, bool read_only = false) {
  FieldDesc d;
  d.component = component;
  d.field = field;
  d.type = type;
  d.read_only = read_only;
  return d;
}

// Reflection table for the document components as they
// exist in document.h today. Identity/kind/asset-id rows
// are read-only; everything else is editable unless the
// object is locked (extraction enforces that).
inline FieldRegistry builtin_field_registry() {
  FieldRegistry r;
  auto add = [&r](FieldDesc d) { (void)r.add(std::move(d)); };
  add(plain("Actor", "Name", PropertyType::String));
  add(plain("Actor", "Kind", PropertyType::String, true));
  add(plain("Actor", "Id", PropertyType::String, true));
  add(plain("Actor", "Hidden", PropertyType::Bool));
  add(plain("Actor", "Locked", PropertyType::Bool));
  add(plain("Transform", "Location", PropertyType::Vec3));
  add(plain("Transform", "RotationQuat", PropertyType::String));
  add(plain("Transform", "Scale", PropertyType::Vec3));
  add(plain("Mesh", "Asset", PropertyType::AssetRef, true));
  add(plain("Material", "Asset", PropertyType::AssetRef, true));
  add(plain("Material", "BaseColor", PropertyType::Color));
  add(ranged("Material", "Metallic", PropertyType::Float,
             0.0f, 1.0f));
  add(ranged("Material", "Roughness", PropertyType::Float,
             0.0f, 1.0f));
  add(plain("Material", "Emissive", PropertyType::Vec3));
  add(ranged("Camera", "FovYDegrees", PropertyType::Float,
             0.0f, 180.0f, true));
  add(ranged("Camera", "NearPlane", PropertyType::Float,
             0.0f, 1.0e9f, true));
  add(ranged("Camera", "FarPlane", PropertyType::Float,
             0.0f, 1.0e9f, true));
  return r;
}

namespace detail53 {
inline std::string fmt_float(float v) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.4g",
                static_cast<double>(v));
  return buf;
}
inline std::string fmt_vec3(const Vec3& v) {
  const float a[3] = {v.x, v.y, v.z};
  return shell::fmt_vec(a, 3);
}
inline std::string hex128(std::uint64_t high,
                          std::uint64_t low) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%016llx%016llx",
                static_cast<unsigned long long>(high),
                static_cast<unsigned long long>(low));
  return buf;
}
}  // namespace detail53

struct ExtractResult {
  std::string error;  // "" when rows were extracted
  std::vector<PropertyRow> rows;
  bool ok() const { return error.empty(); }
};

// Field-level rows for one object, in registry order per
// component: Actor, Transform, then Mesh/Material/Camera
// when present. Locked objects: every row read-only.
inline ExtractResult extract_details(const SceneObject& obj) {
  ExtractResult out;
  const FieldRegistry reg = builtin_field_registry();
  auto row = [&](const char* component, const char* field,
                 const std::string& value) {
    const FieldDesc* d = reg.find(component, field);
    PropertyRow r;
    r.category = component;
    r.name = field;
    r.type = d != nullptr ? d->type : PropertyType::String;
    r.value = value;
    r.editable = !obj.locked &&
                 !(d != nullptr && d->read_only);
    out.rows.push_back(std::move(r));
  };
  row("Actor", "Name", obj.name);
  row("Actor", "Kind",
      obj.components.camera ? "Camera"
      : obj.components.mesh ? "StaticMesh"
                            : "Actor");
  row("Actor", "Id",
      detail53::hex128(obj.id.high, obj.id.low));
  row("Actor", "Hidden", obj.hidden ? "true" : "false");
  row("Actor", "Locked", obj.locked ? "true" : "false");
  row("Transform", "Location",
      detail53::fmt_vec3(obj.transform.position));
  {
    const Quat& q = obj.transform.rotation;
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%.4g,%.4g,%.4g,%.4g",
                  static_cast<double>(q.x),
                  static_cast<double>(q.y),
                  static_cast<double>(q.z),
                  static_cast<double>(q.w));
    row("Transform", "RotationQuat", buf);
  }
  row("Transform", "Scale",
      detail53::fmt_vec3(obj.transform.scale));
  if (obj.components.mesh)
    row("Mesh", "Asset",
        detail53::hex128(obj.components.mesh->asset.high,
                         obj.components.mesh->asset.low));
  if (obj.components.material) {
    const MaterialComponent& m = *obj.components.material;
    row("Material", "Asset",
        detail53::hex128(m.asset.high, m.asset.low));
    const float c[4] = {m.base_color.x, m.base_color.y,
                        m.base_color.z, m.base_color.w};
    row("Material", "BaseColor", shell::fmt_vec(c, 4));
    row("Material", "Metallic", detail53::fmt_float(m.metallic));
    row("Material", "Roughness",
        detail53::fmt_float(m.roughness));
    row("Material", "Emissive", detail53::fmt_vec3(m.emissive));
  }
  if (obj.components.camera) {
    const CameraComponent& c = *obj.components.camera;
    row("Camera", "FovYDegrees",
        detail53::fmt_float(c.fov_y_degrees));
    row("Camera", "NearPlane",
        detail53::fmt_float(c.near_plane));
    row("Camera", "FarPlane", detail53::fmt_float(c.far_plane));
  }
  return out;
}

// One component only. Absent component / unknown
// component name are named refusals.
inline ExtractResult extract_component(
    const SceneObject& obj, const std::string& component) {
  static const char* kKnown[] = {"Actor", "Transform", "Mesh",
                                 "Material", "Camera"};
  bool known = false;
  for (const char* k : kKnown) known = known || component == k;
  if (!known) {
    ExtractResult out;
    out.error = "DetailsUnknownComponent:component=" + component;
    return out;
  }
  const bool present =
      component == "Actor" || component == "Transform" ||
      (component == "Mesh" && obj.components.mesh.has_value()) ||
      (component == "Material" &&
       obj.components.material.has_value()) ||
      (component == "Camera" &&
       obj.components.camera.has_value());
  if (!present) {
    ExtractResult out;
    out.error = "DetailsComponentAbsent:component=" + component +
                ":object=" + obj.name;
    return out;
  }
  ExtractResult all = extract_details(obj);
  ExtractResult out;
  for (const PropertyRow& r : all.rows)
    if (r.category == component) out.rows.push_back(r);
  return out;
}

// Typed edit validation against the reflection table:
// unknown field, read-only (incl. locked), type shape,
// then numeric range. "" means the edit may be applied
// (through the command stack, not here).
inline std::string validate_field_edit(
    const FieldRegistry& reg, const std::string& component,
    const std::string& field, const std::string& value,
    bool object_locked = false) {
  const FieldDesc* d = reg.find(component, field);
  if (d == nullptr)
    return "DetailsUnknownField:field=" + component + "." +
           field;
  if (object_locked)
    return "DetailsObjectLocked:field=" + component + "." +
           field;
  if (d->read_only)
    return "DetailsFieldReadOnly:field=" + component + "." +
           field;
  PropertyRow probe;
  probe.category = component;
  probe.name = field;
  probe.type = d->type;
  probe.editable = true;
  const std::string shape =
      shell::validate_property_edit(probe, value);
  if (!shape.empty())
    return "DetailsFieldTypeInvalid:field=" + component + "." +
           field + ":" + shape + ":value=" + value;
  if (d->has_range &&
      (d->type == PropertyType::Float ||
       d->type == PropertyType::Int)) {
    const double v = std::strtod(value.c_str(), nullptr);
    const bool in = d->range_exclusive
                        ? (v > d->range_lo && v < d->range_hi)
                        : (v >= d->range_lo && v <= d->range_hi);
    if (!in)
      return "DetailsFieldOutOfRange:field=" + component +
             "." + field + ":value=" + value + ":range=" +
             detail53::fmt_float(d->range_lo) + ".." +
             detail53::fmt_float(d->range_hi) +
             (d->range_exclusive ? ":exclusive" : "");
  }
  return "";
}

// Cross-field rules over extracted rows (camera planes).
inline std::string validate_extracted_rows(
    const std::vector<PropertyRow>& rows) {
  std::optional<double> near_plane, far_plane;
  for (const PropertyRow& r : rows) {
    if (r.category == "Camera" && r.name == "NearPlane")
      near_plane = std::strtod(r.value.c_str(), nullptr);
    if (r.category == "Camera" && r.name == "FarPlane")
      far_plane = std::strtod(r.value.c_str(), nullptr);
  }
  if (near_plane && far_plane && !(*far_plane > *near_plane))
    return "DetailsCameraPlanesInvalid:near=" +
           std::to_string(*near_plane) +
           ":far=" + std::to_string(*far_plane) +
           ":expected=far>near";
  return "";
}

}  // namespace wf::editor::details53
