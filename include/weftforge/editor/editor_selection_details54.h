#pragma once

// Shuttleforge editor step 4 (fifty-fourth cut, 2026-12-26):
// Outliner selection -> Details linkage, data layer. A
// selection change refreshes the Details field set through
// the step-3 extractor (details53): single selection shows
// that object's field rows, multi-selection shows the
// common category.field intersection with differing values
// marked "<mixed>" and read-only, empty selection shows no
// rows. Staleness is named, never silent: a selected id
// that no longer exists in the document snapshot, a
// document revision newer than the one the rows were built
// from, or rows read after a selection change that was not
// refreshed all refuse by name. Header-only; the document
// snapshot is caller-owned (no EditorDocument linkage).

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "weftforge/editor/document.h"
#include "weftforge/editor/editor_details_extract53.h"
#include "weftforge/editor/editor_shell.h"

namespace wf::editor::selection54 {

inline constexpr bool kRealWindowVerified = false;
inline const char* kMixedValue = "<mixed>";

// Selection as the Outliner reports it. version bumps on
// every change so Details can tell "same selection" from
// "changed but not yet refreshed".
struct SelectionState {
  std::vector<ObjectId> ids;  // Outliner order, deduped
  std::uint64_t version = 0;
  bool empty() const { return ids.empty(); }
  std::size_t size() const { return ids.size(); }
  bool contains(ObjectId id) const {
    for (ObjectId o : ids)
      if (o == id) return true;
    return false;
  }
};

// Apply an Outliner click. Duplicate ids in the incoming
// set are refused by name (Outliner bug, not user input);
// an unchanged set does not bump the version.
inline std::string set_selection(SelectionState& sel,
                                 std::vector<ObjectId> ids) {
  for (std::size_t i = 0; i < ids.size(); ++i)
    for (std::size_t j = i + 1; j < ids.size(); ++j)
      if (ids[i] == ids[j])
        return "SelectionDuplicateId:index=" +
               std::to_string(j);
  bool same = ids.size() == sel.ids.size();
  if (same)
    for (std::size_t i = 0; i < ids.size(); ++i)
      same = same && ids[i] == sel.ids[i];
  if (same) return "";
  sel.ids = std::move(ids);
  ++sel.version;
  return "";
}

inline std::string clear_selection(SelectionState& sel) {
  return set_selection(sel, {});
}

struct DetailsRefresh {
  std::string error;  // "" when rows are current
  std::vector<shell::PropertyRow> rows;
  std::uint64_t selection_version = 0;
  std::uint64_t document_revision = 0;
  std::size_t selected_count = 0;
  std::string primary_name;  // first selected object
  bool mixed_values = false;
  bool ok() const { return error.empty(); }
};

// Binds Details rows to (selection version, document
// revision). refresh() rebuilds rows; check_current()
// names why already-built rows may no longer be shown.
class SelectionDetailsLink {
 public:
  // Rebuild Details rows for the selection against the
  // document snapshot at document_revision. A selected id
  // missing from the snapshot is a stale selection: named
  // refusal, previous rows dropped (never shown as if the
  // object still existed).
  DetailsRefresh refresh(
      const SelectionState& sel,
      const std::map<ObjectId, SceneObject>& objects,
      std::uint64_t document_revision) {
    DetailsRefresh out;
    out.selection_version = sel.version;
    out.document_revision = document_revision;
    out.selected_count = sel.size();
    std::vector<const SceneObject*> picked;
    for (ObjectId id : sel.ids) {
      const auto it = objects.find(id);
      if (it == objects.end()) {
        out.error =
            "SelectionStaleObjectDeleted:selection_version=" +
            std::to_string(sel.version) +
            ":document_revision=" +
            std::to_string(document_revision);
        rows_.clear();
        bound_ = false;
        return out;
      }
      picked.push_back(&it->second);
    }
    if (picked.empty()) {
      out.rows.clear();
    } else if (picked.size() == 1) {
      out.primary_name = picked[0]->name;
      out.rows = details53::extract_details(*picked[0]).rows;
    } else {
      out.primary_name = picked[0]->name;
      out.rows = common_rows(picked, &out.mixed_values);
    }
    const std::string cross =
        details53::validate_extracted_rows(out.rows);
    if (!cross.empty()) {
      out.error = cross;
      rows_.clear();
      bound_ = false;
      return out;
    }
    rows_ = out.rows;
    bound_selection_version_ = sel.version;
    bound_document_revision_ = document_revision;
    bound_ = true;
    ++refresh_count_;
    return out;
  }

  // "" when the bound rows still describe the current
  // selection at the current document revision.
  std::string check_current(
      const SelectionState& sel,
      std::uint64_t document_revision) const {
    if (!bound_)
      return "DetailsNotRefreshed:selection_version=" +
             std::to_string(sel.version);
    if (sel.version != bound_selection_version_)
      return "DetailsStaleSelectionChanged:bound_version=" +
             std::to_string(bound_selection_version_) +
             ":selection_version=" +
             std::to_string(sel.version) +
             ":refresh_required";
    if (document_revision != bound_document_revision_)
      return "DetailsStaleDocumentChanged:bound_revision=" +
             std::to_string(bound_document_revision_) +
             ":document_revision=" +
             std::to_string(document_revision) +
             ":refresh_required";
    return "";
  }

  bool bound() const { return bound_; }
  const std::vector<shell::PropertyRow>& rows() const {
    return rows_;
  }
  std::uint64_t refresh_count() const { return refresh_count_; }

 private:
  // Intersection of category.name across all picked
  // objects, in the first object's row order. A field
  // whose value differs anywhere is "<mixed>" and
  // read-only (batch edit is a command-stack feature,
  // not faked here); locked anywhere also read-only.
  static std::vector<shell::PropertyRow> common_rows(
      const std::vector<const SceneObject*>& picked,
      bool* mixed_out) {
    std::vector<std::vector<shell::PropertyRow>> all;
    for (const SceneObject* o : picked)
      all.push_back(details53::extract_details(*o).rows);
    std::vector<shell::PropertyRow> out;
    bool mixed = false;
    for (const shell::PropertyRow& first : all[0]) {
      bool everywhere = true;
      bool same_value = true;
      bool editable = first.editable;
      for (std::size_t k = 1; k < all.size(); ++k) {
        const shell::PropertyRow* hit = nullptr;
        for (const shell::PropertyRow& r : all[k])
          if (r.category == first.category &&
              r.name == first.name)
            hit = &r;
        if (hit == nullptr) {
          everywhere = false;
          break;
        }
        same_value = same_value && hit->value == first.value;
        editable = editable && hit->editable;
      }
      if (!everywhere) continue;
      shell::PropertyRow row = first;
      if (!same_value) {
        row.value = kMixedValue;
        row.editable = false;
        mixed = true;
      } else {
        row.editable = editable;
      }
      out.push_back(std::move(row));
    }
    if (mixed_out != nullptr) *mixed_out = mixed;
    return out;
  }

  std::vector<shell::PropertyRow> rows_;
  std::uint64_t bound_selection_version_ = 0;
  std::uint64_t bound_document_revision_ = 0;
  std::uint64_t refresh_count_ = 0;
  bool bound_ = false;
};

}  // namespace wf::editor::selection54
