#pragma once

// Shuttleforge editor, 136th cut B group
// (2026-12-27): prefab instance override diff
// visualisation / revert data layer, over the
// 59th-cut prefab59 library and mounted as a
// section of the existing Prefab panel
// (panels84 draw_prefab, already live in
// EditorApp). Registration verdict: a section,
// not a panel -- nothing registers, the app
// registry stays at 68 panels, the i18n app
// table stays 114 entries and the palette
// catalog is unchanged. The section copy is
// English only, matching the existing Prefab
// panel copy, so no authored CJK is drawn and
// the CJK merge count stays 359: ripple zero.
//
// What prefab59 already had: set_override /
// revert_override / revert_node / revert_all
// as bare map edits (revert of a field that
// was not overridden silently returned false),
// and the panel listed override values only,
// never the base value they differ from. This
// cut adds, without changing prefab59:
//
//   1. Diff list (diff136): every overridden
//      field as one row with base value vs
//      override value, kind, source prefab /
//      node and nesting depth, in expansion
//      order. Overrides whose node or property
//      no longer exists in the current
//      expansion (definition changed under the
//      instance), whose kind no longer matches
//      the base, or that have become equal to
//      the base are rows too, named by state
//      (DanglingNode / DanglingProperty /
//      KindMismatch / RedundantEqual), never
//      silently dropped. include_clean lists
//      every field, clean ones included.
//      A prefab that no longer expands is a
//      named error with no invented rows.
//   2. Revert transactions: single field, one
//      node, whole instance and an explicit
//      batch of fields. Each validates first
//      and commits a candidate copy only when
//      the postcondition holds (exactly the
//      named overrides gone, the rest byte-
//      identical), so a refusal leaves the
//      instance untouched. Reverting what is
//      not overridden, an empty batch, a
//      duplicate batch entry and revert-all on
//      a clean instance are named refusals,
//      not silent no-ops. Dangling overrides
//      stay revertible: removal cannot corrupt
//      the instance, and the receipt records
//      what was removed.
//   3. Receipts: every revert returns the
//      removed (path, property, value)
//      entries; restore136 re-applies a receipt
//      transactionally through prefab59
//      set_override validation, refusing by
//      name when a field is already overridden
//      again or the value has become redundant
//      against a changed base. This is the
//      undo shape for a revert; no history
//      stack is kept here.
//   4. Section render (render_section136):
//      the diff rows with a per-field Revert
//      button and a Revert All Overrides
//      button, drawn inside the Prefab panel
//      under the selected instance. On a diff
//      error (e.g. prefab removed) the named
//      error stands and Revert All stays
//      available as override cleanup.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the whole-window evidence
// mirrors the editor chrome around the real
// section, it is not a captured EditorApp
// frame. Scene instantiation stays refused in
// panels84 (instantiated=false); applying an
// override diff to a live scene, prefab
// variant inheritance and per-field apply-to-
// prefab are not done. A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <cstddef>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_prefab59.h"

namespace wf::editor::prefab136 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kSceneInstantiationVerified =
    prefab59::kSceneInstantiationVerified;
// Mounted by this cut as a section of the
// existing Prefab panel (panels84 draw_prefab).
inline constexpr bool kEditorAppMounted = true;
// A section, not a panel: no registry entry,
// count stays 68.
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInPrefabPanel = true;
inline constexpr std::size_t kAppPanelCount136 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Prefab136:") + name + ":" + ctx;
}
inline std::string field_ctx(
    const prefab59::PrefabInstance& instance,
    const std::string& path,
    const std::string& property) {
  return "instance=" + instance.instance_id +
         ":path=" + path + ":property=" + property;
}
}  // namespace detail

// ---- Diff list ------------------------------------

enum class DiffState136 {
  Overridden,       // override differs from base
  Clean,            // no override (include_clean)
  RedundantEqual,   // override now equals base
  DanglingNode,     // node path gone from expansion
  DanglingProperty, // property gone from its node
  KindMismatch,     // base kind changed under it
};

inline const char* diff_state_name136(DiffState136 state) {
  switch (state) {
    case DiffState136::Overridden: return "overridden";
    case DiffState136::Clean: return "clean";
    case DiffState136::RedundantEqual:
      return "redundant_equal";
    case DiffState136::DanglingNode:
      return "dangling_node";
    case DiffState136::DanglingProperty:
      return "dangling_property";
    case DiffState136::KindMismatch:
      return "kind_mismatch";
  }
  return "unknown";
}

struct DiffRow136 {
  std::string path;
  std::string property;
  DiffState136 state = DiffState136::Clean;
  bool has_base = false;
  prefab59::PropValue base_value;
  bool has_override = false;
  prefab59::PropValue override_value;
  std::string source_prefab;  // empty when dangling
  std::string source_node;
  std::size_t depth = 0;
  bool dangling() const {
    return state == DiffState136::DanglingNode ||
           state == DiffState136::DanglingProperty ||
           state == DiffState136::KindMismatch;
  }
};

struct Diff136 {
  std::string error;  // named, rows empty on error
  std::string instance_id;
  std::string prefab_id;
  std::vector<DiffRow136> rows;
  std::size_t total_fields = 0;    // expanded fields
  std::size_t overridden_fields = 0;
  std::size_t clean_fields = 0;
  std::size_t redundant_fields = 0;
  std::size_t dangling_fields = 0;
  bool ok() const { return error.empty(); }
};

// Base-vs-override diff of one instance against
// the prefab's current expansion. Rows follow
// expansion order (node order, then property
// name); dangling rows follow, in override-map
// order (path, then property).
inline Diff136 diff136(const prefab59::PrefabLibrary& library,
                       const prefab59::PrefabInstance& instance,
                       bool include_clean = false) {
  Diff136 out;
  out.instance_id = instance.instance_id;
  out.prefab_id = instance.prefab_id;
  const prefab59::ExpandResult base =
      library.expand(instance.prefab_id);
  if (!base.ok()) {
    out.error = detail::err(
        "BaseUnavailable",
        "instance=" + instance.instance_id +
            ":prefab=" + instance.prefab_id +
            ":cause=" + base.error);
    return out;
  }
  std::set<std::pair<std::string, std::string>> matched;
  for (const prefab59::ExpandedNode& node : base.nodes) {
    for (const auto& entry : node.properties) {
      ++out.total_fields;
      DiffRow136 row;
      row.path = node.path;
      row.property = entry.first;
      row.has_base = true;
      row.base_value = entry.second;
      row.source_prefab = node.source_prefab;
      row.source_node = node.source_node;
      row.depth = node.depth;
      const auto node_it = instance.overrides.find(node.path);
      const auto prop_it =
          node_it == instance.overrides.end()
              ? std::map<std::string,
                         prefab59::PropValue>::const_iterator()
              : node_it->second.find(entry.first);
      const bool has_override =
          node_it != instance.overrides.end() &&
          prop_it != node_it->second.end();
      if (!has_override) {
        row.state = DiffState136::Clean;
        ++out.clean_fields;
        if (include_clean) out.rows.push_back(row);
        continue;
      }
      matched.insert(
          std::make_pair(node.path, entry.first));
      row.has_override = true;
      row.override_value = prop_it->second;
      if (prop_it->second.kind != entry.second.kind) {
        row.state = DiffState136::KindMismatch;
        ++out.dangling_fields;
      } else if (prop_it->second == entry.second) {
        row.state = DiffState136::RedundantEqual;
        ++out.redundant_fields;
      } else {
        row.state = DiffState136::Overridden;
        ++out.overridden_fields;
      }
      out.rows.push_back(row);
    }
  }
  for (const auto& node_entry : instance.overrides) {
    const prefab59::ExpandedNode* node =
        base.find(node_entry.first);
    for (const auto& prop_entry : node_entry.second) {
      if (matched.count(std::make_pair(node_entry.first,
                                       prop_entry.first)) != 0)
        continue;
      DiffRow136 row;
      row.path = node_entry.first;
      row.property = prop_entry.first;
      row.has_override = true;
      row.override_value = prop_entry.second;
      row.state = node == nullptr
                      ? DiffState136::DanglingNode
                      : DiffState136::DanglingProperty;
      if (node != nullptr) {
        row.source_prefab = node->source_prefab;
        row.source_node = node->source_node;
        row.depth = node->depth;
      }
      ++out.dangling_fields;
      out.rows.push_back(row);
    }
  }
  return out;
}

inline std::string format_value136(
    const prefab59::PropValue& value) {
  switch (value.kind) {
    case prefab59::PropValue::Kind::Number: {
      char buf[64];
      std::snprintf(buf, sizeof(buf), "%.6g", value.number);
      return buf;
    }
    case prefab59::PropValue::Kind::Bool:
      return value.boolean ? "true" : "false";
    case prefab59::PropValue::Kind::Text: {
      std::string out = "\"";
      for (char c : value.text) {
        if (out.size() > 48) {
          out += "...";
          break;
        }
        if (c == '"' || c == '\\') out += '\\';
        if (c == '\n') {
          out += "\\n";
        } else {
          out += c;
        }
      }
      out += "\"";
      return out;
    }
  }
  return "?";
}

// One diff row as a single line, base vs override.
inline std::string row_text136(const DiffRow136& row) {
  std::string out = row.path + "." + row.property + " [";
  out += prefab59::prop_kind_name(
      row.has_override ? row.override_value.kind
                       : row.base_value.kind);
  out += "] ";
  out += row.has_base ? format_value136(row.base_value)
                      : "(no base)";
  out += " -> ";
  out += row.has_override
             ? format_value136(row.override_value)
             : "(clean)";
  if (row.state != DiffState136::Overridden &&
      row.state != DiffState136::Clean) {
    out += " (";
    out += diff_state_name136(row.state);
    out += ")";
  }
  return out;
}

inline std::string describe136(const Diff136& diff) {
  char buffer[512];
  std::snprintf(
      buffer, sizeof(buffer),
      "prefab136 instance=%s prefab=%s fields=%zu "
      "overridden=%zu clean=%zu redundant=%zu "
      "dangling=%zu registry=68 panel=0 mounted=1 "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu=NOT_VERIFIED scene_instantiation=NOT_VERIFIED",
      diff.instance_id.c_str(), diff.prefab_id.c_str(),
      diff.total_fields, diff.overridden_fields,
      diff.clean_fields, diff.redundant_fields,
      diff.dangling_fields);
  std::string out = buffer;
  if (!diff.error.empty()) out += " error=" + diff.error;
  return out;
}

// ---- Revert transactions --------------------------

struct FieldRef136 {
  std::string path;
  std::string property;
};

struct RevertedEntry136 {
  std::string path;
  std::string property;
  prefab59::PropValue value;
};

struct RevertReceipt136 {
  std::string scope;  // field / node / instance / batch
  std::string instance_id;
  std::vector<RevertedEntry136> entries;
  std::size_t remaining_overrides = 0;
};

// Shared commit: candidate must differ from the
// original by exactly the receipt entries.
inline std::string commit_revert136(
    prefab59::PrefabInstance* instance,
    prefab59::PrefabInstance candidate,
    RevertReceipt136 receipt, RevertReceipt136* out) {
  if (candidate.override_count() +
          receipt.entries.size() !=
      instance->override_count())
    return detail::err(
        "RevertPostconditionRefused",
        "instance=" + instance->instance_id +
            ":scope=" + receipt.scope + ":unchanged=true");
  for (const RevertedEntry136& entry : receipt.entries)
    if (candidate.is_overridden(entry.path, entry.property))
      return detail::err(
          "RevertPostconditionRefused",
          detail::field_ctx(*instance, entry.path,
                            entry.property) +
              ":unchanged=true");
  receipt.remaining_overrides = candidate.override_count();
  *instance = std::move(candidate);
  if (out != nullptr) *out = receipt;
  return "";
}

inline std::string revert_field136(
    prefab59::PrefabInstance* instance,
    const std::string& path, const std::string& property,
    RevertReceipt136* receipt = nullptr) {
  if (instance == nullptr)
    return detail::err("NullInstance", "revert_field");
  const auto node_it = instance->overrides.find(path);
  if (node_it == instance->overrides.end() ||
      node_it->second.count(property) == 0)
    return detail::err(
        "FieldNotOverridden",
        detail::field_ctx(*instance, path, property) +
            ":unchanged=true");
  prefab59::PrefabInstance candidate = *instance;
  RevertReceipt136 made;
  made.scope = "field";
  made.instance_id = instance->instance_id;
  RevertedEntry136 entry;
  entry.path = path;
  entry.property = property;
  entry.value = node_it->second.at(property);
  made.entries.push_back(entry);
  candidate.overrides[path].erase(property);
  if (candidate.overrides[path].empty())
    candidate.overrides.erase(path);
  return commit_revert136(instance, std::move(candidate),
                          std::move(made), receipt);
}

inline std::string revert_node136(
    prefab59::PrefabInstance* instance,
    const std::string& path,
    RevertReceipt136* receipt = nullptr) {
  if (instance == nullptr)
    return detail::err("NullInstance", "revert_node");
  const auto node_it = instance->overrides.find(path);
  if (node_it == instance->overrides.end() ||
      node_it->second.empty())
    return detail::err("NodeNotOverridden",
                       "instance=" + instance->instance_id +
                           ":path=" + path +
                           ":unchanged=true");
  prefab59::PrefabInstance candidate = *instance;
  RevertReceipt136 made;
  made.scope = "node";
  made.instance_id = instance->instance_id;
  for (const auto& prop_entry : node_it->second) {
    RevertedEntry136 entry;
    entry.path = path;
    entry.property = prop_entry.first;
    entry.value = prop_entry.second;
    made.entries.push_back(entry);
  }
  candidate.overrides.erase(path);
  return commit_revert136(instance, std::move(candidate),
                          std::move(made), receipt);
}

inline std::string revert_all136(
    prefab59::PrefabInstance* instance,
    RevertReceipt136* receipt = nullptr) {
  if (instance == nullptr)
    return detail::err("NullInstance", "revert_all");
  if (instance->override_count() == 0)
    return detail::err("NoOverridesToRevert",
                       "instance=" + instance->instance_id +
                           ":unchanged=true");
  prefab59::PrefabInstance candidate = *instance;
  RevertReceipt136 made;
  made.scope = "instance";
  made.instance_id = instance->instance_id;
  for (const auto& node_entry : instance->overrides)
    for (const auto& prop_entry : node_entry.second) {
      RevertedEntry136 entry;
      entry.path = node_entry.first;
      entry.property = prop_entry.first;
      entry.value = prop_entry.second;
      made.entries.push_back(entry);
    }
  candidate.overrides.clear();
  return commit_revert136(instance, std::move(candidate),
                          std::move(made), receipt);
}

// All-or-nothing batch: every field validated
// before anything moves; one refusal (missing
// field, duplicate entry, empty batch) leaves
// the instance byte-identical.
inline std::string revert_batch136(
    prefab59::PrefabInstance* instance,
    const std::vector<FieldRef136>& fields,
    RevertReceipt136* receipt = nullptr) {
  if (instance == nullptr)
    return detail::err("NullInstance", "revert_batch");
  if (fields.empty())
    return detail::err("EmptyBatchRefused",
                       "instance=" + instance->instance_id +
                           ":unchanged=true");
  std::set<std::pair<std::string, std::string>> seen;
  for (const FieldRef136& field : fields) {
    if (!seen.insert(std::make_pair(field.path,
                                    field.property))
             .second)
      return detail::err(
          "DuplicateBatchField",
          detail::field_ctx(*instance, field.path,
                            field.property) +
              ":unchanged=true");
    if (!instance->is_overridden(field.path, field.property))
      return detail::err(
          "FieldNotOverridden",
          detail::field_ctx(*instance, field.path,
                            field.property) +
              ":unchanged=true");
  }
  prefab59::PrefabInstance candidate = *instance;
  RevertReceipt136 made;
  made.scope = "batch";
  made.instance_id = instance->instance_id;
  for (const FieldRef136& field : fields) {
    RevertedEntry136 entry;
    entry.path = field.path;
    entry.property = field.property;
    entry.value =
        instance->overrides.at(field.path).at(field.property);
    made.entries.push_back(entry);
    candidate.overrides[field.path].erase(field.property);
    if (candidate.overrides[field.path].empty())
      candidate.overrides.erase(field.path);
  }
  return commit_revert136(instance, std::move(candidate),
                          std::move(made), receipt);
}

// Re-apply a revert receipt (the undo shape),
// transactionally through prefab59 validation:
// already-overridden fields, values that have
// become redundant against a changed base and
// dangling targets refuse by name with the
// instance untouched.
inline std::string restore136(
    const prefab59::PrefabLibrary& library,
    prefab59::PrefabInstance* instance,
    const RevertReceipt136& receipt,
    std::size_t* restored = nullptr) {
  if (instance == nullptr)
    return detail::err("NullInstance", "restore");
  if (receipt.entries.empty())
    return detail::err("EmptyReceiptRefused",
                       "instance=" + instance->instance_id +
                           ":unchanged=true");
  if (receipt.instance_id != instance->instance_id)
    return detail::err(
        "ReceiptInstanceMismatch",
        "receipt_instance=" + receipt.instance_id +
            ":instance=" + instance->instance_id +
            ":unchanged=true");
  prefab59::PrefabInstance candidate = *instance;
  for (const RevertedEntry136& entry : receipt.entries) {
    if (candidate.is_overridden(entry.path, entry.property))
      return detail::err(
          "RestoreAlreadyOverridden",
          detail::field_ctx(*instance, entry.path,
                            entry.property) +
              ":unchanged=true");
    const std::string error = library.set_override(
        &candidate, entry.path, entry.property, entry.value);
    if (!error.empty())
      return detail::err(
          "RestoreRefused",
          detail::field_ctx(*instance, entry.path,
                            entry.property) +
              ":cause=" + error + ":unchanged=true");
    if (!candidate.is_overridden(entry.path, entry.property))
      return detail::err(
          "RestoreRedundantAgainstBase",
          detail::field_ctx(*instance, entry.path,
                            entry.property) +
              ":unchanged=true");
  }
  *instance = std::move(candidate);
  if (restored != nullptr) *restored = receipt.entries.size();
  return "";
}

// ---- Section render -------------------------------
// Drawn inside the existing Prefab panel window
// (no Begin/End here), under the selected
// instance. English copy, matching the panel.

struct SectionState136 {
  std::string last_error;
  std::string last_status;
  RevertReceipt136 last_receipt;
  bool has_receipt = false;
};

struct RowProbe136 {
  std::string path;
  std::string property;
  float revert_x0 = 0.0f;
  float revert_y0 = 0.0f;
  float revert_x1 = 0.0f;
  float revert_y1 = 0.0f;
};

struct Probe136 {
  bool drawn = false;
  std::vector<RowProbe136> rows;
  float revert_all_x0 = 0.0f;
  float revert_all_y0 = 0.0f;
  float revert_all_x1 = 0.0f;
  float revert_all_y1 = 0.0f;
  std::string title;
  std::string footer;
};

struct SectionResult136 {
  std::string error;
  std::size_t diff_rows_shown = 0;
  std::size_t dangling_shown = 0;
  bool reverted_this_frame = false;
};

namespace detail {
inline void record_rect136(float* x0, float* y0, float* x1,
                           float* y1) {
  const ImVec2 rect_min = ImGui::GetItemRectMin();
  const ImVec2 rect_max = ImGui::GetItemRectMax();
  *x0 = rect_min.x;
  *y0 = rect_min.y;
  *x1 = rect_max.x;
  *y1 = rect_max.y;
}
inline void apply_revert136(SectionState136* state,
                            SectionResult136* result,
                            const std::string& error,
                            const RevertReceipt136& receipt) {
  if (!error.empty()) {
    state->last_error = error;
    state->last_status.clear();
    return;
  }
  state->last_error.clear();
  state->last_receipt = receipt;
  state->has_receipt = true;
  state->last_status =
      "Reverted " + std::to_string(receipt.entries.size()) +
      " override(s), scope=" + receipt.scope +
      ", remaining=" +
      std::to_string(receipt.remaining_overrides);
  result->reverted_this_frame = true;
}
}  // namespace detail

inline SectionResult136 render_section136(
    const prefab59::PrefabLibrary& library,
    prefab59::PrefabInstance* instance,
    SectionState136* state, Probe136* probe = nullptr) {
  SectionResult136 result;
  Probe136 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe136();
  if (instance == nullptr || state == nullptr) {
    result.error = detail::err("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Instance override diff";
  const Diff136 diff = diff136(library, *instance);
  ImGui::Separator();
  ImGui::TextUnformatted("Instance override diff");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(%s of %s; base -> override; real window "
      "NOT_VERIFIED)",
      instance->instance_id.c_str(),
      instance->prefab_id.c_str());
  if (!diff.ok()) {
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                       "%s", diff.error.c_str());
    ImGui::TextDisabled(
        "Overrides on record: %zu (revert-all below "
        "cleans them up)",
        instance->override_count());
  } else if (diff.rows.empty()) {
    ImGui::TextDisabled(
        "No overrides -- instance matches the prefab "
        "base exactly (%zu fields clean)",
        diff.clean_fields);
  } else {
    for (const DiffRow136& row : diff.rows) {
      ImGui::PushID((row.path + "." + row.property).c_str());
      const std::string text = row_text136(row);
      if (row.dangling() ||
          row.state == DiffState136::RedundantEqual) {
        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.4f, 1.0f),
                           "  %s", text.c_str());
        ++result.dangling_shown;
      } else {
        ImGui::Text("  %s", text.c_str());
      }
      ImGui::SameLine();
      const bool clicked = ImGui::SmallButton("Revert");
      RowProbe136 row_probe;
      row_probe.path = row.path;
      row_probe.property = row.property;
      detail::record_rect136(&row_probe.revert_x0,
                             &row_probe.revert_y0,
                             &row_probe.revert_x1,
                             &row_probe.revert_y1);
      probe->rows.push_back(row_probe);
      if (clicked) {
        RevertReceipt136 receipt;
        const std::string error = revert_field136(
            instance, row.path, row.property, &receipt);
        detail::apply_revert136(state, &result, error,
                                receipt);
      }
      if (row.has_base && !row.source_prefab.empty())
        ImGui::TextDisabled(
            "    source %s/%s depth=%zu",
            row.source_prefab.c_str(),
            row.source_node.c_str(), row.depth);
      ++result.diff_rows_shown;
      ImGui::PopID();
    }
    ImGui::TextDisabled(
        "%zu overridden, %zu clean, %zu redundant, "
        "%zu dangling of %zu fields",
        diff.overridden_fields, diff.clean_fields,
        diff.redundant_fields, diff.dangling_fields,
        diff.total_fields);
  }
  if (instance->override_count() > 0) {
    const bool clicked =
        ImGui::SmallButton("Revert All Overrides (diff)");
    detail::record_rect136(&probe->revert_all_x0,
                           &probe->revert_all_y0,
                           &probe->revert_all_x1,
                           &probe->revert_all_y1);
    if (clicked) {
      RevertReceipt136 receipt;
      const std::string error =
          revert_all136(instance, &receipt);
      detail::apply_revert136(state, &result, error, receipt);
    }
    if (state->has_receipt) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Restore Last Revert")) {
        std::size_t restored = 0;
        const std::string error = restore136(
            library, instance, state->last_receipt, &restored);
        if (!error.empty()) {
          state->last_error = error;
          state->last_status.clear();
        } else {
          state->last_error.clear();
          state->has_receipt = false;
          state->last_status =
              "Restored " + std::to_string(restored) +
              " override(s)";
        }
      }
    }
  }
  if (!state->last_error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f),
                       "%s", state->last_error.c_str());
  if (!state->last_status.empty())
    ImGui::TextDisabled("%s", state->last_status.c_str());
  probe->footer = describe136(diff);
  ImGui::TextDisabled("%s", probe->footer.c_str());
  return result;
}

}  // namespace wf::editor::prefab136
