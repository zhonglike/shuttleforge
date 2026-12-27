#pragma once

// Shuttleforge editor, 134th cut B group
// (2026-12-27): entity layers / visibility
// groups -- the data layer plus a headless
// section render function for the existing
// Hierarchy panel. Entities are grouped into
// named, ordered layers; a hidden layer's
// entities are invisible and unselectable, a
// locked layer's entities are uneditable.
//
//   1. Model: an ordered layer list (vector
//      order is the layer order, index 0 first)
//      plus an assignment map ObjectId ->
//      LayerId, so an entity belongs to exactly
//      one layer by construction. The default
//      (ungrouped) layer always exists with id
//      kDefaultLayerId134 and the fixed name
//      "Default"; it cannot be deleted or
//      renamed, and entities with no assignment
//      entry belong to it (assignments to the
//      default layer are stored as no entry, the
//      canonical form). Deleting a layer returns
//      its entities to the default layer.
//      Capacity kCapacity134 (64) layers
//      including the default. Layer names are
//      unique, trimmed, valid UTF-8, at most
//      kMaxNameBytes134 bytes.
//   2. Visibility / lock semantics, combined
//      with the entity's own SceneObject
//      hidden / locked flags through
//      EntityRef134 (entities_from_document134
//      snapshots a live EditorDocument in
//      traversal order): effective visibility
//      is entity-visible AND layer-visible.
//      Selection guard: a hidden entity or an
//      entity in a hidden layer refuses by name
//      (locked entities stay selectable, the
//      129th-cut rule). Edit guard: a locked
//      entity or an entity in a locked layer
//      refuses by name. Hiding a layer prunes
//      its entities out of a host selection set
//      in the same transaction. Lock guards
//      content edits: renaming, deleting or
//      reordering a locked layer, assigning an
//      entity into a locked layer and moving
//      an entity out of a locked layer all
//      refuse by name and change nothing.
//      Toggling a layer's own visible / locked
//      flags is always allowed (otherwise a
//      locked layer could never be unlocked),
//      and reordering other layers around a
//      locked one is list arrangement, not a
//      content edit of the locked layer.
//   3. Order: move_layer134 / move_layer_by134
//      reorder the list; sorted_entities134 is
//      a stable sort of host entities by layer
//      index (input order kept inside a layer)
//      and visible_entities134 is that order
//      filtered to effectively visible entities
//      (the viewport draw list shape).
//   4. Transactions: every mutation validates
//      a candidate state whole before commit,
//      so a refusal is named (Layers134:...) and
//      leaves layers, assignments and the
//      selected layer untouched; only the
//      status string and refusal counter record
//      it. assign_many134 is all-or-nothing.
//      Entity existence is the host's to know:
//      assignments for entities the host no
//      longer lists are removed by
//      prune_assignments134, and stale or
//      unselectable selection entries by
//      prune_selection134.
//   5. Serialization: a strict canonical line
//      format (serialize134 / parse134) with
//      exact field set and order, canonical
//      numbers and escapes, count checks, a
//      named version mismatch, and whole-state
//      validation; a refused parse leaves the
//      output untouched and a round trip is
//      byte-exact. Counters / status / the
//      rename buffer are session state and are
//      not serialized. No file IO is wired in
//      this cut: the text form is the contract
//      a later persistence sibling would store.
//   6. Registration verdict: a section of the
//      existing Hierarchy panel, not a new
//      panel, so nothing registers: the app
//      registry stays at 68 panels, the i18n
//      app table stays 114 entries and the
//      palette catalog is unchanged. CJK
//      ripple, counted honestly: the zh copy
//      is composed only from glyphs already in
//      the merged atlas set (the layer word is
//      rendered as the object-group wording
//      because the usual layer glyph is not in
//      the merge set), so no authored-copy list
//      is added to i18n106, editor_cjk112.h is
//      untouched and the merge count stays 359.
//      Drawn-zh coverage is asserted in
//      test_editor134 exactly as in the ripple
//      cuts. Caller-supplied layer / entity
//      names outside the authored copy set are
//      not guaranteed atlas glyphs.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the whole-window evidence
// mirrors the editor chrome around the real
// layers section, it is not a captured
// EditorApp frame. The section is not mounted
// in EditorApp yet (kEditorAppMounted=false);
// mounting plus CMake registration belong to
// the integration step. Persistence to disk is
// not wired (note 5). A3 is not authorised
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
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_theme108.h"

namespace wf::editor::layers134 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
// Headless section only in this cut; the
// EditorApp mount is the integration step.
inline constexpr bool kEditorAppMounted = false;
// A section of the Hierarchy panel, not a
// panel: no registry entry, count stays 68.
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInHierarchy = true;
inline constexpr std::size_t kAppPanelCount134 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

using LayerId = std::uint64_t;
inline constexpr LayerId kNoLayer134 = 0;
inline constexpr LayerId kDefaultLayerId134 = 1;
inline constexpr const char* kDefaultLayerName134 = "Default";
inline constexpr std::size_t kCapacity134 = 64;
inline constexpr std::size_t kMaxNameBytes134 = 64;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Layers134:") + name + ":" + ctx;
}
inline std::string trim(const std::string& raw) {
  std::size_t begin = 0;
  std::size_t end = raw.size();
  while (begin < end &&
         (raw[begin] == ' ' || raw[begin] == '\t'))
    ++begin;
  while (end > begin &&
         (raw[end - 1] == ' ' || raw[end - 1] == '\t'))
    --end;
  return raw.substr(begin, end - begin);
}
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>((hi << 4) | lo);
    i += 2;
  }
  *out = result;
  return true;
}
// Canonical unsigned: digits only, no leading
// zero unless the value itself is zero, no
// overflow past uint64.
inline bool parse_uint(const std::string& text,
                       std::uint64_t* out) {
  if (text.empty()) return false;
  if (text.size() > 1 && text[0] == '0') return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    const std::uint64_t digit =
        static_cast<std::uint64_t>(c - '0');
    if (value > (UINT64_MAX - digit) / 10) return false;
    value = value * 10 + digit;
  }
  *out = value;
  return true;
}
}  // namespace detail

// ---- Model ----------------------------------------
struct Layer134 {
  LayerId id = kNoLayer134;
  std::string name;
  bool visible = true;
  bool locked = false;
  bool is_default() const { return id == kDefaultLayerId134; }
  bool operator==(const Layer134& other) const {
    return id == other.id && name == other.name &&
           visible == other.visible && locked == other.locked;
  }
};

struct State134 {
  std::vector<Layer134> layers;  // layer order
  // Entity -> layer; no entry means the
  // default layer (canonical form).
  std::map<ObjectId, LayerId> assignments;
  LayerId selected_layer = kNoLayer134;
  LayerId next_id = kDefaultLayerId134 + 1;
  std::string status;  // last named refusal
  char name_buffer[128] = {};
  LayerId name_buffer_layer = kNoLayer134;
  std::uint64_t adds = 0;
  std::uint64_t renames = 0;
  std::uint64_t deletes = 0;
  std::uint64_t moves = 0;
  std::uint64_t assigns = 0;
  std::uint64_t refusals = 0;
};

// Host snapshot of one entity: identity plus
// its own hidden / locked flags.
struct EntityRef134 {
  ObjectId id = kInvalidObjectId;
  std::string name;
  bool hidden = false;
  bool locked = false;
};

struct Op134 {
  std::string error;  // "" when applied
  LayerId id = kNoLayer134;
  std::size_t affected = 0;  // entities touched
  std::size_t index = 0;     // layer index after
  std::size_t layers = 0;    // layer count after
  bool ok() const { return error.empty(); }
};

inline State134 make_default_state134() {
  State134 state;
  Layer134 layer;
  layer.id = kDefaultLayerId134;
  layer.name = kDefaultLayerName134;
  state.layers.push_back(layer);
  state.selected_layer = kDefaultLayerId134;
  return state;
}

// "" when usable; *normalized receives the
// trimmed name. Empty / overlong / control-char
// / invalid-UTF-8 names refuse by name.
inline std::string validate_name134(
    const std::string& raw, std::string* normalized) {
  const std::string name = detail::trim(raw);
  if (name.empty())
    return detail::err("NameEmptyRefused", "name=");
  if (name.size() > kMaxNameBytes134)
    return detail::err(
        "NameTooLongRefused",
        "bytes=" + std::to_string(name.size()) +
            ":max=" + std::to_string(kMaxNameBytes134));
  for (unsigned char c : name) {
    if (c < 0x20 || c == 0x7f)
      return detail::err("NameControlCharRefused",
                         "name=" + detail::escape(name));
  }
  std::vector<std::uint32_t> cps;
  if (!i18n106::decode_utf8(name, &cps).empty())
    return detail::err("NameInvalidUtf8Refused",
                       "name=" + detail::escape(name));
  if (normalized != nullptr) *normalized = name;
  return "";
}

inline const Layer134* find_layer134(const State134& state,
                                     LayerId id) {
  for (const Layer134& layer : state.layers)
    if (layer.id == id) return &layer;
  return nullptr;
}
inline const Layer134* find_layer_by_name134(
    const State134& state, const std::string& name) {
  for (const Layer134& layer : state.layers)
    if (layer.name == name) return &layer;
  return nullptr;
}
// Index in layer order, or layers.size() when
// the id is unknown.
inline std::size_t layer_index134(const State134& state,
                                  LayerId id) {
  for (std::size_t i = 0; i < state.layers.size(); ++i)
    if (state.layers[i].id == id) return i;
  return state.layers.size();
}
// The one layer an entity belongs to: its
// assignment entry, else the default layer.
inline LayerId entity_layer134(const State134& state,
                               ObjectId entity) {
  const auto it = state.assignments.find(entity);
  if (it == state.assignments.end())
    return kDefaultLayerId134;
  return it->second;
}

// Whole-state validator: capacity, exactly one
// default layer with its fixed name, unique
// ids and normalized unique names, assignments
// to existing non-default layers from valid
// entities, selected layer present-or-none,
// next_id past every layer id.
inline std::string validate_state134(const State134& state) {
  if (state.layers.empty() ||
      state.layers.size() > kCapacity134)
    return detail::err(
        "CapacityRefused",
        "count=" + std::to_string(state.layers.size()) +
            ":max=" + std::to_string(kCapacity134));
  std::size_t defaults = 0;
  for (std::size_t i = 0; i < state.layers.size(); ++i) {
    const Layer134& layer = state.layers[i];
    if (layer.id == kNoLayer134)
      return detail::err("LayerIdInvalidRefused",
                         "index=" + std::to_string(i));
    if (layer.id >= state.next_id)
      return detail::err(
          "NextIdRefused",
          "id=" + std::to_string(layer.id) +
              ":next=" + std::to_string(state.next_id));
    std::string normalized;
    const std::string name_error =
        validate_name134(layer.name, &normalized);
    if (!name_error.empty()) return name_error;
    if (normalized != layer.name)
      return detail::err("NameNotNormalizedRefused",
                         "name=" +
                             detail::escape(layer.name));
    if (layer.is_default()) {
      ++defaults;
      if (layer.name != kDefaultLayerName134)
        return detail::err("DefaultLayerNameRefused",
                           "name=" +
                               detail::escape(layer.name));
    }
    for (std::size_t j = i + 1; j < state.layers.size();
         ++j) {
      if (state.layers[j].id == layer.id)
        return detail::err("DuplicateLayerIdRefused",
                           "id=" + std::to_string(layer.id));
      if (state.layers[j].name == layer.name)
        return detail::err("DuplicateNameRefused",
                           "name=" +
                               detail::escape(layer.name));
    }
  }
  if (defaults != 1)
    return detail::err("DefaultLayerMissingRefused",
                       "defaults=" +
                           std::to_string(defaults));
  for (const auto& entry : state.assignments) {
    if (!entry.first.valid())
      return detail::err("EntityIdInvalidRefused",
                         "entity=" + entry.first.to_string());
    if (entry.second == kDefaultLayerId134)
      return detail::err(
          "AssignmentNotCanonicalRefused",
          "entity=" + entry.first.to_string());
    if (find_layer134(state, entry.second) == nullptr)
      return detail::err(
          "AssignmentLayerGoneRefused",
          "entity=" + entry.first.to_string() +
              ":layer=" + std::to_string(entry.second));
  }
  if (state.selected_layer != kNoLayer134 &&
      find_layer134(state, state.selected_layer) == nullptr)
    return detail::err("SelectedLayerGoneRefused",
                       "layer=" +
                           std::to_string(state.selected_layer));
  return "";
}

namespace detail {
inline Op134 refused134(State134* state,
                        const std::string& error) {
  Op134 out;
  out.error = error;
  out.layers = state->layers.size();
  state->status = error;
  ++state->refusals;
  return out;
}
inline Op134 null_state134(const char* ctx) {
  Op134 out;
  out.error = err("NullTarget", ctx);
  return out;
}
// Commit a validated candidate; on refusal the
// live layers / assignments stay untouched.
inline std::string commit134(State134* state,
                             State134 candidate) {
  const std::string error = validate_state134(candidate);
  if (!error.empty()) return error;
  candidate.refusals = state->refusals;
  *state = std::move(candidate);
  state->status = "";
  return "";
}
inline Op134 finish134(State134* state, State134 candidate,
                       LayerId id, std::size_t affected) {
  const std::string error =
      commit134(state, std::move(candidate));
  if (!error.empty()) return refused134(state, error);
  Op134 out;
  out.id = id;
  out.affected = affected;
  out.index = layer_index134(*state, id);
  out.layers = state->layers.size();
  return out;
}
inline std::string require_layer134(const State134& state,
                                    LayerId id,
                                    const Layer134** out) {
  const Layer134* layer = find_layer134(state, id);
  if (layer == nullptr)
    return err("LayerGoneRefused",
               "layer=" + std::to_string(id));
  if (out != nullptr) *out = layer;
  return "";
}
inline std::string require_unlocked134(const Layer134& layer,
                                       const char* what) {
  if (!layer.locked) return "";
  return err("LayerLockedRefused",
             std::string(what) +
                 ":layer=" + std::to_string(layer.id) +
                 ":name=" + escape(layer.name));
}
}  // namespace detail

// ---- Layer transactions ---------------------------
// Append a layer at the end of the order and
// select it. Duplicate name / full list refuse.
inline Op134 add_layer134(State134* state,
                          const std::string& raw_name) {
  if (state == nullptr)
    return detail::null_state134("add_layer134");
  std::string name;
  std::string error = validate_name134(raw_name, &name);
  if (!error.empty())
    return detail::refused134(state, error);
  error = validate_state134(*state);
  if (!error.empty())
    return detail::refused134(state, error);
  if (find_layer_by_name134(*state, name) != nullptr)
    return detail::refused134(
        state, detail::err("DuplicateNameRefused",
                           "name=" + detail::escape(name)));
  if (state->layers.size() >= kCapacity134)
    return detail::refused134(
        state,
        detail::err("CapacityRefused",
                    "count=" +
                        std::to_string(state->layers.size()) +
                        ":max=" +
                        std::to_string(kCapacity134)));
  State134 candidate = *state;
  Layer134 layer;
  layer.id = candidate.next_id++;
  layer.name = name;
  candidate.layers.push_back(layer);
  candidate.selected_layer = layer.id;
  ++candidate.adds;
  return detail::finish134(state, std::move(candidate),
                           layer.id, 0);
}

// Deterministic auto name for the section's
// New button: "Layer N", suffixed when taken.
inline std::string auto_layer_name134(const State134& state) {
  std::string name =
      "Layer " + std::to_string(state.layers.size() + 1);
  int suffix = 2;
  while (find_layer_by_name134(state, name) != nullptr) {
    name = "Layer " +
           std::to_string(state.layers.size() + 1) + " (" +
           std::to_string(suffix++) + ")";
  }
  return name;
}

inline Op134 rename_layer134(State134* state, LayerId id,
                             const std::string& raw_name) {
  if (state == nullptr)
    return detail::null_state134("rename_layer134");
  std::string name;
  std::string error = validate_name134(raw_name, &name);
  if (!error.empty())
    return detail::refused134(state, error);
  const Layer134* layer = nullptr;
  error = detail::require_layer134(*state, id, &layer);
  if (!error.empty())
    return detail::refused134(state, error);
  if (layer->is_default())
    return detail::refused134(
        state, detail::err("DefaultLayerRenameRefused",
                           "layer=" + std::to_string(id)));
  error = detail::require_unlocked134(*layer, "rename");
  if (!error.empty())
    return detail::refused134(state, error);
  const Layer134* holder =
      find_layer_by_name134(*state, name);
  if (holder != nullptr && holder->id != id)
    return detail::refused134(
        state, detail::err("DuplicateNameRefused",
                           "name=" + detail::escape(name)));
  State134 candidate = *state;
  for (Layer134& entry : candidate.layers)
    if (entry.id == id) entry.name = name;
  ++candidate.renames;
  return detail::finish134(state, std::move(candidate), id,
                           0);
}

// Delete a layer; its entities return to the
// default layer (affected = how many). The
// default layer and locked layers refuse.
inline Op134 delete_layer134(State134* state, LayerId id) {
  if (state == nullptr)
    return detail::null_state134("delete_layer134");
  const Layer134* layer = nullptr;
  std::string error =
      detail::require_layer134(*state, id, &layer);
  if (!error.empty())
    return detail::refused134(state, error);
  if (layer->is_default())
    return detail::refused134(
        state, detail::err("DefaultLayerDeleteRefused",
                           "layer=" + std::to_string(id)));
  error = detail::require_unlocked134(*layer, "delete");
  if (!error.empty())
    return detail::refused134(state, error);
  State134 candidate = *state;
  std::size_t affected = 0;
  for (auto it = candidate.assignments.begin();
       it != candidate.assignments.end();) {
    if (it->second == id) {
      it = candidate.assignments.erase(it);
      ++affected;
    } else {
      ++it;
    }
  }
  candidate.layers.erase(
      std::remove_if(candidate.layers.begin(),
                     candidate.layers.end(),
                     [id](const Layer134& entry) {
                       return entry.id == id;
                     }),
      candidate.layers.end());
  if (candidate.selected_layer == id)
    candidate.selected_layer = kDefaultLayerId134;
  if (candidate.name_buffer_layer == id)
    candidate.name_buffer_layer = kNoLayer134;
  ++candidate.deletes;
  return detail::finish134(state, std::move(candidate),
                           kDefaultLayerId134, affected);
}

// Reorder: move a layer to an absolute index
// in the layer order. Out-of-range and locked
// layers refuse; the same index is a no-op.
inline Op134 move_layer134(State134* state, LayerId id,
                           std::size_t new_index) {
  if (state == nullptr)
    return detail::null_state134("move_layer134");
  const Layer134* layer = nullptr;
  std::string error =
      detail::require_layer134(*state, id, &layer);
  if (!error.empty())
    return detail::refused134(state, error);
  error = detail::require_unlocked134(*layer, "move");
  if (!error.empty())
    return detail::refused134(state, error);
  if (new_index >= state->layers.size())
    return detail::refused134(
        state,
        detail::err("LayerIndexOutOfRangeRefused",
                    "index=" + std::to_string(new_index) +
                        ":count=" +
                        std::to_string(state->layers.size())));
  State134 candidate = *state;
  const std::size_t from = layer_index134(candidate, id);
  Layer134 moved = candidate.layers[from];
  candidate.layers.erase(candidate.layers.begin() +
                         static_cast<std::ptrdiff_t>(from));
  candidate.layers.insert(
      candidate.layers.begin() +
          static_cast<std::ptrdiff_t>(new_index),
      moved);
  if (from != new_index) ++candidate.moves;
  return detail::finish134(state, std::move(candidate), id,
                           0);
}

// Relative reorder for the section's Up / Down
// buttons; stepping past either end refuses.
inline Op134 move_layer_by134(State134* state, LayerId id,
                              int delta) {
  if (state == nullptr)
    return detail::null_state134("move_layer_by134");
  const Layer134* layer = nullptr;
  std::string error =
      detail::require_layer134(*state, id, &layer);
  if (!error.empty())
    return detail::refused134(state, error);
  if (delta == 0)
    return detail::refused134(
        state, detail::err("LayerMoveDeltaRefused",
                           "delta=0"));
  const std::size_t from = layer_index134(*state, id);
  const long target = static_cast<long>(from) + delta;
  if (target < 0 ||
      target >= static_cast<long>(state->layers.size()))
    return detail::refused134(
        state,
        detail::err("LayerOrderEdgeRefused",
                    "layer=" + std::to_string(id) +
                        ":index=" + std::to_string(from)));
  return move_layer134(state, id,
                       static_cast<std::size_t>(target));
}

inline Op134 select_layer134(State134* state, LayerId id) {
  if (state == nullptr)
    return detail::null_state134("select_layer134");
  std::string error =
      detail::require_layer134(*state, id, nullptr);
  if (!error.empty())
    return detail::refused134(state, error);
  State134 candidate = *state;
  candidate.selected_layer = id;
  return detail::finish134(state, std::move(candidate), id,
                           0);
}

// Show / hide a layer. Hiding prunes the
// layer's entities from *selection when given
// (affected = pruned count): a hidden layer's
// entities are unselectable, so a standing
// selection of them cannot survive the hide.
inline Op134 set_layer_visible134(
    State134* state, LayerId id, bool visible,
    std::set<ObjectId>* selection = nullptr) {
  if (state == nullptr)
    return detail::null_state134("set_layer_visible134");
  std::string error =
      detail::require_layer134(*state, id, nullptr);
  if (!error.empty())
    return detail::refused134(state, error);
  State134 candidate = *state;
  for (Layer134& entry : candidate.layers)
    if (entry.id == id) entry.visible = visible;
  std::size_t affected = 0;
  std::set<ObjectId> pruned;
  if (!visible && selection != nullptr) {
    pruned = *selection;
    for (auto it = pruned.begin(); it != pruned.end();) {
      if (entity_layer134(candidate, *it) == id) {
        it = pruned.erase(it);
        ++affected;
      } else {
        ++it;
      }
    }
  }
  Op134 out = detail::finish134(state, std::move(candidate),
                                id, affected);
  if (out.ok() && selection != nullptr && !visible)
    *selection = std::move(pruned);
  return out;
}

// Lock / unlock a layer. Always allowed, even
// on the locked layer itself (header note 2).
inline Op134 set_layer_locked134(State134* state, LayerId id,
                                 bool locked) {
  if (state == nullptr)
    return detail::null_state134("set_layer_locked134");
  std::string error =
      detail::require_layer134(*state, id, nullptr);
  if (!error.empty())
    return detail::refused134(state, error);
  State134 candidate = *state;
  for (Layer134& entry : candidate.layers)
    if (entry.id == id) entry.locked = locked;
  return detail::finish134(state, std::move(candidate), id,
                           0);
}

// ---- Assignment transactions ----------------------
// Move entities to a layer, all-or-nothing.
// Assigning to the default layer ungroups.
// An entity already in the target layer is a
// no-op for that entity; any entity that would
// have to leave a locked layer or enter a
// locked layer refuses the whole batch.
inline Op134 assign_many134(
    State134* state, const std::vector<ObjectId>& entities,
    LayerId target) {
  if (state == nullptr)
    return detail::null_state134("assign_many134");
  if (entities.empty())
    return detail::refused134(
        state, detail::err("EmptySelectionRefused",
                           "assign_many134"));
  const Layer134* target_layer = nullptr;
  std::string error = detail::require_layer134(
      *state, target, &target_layer);
  if (!error.empty())
    return detail::refused134(state, error);
  std::set<ObjectId> seen;
  for (ObjectId entity : entities) {
    if (!entity.valid())
      return detail::refused134(
          state, detail::err("EntityIdInvalidRefused",
                             "entity=" + entity.to_string()));
    if (!seen.insert(entity).second)
      return detail::refused134(
          state, detail::err("DuplicateEntityRefused",
                             "entity=" + entity.to_string()));
    const LayerId source = entity_layer134(*state, entity);
    if (source == target) continue;
    const Layer134* source_layer =
        find_layer134(*state, source);
    if (source_layer != nullptr && source_layer->locked)
      return detail::refused134(
          state,
          detail::err("LayerLockedRefused",
                      "assign_out:layer=" +
                          std::to_string(source) +
                          ":entity=" + entity.to_string()));
    if (target_layer->locked)
      return detail::refused134(
          state,
          detail::err("LayerLockedRefused",
                      "assign_in:layer=" +
                          std::to_string(target) +
                          ":entity=" + entity.to_string()));
  }
  State134 candidate = *state;
  std::size_t affected = 0;
  for (ObjectId entity : entities) {
    if (entity_layer134(candidate, entity) == target)
      continue;
    if (target == kDefaultLayerId134) {
      candidate.assignments.erase(entity);
    } else {
      candidate.assignments[entity] = target;
    }
    ++affected;
  }
  candidate.assigns += affected;
  return detail::finish134(state, std::move(candidate),
                           target, affected);
}

inline Op134 assign_entity134(State134* state,
                              ObjectId entity,
                              LayerId target) {
  std::vector<ObjectId> one;
  one.push_back(entity);
  return assign_many134(state, one, target);
}

inline Op134 unassign_entity134(State134* state,
                                ObjectId entity) {
  return assign_entity134(state, entity,
                          kDefaultLayerId134);
}

// Drop assignments for entities the host no
// longer lists (deleted objects). Cleanup is
// allowed even for locked layers: the entity
// is gone either way.
inline Op134 prune_assignments134(
    State134* state, const std::vector<EntityRef134>& refs) {
  if (state == nullptr)
    return detail::null_state134("prune_assignments134");
  std::set<ObjectId> known;
  for (const EntityRef134& ref : refs) known.insert(ref.id);
  State134 candidate = *state;
  std::size_t affected = 0;
  for (auto it = candidate.assignments.begin();
       it != candidate.assignments.end();) {
    if (known.find(it->first) == known.end()) {
      it = candidate.assignments.erase(it);
      ++affected;
    } else {
      ++it;
    }
  }
  return detail::finish134(state, std::move(candidate),
                           kDefaultLayerId134, affected);
}

// ---- Guards + queries -----------------------------
inline bool layer_visible134(const State134& state,
                             LayerId id) {
  const Layer134* layer = find_layer134(state, id);
  return layer != nullptr && layer->visible;
}
inline bool layer_locked134(const State134& state,
                            LayerId id) {
  const Layer134* layer = find_layer134(state, id);
  return layer != nullptr && layer->locked;
}
// Entity-visible AND layer-visible.
inline bool effective_visible134(const State134& state,
                                 const EntityRef134& ref) {
  return !ref.hidden &&
         layer_visible134(state,
                          entity_layer134(state, ref.id));
}
// "" when selectable. Hidden (own flag or
// hidden layer) refuses; locked selects.
inline std::string select_guard134(const State134& state,
                                   const EntityRef134& ref) {
  if (!ref.id.valid())
    return detail::err("EntityIdInvalidRefused",
                       "entity=" + ref.id.to_string());
  if (ref.hidden)
    return detail::err("EntityHiddenNotSelectableRefused",
                       "entity=" + ref.id.to_string());
  const LayerId layer = entity_layer134(state, ref.id);
  if (!layer_visible134(state, layer))
    return detail::err(
        "HiddenLayerNotSelectableRefused",
        "entity=" + ref.id.to_string() +
            ":layer=" + std::to_string(layer));
  return "";
}
inline bool selectable134(const State134& state,
                          const EntityRef134& ref) {
  return select_guard134(state, ref).empty();
}
// "" when editable. Locked (own flag or locked
// layer) refuses; hidden alone does not.
inline std::string edit_guard134(const State134& state,
                                 const EntityRef134& ref) {
  if (!ref.id.valid())
    return detail::err("EntityIdInvalidRefused",
                       "entity=" + ref.id.to_string());
  if (ref.locked)
    return detail::err("EntityLockedNotEditableRefused",
                       "entity=" + ref.id.to_string());
  const LayerId layer = entity_layer134(state, ref.id);
  if (layer_locked134(state, layer))
    return detail::err("LockedLayerNotEditableRefused",
                       "entity=" + ref.id.to_string() +
                           ":layer=" + std::to_string(layer));
  return "";
}
inline bool editable134(const State134& state,
                        const EntityRef134& ref) {
  return edit_guard134(state, ref).empty();
}

// Remove selection entries that are stale (not
// in refs) or no longer selectable. Returns
// how many were removed.
inline std::size_t prune_selection134(
    const State134& state,
    const std::vector<EntityRef134>& refs,
    std::set<ObjectId>* selection) {
  if (selection == nullptr) return 0;
  std::map<ObjectId, EntityRef134> by_id;
  for (const EntityRef134& ref : refs) by_id[ref.id] = ref;
  std::size_t removed = 0;
  for (auto it = selection->begin();
       it != selection->end();) {
    const auto found = by_id.find(*it);
    if (found == by_id.end() ||
        !selectable134(state, found->second)) {
      it = selection->erase(it);
      ++removed;
    } else {
      ++it;
    }
  }
  return removed;
}

// Entities of one layer among the host list
// (the default layer counts the unassigned).
inline std::size_t layer_entity_count134(
    const State134& state, LayerId id,
    const std::vector<EntityRef134>& refs) {
  std::size_t count = 0;
  for (const EntityRef134& ref : refs)
    if (entity_layer134(state, ref.id) == id) ++count;
  return count;
}

// Stable sort by layer order; input order is
// kept inside one layer.
inline std::vector<EntityRef134> sorted_entities134(
    const State134& state,
    const std::vector<EntityRef134>& refs) {
  std::vector<EntityRef134> out = refs;
  std::stable_sort(
      out.begin(), out.end(),
      [&state](const EntityRef134& a,
               const EntityRef134& b) {
        return layer_index134(
                   state, entity_layer134(state, a.id)) <
               layer_index134(
                   state, entity_layer134(state, b.id));
      });
  return out;
}
// Layer order, effectively visible only: the
// shape a viewport draw list consumes.
inline std::vector<EntityRef134> visible_entities134(
    const State134& state,
    const std::vector<EntityRef134>& refs) {
  std::vector<EntityRef134> out;
  for (const EntityRef134& ref :
       sorted_entities134(state, refs))
    if (effective_visible134(state, ref)) out.push_back(ref);
  return out;
}

// Snapshot a live document in traversal order.
inline std::vector<EntityRef134> entities_from_document134(
    const EditorDocument& document) {
  std::vector<EntityRef134> out;
  for (ObjectId id : document.traversal_order()) {
    const SceneObject* object = document.find(id);
    if (object == nullptr) continue;
    EntityRef134 ref;
    ref.id = object->id;
    ref.name = object->name;
    ref.hidden = object->hidden;
    ref.locked = object->locked;
    out.push_back(ref);
  }
  return out;
}

inline std::string describe134(
    const State134& state,
    const std::vector<EntityRef134>& refs) {
  std::size_t hidden_layers = 0;
  std::size_t locked_layers = 0;
  for (const Layer134& layer : state.layers) {
    if (!layer.visible) ++hidden_layers;
    if (layer.locked) ++locked_layers;
  }
  char buffer[384];
  std::snprintf(
      buffer, sizeof(buffer),
      "layers134 layers=%zu assignments=%zu entities=%zu "
      "visible_entities=%zu hidden_layers=%zu "
      "locked_layers=%zu selected_layer=%llu "
      "registry=68 panel=0 mounted=0 "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu=NOT_VERIFIED",
      state.layers.size(), state.assignments.size(),
      refs.size(), visible_entities134(state, refs).size(),
      hidden_layers, locked_layers,
      static_cast<unsigned long long>(state.selected_layer));
  std::string out = buffer;
  if (!state.status.empty()) out += " status=" + state.status;
  return out;
}

// ---- Serialization --------------------------------
// Strict canonical line format:
//   shuttleforge-layers134 v1 layers=<n>
//     assignments=<m> next=<id> selected=<id|->
//   layer id=<id> name=<escaped> visible=<0|1>
//     locked=<0|1>            (layer order)
//   assign entity=<32 hex> layer=<id>
//                               (entity-id order)
// Refuses by name on an invalid state; *out
// untouched on refusal.
inline std::string serialize134(const State134& state,
                                std::string* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "serialize134");
  const std::string error = validate_state134(state);
  if (!error.empty()) return error;
  std::string text =
      "shuttleforge-layers134 v1 layers=" +
      std::to_string(state.layers.size()) +
      " assignments=" +
      std::to_string(state.assignments.size()) +
      " next=" + std::to_string(state.next_id) +
      " selected=" +
      (state.selected_layer == kNoLayer134
           ? std::string("-")
           : std::to_string(state.selected_layer)) +
      "\n";
  for (const Layer134& layer : state.layers) {
    text += "layer id=" + std::to_string(layer.id) +
            " name=" + detail::escape(layer.name) +
            " visible=" + (layer.visible ? "1" : "0") +
            " locked=" + (layer.locked ? "1" : "0") + "\n";
  }
  for (const auto& entry : state.assignments) {
    text += "assign entity=" + entry.first.to_string() +
            " layer=" + std::to_string(entry.second) + "\n";
  }
  *out = std::move(text);
  return "";
}

namespace detail {
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t newline = text.find('\n', begin);
    if (newline == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, newline - begin));
    begin = newline + 1;
  }
  return lines;
}
inline std::vector<std::string> split_spaces(
    const std::string& line) {
  std::vector<std::string> parts;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      parts.push_back(line.substr(begin));
      break;
    }
    parts.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return parts;
}
inline bool field_value(const std::string& part,
                        const char* key, std::string* out) {
  const std::string prefix = std::string(key) + "=";
  if (part.compare(0, prefix.size(), prefix) != 0)
    return false;
  *out = part.substr(prefix.size());
  return true;
}
}  // namespace detail

// Strict transactional parse: no carriage
// returns, a trailing newline is required,
// foreign version named as a version mismatch,
// exact field set/order per line, canonical
// numbers and escapes, counts must match,
// assignment lines in strictly increasing
// entity-id order, whole state validated. A
// refused parse leaves *out untouched.
inline std::string parse134(const std::string& text,
                            State134* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse134");
  const auto invalid = [](const char* reason) {
    return detail::err("LayersIniInvalidRefused",
                       std::string("reason=") + reason);
  };
  if (text.find('\r') != std::string::npos)
    return invalid("carriage_return");
  if (text.empty() || text.back() != '\n')
    return invalid("trailing_newline");
  const std::vector<std::string> lines =
      detail::split_lines(text);
  if (lines.empty()) return invalid("empty");
  const std::string version_prefix =
      "shuttleforge-layers134 v";
  if (lines[0].compare(0, version_prefix.size(),
                       version_prefix) == 0 &&
      lines[0].compare(0, version_prefix.size() + 2,
                       version_prefix + "1 ") != 0)
    return detail::err(
        "LayersIniVersionMismatch",
        "header=" + lines[0] +
            ":expected=shuttleforge-layers134 v1");
  const std::vector<std::string> header =
      detail::split_spaces(lines[0]);
  std::uint64_t layer_count = 0;
  std::uint64_t assign_count = 0;
  std::uint64_t next_id = 0;
  std::string value;
  std::string selected_text;
  if (header.size() != 6 ||
      header[0] != "shuttleforge-layers134" ||
      header[1] != "v1" ||
      !detail::field_value(header[2], "layers", &value) ||
      !detail::parse_uint(value, &layer_count) ||
      !detail::field_value(header[3], "assignments",
                           &value) ||
      !detail::parse_uint(value, &assign_count) ||
      !detail::field_value(header[4], "next", &value) ||
      !detail::parse_uint(value, &next_id) ||
      !detail::field_value(header[5], "selected",
                           &selected_text))
    return invalid("header");
  if (layer_count > kCapacity134)
    return invalid("layers_over_capacity");
  if (lines.size() - 1 != layer_count + assign_count)
    return invalid("count_mismatch");
  State134 parsed;
  parsed.next_id = next_id;
  for (std::uint64_t i = 0; i < layer_count; ++i) {
    const std::size_t line_no =
        static_cast<std::size_t>(i) + 1;
    const std::vector<std::string> parts =
        detail::split_spaces(lines[line_no]);
    if (parts.size() != 5 || parts[0] != "layer")
      return invalid("layer_fields");
    Layer134 layer;
    std::string name_text;
    std::string visible_text;
    std::string locked_text;
    if (!detail::field_value(parts[1], "id", &value) ||
        !detail::parse_uint(value, &layer.id) ||
        !detail::field_value(parts[2], "name", &name_text) ||
        !detail::unescape(name_text, &layer.name) ||
        detail::escape(layer.name) != name_text ||
        !detail::field_value(parts[3], "visible",
                             &visible_text) ||
        (visible_text != "0" && visible_text != "1") ||
        !detail::field_value(parts[4], "locked",
                             &locked_text) ||
        (locked_text != "0" && locked_text != "1"))
      return invalid("layer_line");
    layer.visible = visible_text == "1";
    layer.locked = locked_text == "1";
    parsed.layers.push_back(layer);
  }
  ObjectId previous = kInvalidObjectId;
  for (std::uint64_t i = 0; i < assign_count; ++i) {
    const std::size_t line_no =
        static_cast<std::size_t>(layer_count + i) + 1;
    const std::vector<std::string> parts =
        detail::split_spaces(lines[line_no]);
    if (parts.size() != 3 || parts[0] != "assign")
      return invalid("assign_fields");
    std::string entity_text;
    LayerId layer_id = kNoLayer134;
    ObjectId entity = kInvalidObjectId;
    if (!detail::field_value(parts[1], "entity",
                             &entity_text) ||
        !ObjectId::from_string(entity_text, entity) ||
        entity.to_string() != entity_text ||
        !detail::field_value(parts[2], "layer", &value) ||
        !detail::parse_uint(value, &layer_id))
      return invalid("assign_line");
    if (i > 0 && !(previous < entity))
      return invalid("assign_order");
    previous = entity;
    parsed.assignments[entity] = layer_id;
  }
  if (selected_text == "-") {
    parsed.selected_layer = kNoLayer134;
  } else if (!detail::parse_uint(selected_text,
                                 &parsed.selected_layer)) {
    return invalid("selected");
  }
  const std::string error = validate_state134(parsed);
  if (!error.empty()) return error;
  *out = std::move(parsed);
  return "";
}

// ---- Copy + rendering -----------------------------
struct Copy134 {
  const char* title = "Layers";
  const char* visible = "Visible";
  const char* hidden = "Hidden";
  const char* locked = "Locked";
  const char* new_layer = "New layer";
  const char* rename = "Rename";
  const char* delete_layer = "Delete layer";
  const char* up = "Up";
  const char* down = "Down";
  const char* assign = "Assign selected";
  const char* entities = "entities";
  const char* selected = "selected";
  const char* default_name = "Default";
  const char* hint =
      "Hidden: not selectable  Locked: not editable";
};

inline Copy134 copy134(i18n106::Language language) {
  Copy134 copy;
  if (language == i18n106::Language::ZhCn) {
    // Glyphs only from the merged atlas set
    // (header note 6): no ripple.
    copy.title = "对象分组";
    copy.visible = "可见";
    copy.hidden = "隐藏";
    copy.locked = "不可编辑";
    copy.new_layer = "新建分组";
    copy.rename = "重命名";
    copy.delete_layer = "删除分组";
    copy.up = "上移";
    copy.down = "下移";
    copy.assign = "选中对象分组";
    copy.entities = "对象";
    copy.selected = "选中";
    copy.default_name = "未分组";
    copy.hint = "隐藏不可选中 不可编辑";
  }
  return copy;
}

inline std::vector<std::string> drawn_zh_copy134() {
  const Copy134 copy = copy134(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.title);
  out.push_back(copy.visible);
  out.push_back(copy.hidden);
  out.push_back(copy.locked);
  out.push_back(copy.new_layer);
  out.push_back(copy.rename);
  out.push_back(copy.delete_layer);
  out.push_back(copy.up);
  out.push_back(copy.down);
  out.push_back(copy.assign);
  out.push_back(copy.entities);
  out.push_back(copy.selected);
  out.push_back(copy.default_name);
  out.push_back(copy.hint);
  return out;
}

inline const char* display_name134(const Layer134& layer,
                                   const Copy134& copy) {
  return layer.is_default() ? copy.default_name
                            : layer.name.c_str();
}

struct RowProbe134 {
  LayerId id = kNoLayer134;
  float row_x0 = 0.0f;
  float row_y0 = 0.0f;
  float row_x1 = 0.0f;
  float row_y1 = 0.0f;
  float visible_x0 = 0.0f;
  float visible_y0 = 0.0f;
  float visible_x1 = 0.0f;
  float visible_y1 = 0.0f;
  float locked_x0 = 0.0f;
  float locked_y0 = 0.0f;
  float locked_x1 = 0.0f;
  float locked_y1 = 0.0f;
  float up_x0 = 0.0f;
  float up_y0 = 0.0f;
  float up_x1 = 0.0f;
  float up_y1 = 0.0f;
  float down_x0 = 0.0f;
  float down_y0 = 0.0f;
  float down_x1 = 0.0f;
  float down_y1 = 0.0f;
};

struct Probe134 {
  bool drawn = false;
  int layers_drawn = 0;
  std::vector<RowProbe134> rows;
  float new_x0 = 0.0f;
  float new_y0 = 0.0f;
  float new_x1 = 0.0f;
  float new_y1 = 0.0f;
  float rename_x0 = 0.0f;
  float rename_y0 = 0.0f;
  float rename_x1 = 0.0f;
  float rename_y1 = 0.0f;
  float delete_x0 = 0.0f;
  float delete_y0 = 0.0f;
  float delete_x1 = 0.0f;
  float delete_y1 = 0.0f;
  float assign_x0 = 0.0f;
  float assign_y0 = 0.0f;
  float assign_x1 = 0.0f;
  float assign_y1 = 0.0f;
  std::string title;
  std::string footer;
};

namespace detail {
inline void record_rect134(float* x0, float* y0, float* x1,
                           float* y1) {
  const ImVec2 rect_min = ImGui::GetItemRectMin();
  const ImVec2 rect_max = ImGui::GetItemRectMax();
  *x0 = rect_min.x;
  *y0 = rect_min.y;
  *x1 = rect_max.x;
  *y1 = rect_max.y;
}
}  // namespace detail

// Draw the layers section inside the current
// ImGui window (the Hierarchy panel in the
// host, a mirrored chrome window in the
// evidence). Every control drives the
// transactions above; hiding a layer prunes
// *selection in the same step. Returns the
// standing named refusal.
inline std::string render134(
    State134* state, const std::vector<EntityRef134>& refs,
    std::set<ObjectId>* selection,
    const theme108::Theme& theme,
    i18n106::Language language, Probe134* probe) {
  if (state == nullptr)
    return detail::err("NullTarget", "render134");
  const Copy134 copy = copy134(language);
  Probe134 local_probe;
  local_probe.title = copy.title;
  const theme108::Color text =
      theme.color_or(theme108::Token::Text, theme108::gray(128));
  const theme108::Color secondary = theme.color_or(
      theme108::Token::TextSecondary, theme108::gray(128));
  const theme108::Color disabled = theme.color_or(
      theme108::Token::TextDisabled, theme108::gray(128));
  const theme108::Color error_color =
      theme.color_or(theme108::Token::Error, theme108::gray(128));

  ImGui::TextColored(theme108::to_imvec4(text, 1.0f), "%s",
                     copy.title);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.new_layer)) {
    (void)add_layer134(state, auto_layer_name134(*state));
  }
  detail::record_rect134(&local_probe.new_x0,
                         &local_probe.new_y0,
                         &local_probe.new_x1,
                         &local_probe.new_y1);
  ImGui::SameLine();
  ImGui::TextColored(theme108::to_imvec4(secondary, 1.0f),
                     "%s", copy.hint);

  // Snapshot the order first: a control below
  // may reorder / delete while drawing.
  std::vector<LayerId> order;
  for (const Layer134& layer : state->layers)
    order.push_back(layer.id);
  for (LayerId id : order) {
    const Layer134* found = find_layer134(*state, id);
    if (found == nullptr) continue;
    const Layer134 layer = *found;
    RowProbe134 row;
    row.id = id;
    ImGui::PushID(static_cast<int>(id));
    const std::size_t count =
        layer_entity_count134(*state, id, refs);
    std::string label = display_name134(layer, copy);
    label += " (" + std::to_string(count) + ")";
    if (!layer.visible) {
      label += "  ";
      label += copy.hidden;
    }
    if (layer.locked) {
      label += "  ";
      label += copy.locked;
    }
    label += "##layer_row";
    if (ImGui::Selectable(label.c_str(),
                          state->selected_layer == id,
                          0, ImVec2(190.0f, 0.0f))) {
      (void)select_layer134(state, id);
    }
    detail::record_rect134(&row.row_x0, &row.row_y0,
                           &row.row_x1, &row.row_y1);
    ImGui::SameLine();
    if (ImGui::SmallButton(copy.up))
      (void)move_layer_by134(state, id, -1);
    detail::record_rect134(&row.up_x0, &row.up_y0, &row.up_x1,
                           &row.up_y1);
    ImGui::SameLine();
    if (ImGui::SmallButton(copy.down))
      (void)move_layer_by134(state, id, 1);
    detail::record_rect134(&row.down_x0, &row.down_y0,
                           &row.down_x1, &row.down_y1);
    ImGui::Indent(14.0f);
    bool visible = layer.visible;
    if (ImGui::Checkbox(copy.visible, &visible)) {
      (void)set_layer_visible134(state, id, visible,
                                 selection);
    }
    detail::record_rect134(&row.visible_x0, &row.visible_y0,
                           &row.visible_x1, &row.visible_y1);
    ImGui::SameLine();
    bool locked = layer.locked;
    if (ImGui::Checkbox(copy.locked, &locked)) {
      (void)set_layer_locked134(state, id, locked);
    }
    detail::record_rect134(&row.locked_x0, &row.locked_y0,
                           &row.locked_x1, &row.locked_y1);
    ImGui::SameLine();
    ImGui::TextColored(
        theme108::to_imvec4(
            layer.visible ? secondary : disabled, 1.0f),
        "%zu %s", count, copy.entities);
    ImGui::Unindent(14.0f);
    ImGui::PopID();
    local_probe.rows.push_back(row);
    ++local_probe.layers_drawn;
  }
  local_probe.drawn = true;

  // Selected-layer controls.
  const Layer134* selected =
      find_layer134(*state, state->selected_layer);
  if (selected != nullptr &&
      state->name_buffer_layer != selected->id) {
    std::snprintf(state->name_buffer,
                  sizeof(state->name_buffer), "%s",
                  selected->name.c_str());
    state->name_buffer_layer = selected->id;
  }
  ImGui::SetNextItemWidth(190.0f);
  ImGui::InputText("##layers134_name", state->name_buffer,
                   sizeof(state->name_buffer));
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.rename)) {
    const Op134 op = rename_layer134(
        state, state->selected_layer, state->name_buffer);
    if (op.ok()) state->name_buffer_layer = kNoLayer134;
  }
  detail::record_rect134(&local_probe.rename_x0,
                         &local_probe.rename_y0,
                         &local_probe.rename_x1,
                         &local_probe.rename_y1);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.delete_layer)) {
    (void)delete_layer134(state, state->selected_layer);
  }
  detail::record_rect134(&local_probe.delete_x0,
                         &local_probe.delete_y0,
                         &local_probe.delete_x1,
                         &local_probe.delete_y1);
  if (ImGui::SmallButton(copy.assign)) {
    std::vector<ObjectId> ids;
    if (selection != nullptr)
      for (ObjectId entity : *selection) ids.push_back(entity);
    (void)assign_many134(state, ids, state->selected_layer);
  }
  detail::record_rect134(&local_probe.assign_x0,
                         &local_probe.assign_y0,
                         &local_probe.assign_x1,
                         &local_probe.assign_y1);
  ImGui::SameLine();
  const std::size_t selection_count =
      selection == nullptr ? 0 : selection->size();
  ImGui::TextColored(theme108::to_imvec4(secondary, 1.0f),
                     "%s: %zu", copy.selected,
                     selection_count);

  std::size_t hidden_layers = 0;
  std::size_t locked_layers = 0;
  for (const Layer134& layer : state->layers) {
    if (!layer.visible) ++hidden_layers;
    if (layer.locked) ++locked_layers;
  }
  char footer[256];
  std::snprintf(footer, sizeof(footer),
                "%s: %zu  %s: %zu  %s: %zu  %s: %zu",
                copy.title, state->layers.size(),
                copy.entities, refs.size(), copy.hidden,
                hidden_layers, copy.locked, locked_layers);
  local_probe.footer = footer;
  ImGui::TextColored(theme108::to_imvec4(secondary, 1.0f),
                     "%s", footer);
  if (!state->status.empty()) {
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        theme108::to_imvec4(error_color, 1.0f));
    ImGui::TextWrapped("%s", state->status.c_str());
    ImGui::PopStyleColor();
  }
  if (probe != nullptr) *probe = local_probe;
  return state->status;
}

}  // namespace wf::editor::layers134
