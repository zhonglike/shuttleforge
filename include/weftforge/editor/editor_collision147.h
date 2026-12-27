#pragma once

// Shuttleforge editor step: physics collision
// matrix visualisation data layer
// (one-hundred-forty-seventh cut B group,
// 2026-12-27). The Physics panel (panels78
// draw_physics over physics60) authors collider
// rows with a numeric layer index and a raw
// collision mask and rigid-body rows, but there
// was no way to name the layers, see the whole
// layer-by-layer collision matrix at once, or
// inspect which entities / rigid bodies belong
// to which layer. This cut adds that data layer
// as a section of the existing Physics panel,
// below the rigid-body editor: it is not a new
// panel, it is not registered, the panel
// registry stays 68 and the i18n table stays
// 114; the section copy is English matching the
// panel, so the CJK atlas merge (359) ripple is
// zero. editor_app.cpp is unchanged (reached
// through the existing physics dispatch; the
// collision state lives in panels78
// PhysicsState).
//
// Model: a named layer table (index 0..31, the
// same 32-layer cap physics60 uses, unique
// index and unique name, capacity 32) with a
// default layer at index 0 that always exists
// and cannot be removed, a symmetric
// layer-by-layer collision matrix stored as one
// mask per layer (bit j of layer i's mask is
// the pair i/j; validation requires bit i of
// layer j's mask to agree, so an asymmetric
// matrix is refused by name and a one-way edit
// is refused by name -- the matrix is symmetric
// like physics60 layers_collide), and authored
// entity / rigid-body rows each assigned to a
// layer index, explicitly unassigned (-1), or
// orphaned (the layer they named was removed;
// the row is kept and named, never silently
// reassigned). load_demo147 seeds a disclosed
// authored example. No scene is read and no
// collider is imported: every row is authored
// data.
//
// Queries: collides147(a, b) answers the matrix
// pair for two layer indices (a missing layer
// is withheld by name, never guessed false),
// collides_entities147 answers for two entity
// rows (unassigned / orphan rows withheld by
// name). Layer rows name unused and isolated
// (mask zero, collides with nothing, not even
// itself) layers; entity rows name orphan and
// unassigned rows with their collides-with
// counts withheld (-1), never faked. The
// summary names orphan / unassigned entities
// and isolated layers while they stand.
//
// Every edit is transactional: add layer (at an
// index or the next free index; a new layer
// collides with itself and the default layer),
// remove layer (default refused; entities on
// it become orphans in the same transaction
// and its matrix row/column is cleared),
// rename layer, set / toggle a matrix pair
// (both masks move together), set a layer mask
// (the column is rewritten to match, bits for
// missing layers refused), all pairs on / off,
// add entity / rigid body (on a layer, on the
// default layer, or unassigned; a missing layer
// refused so edits never create orphans),
// remove entity, assign / unassign entity, set
// entity kind, load demo and clear validate a
// candidate state whole and commit only on
// success; a named refusal (duplicate or
// missing layer / entity, default-layer
// removal, one-way matrix edit, asymmetric
// matrix, mask bit for a missing layer,
// capacity, null) leaves the state
// byte-identical (serialize147). Serialization
// is strict text with a strict parser:
// malformed input is refused by name and the
// target state is untouched.
//
// Honest gaps: physics solve / simulation
// NOT_DONE (this is authored matrix data only;
// nothing is stepped, no contact is generated),
// scene / collider import NOT_DONE, collision
// persistence to disk or project files NOT_DONE
// (serialize147 is a canonical in-memory text
// form, not a saved format wired to files);
// real window, real click/drag and GPU
// rendering NOT_VERIFIED (headless injected
// ImGui IO + CPU rasterisation only). A3 is not
// authorized and no AiPolicy is widened here.
// Header-only; needs the vendored ImGui include
// path for the section render.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::collision147 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInPhysicsPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPhysicsSolveDone = false;
inline constexpr bool kSceneImportDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredMatrixOnly = true;
inline constexpr std::size_t kAppPanelCount147 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Same 32-layer cap as physics60 kMaxLayers.
inline constexpr std::size_t kMaxLayers147 = 32;
inline constexpr std::size_t kMaxEntities147 = 4096;
inline constexpr std::size_t kMaxIdLen147 = 64;
inline constexpr int kDefaultLayerIndex147 = 0;
inline constexpr int kUnassignedLayer147 = -1;

enum class EntityKind147 { Entity, RigidBody };

inline const char* entity_kind_name147(
    EntityKind147 kind) {
  switch (kind) {
    case EntityKind147::Entity: return "entity";
    case EntityKind147::RigidBody: return "rigid_body";
  }
  return "unknown";
}

inline bool entity_kind_from_name147(
    const std::string& name, EntityKind147* kind) {
  if (name == "entity")
    *kind = EntityKind147::Entity;
  else if (name == "rigid_body")
    *kind = EntityKind147::RigidBody;
  else
    return false;
  return true;
}

namespace detail {
inline std::string err147(const char* name,
                          const std::string& detail) {
  std::string out = "Collision147";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline bool id_ok147(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen147)
    return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::uint32_t layer_bit147(int index) {
  if (index < 0 ||
      index >= static_cast<int>(kMaxLayers147))
    return 0;
  return 1u << static_cast<unsigned>(index);
}
inline std::string mask_text147(std::uint32_t mask) {
  char buffer[16];
  std::snprintf(buffer, sizeof(buffer), "0x%08x", mask);
  return buffer;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Layer147 {
  int index = 0;  // 0..31, unique
  std::string name;
  // Bit j set = this layer collides with layer
  // j. Symmetric: bit i of layer j's mask must
  // agree (validated whole).
  std::uint32_t mask = 0;
  bool operator==(const Layer147& other) const {
    return index == other.index && name == other.name &&
           mask == other.mask;
  }
};

struct Entity147 {
  std::string id;
  EntityKind147 kind = EntityKind147::Entity;
  // Layer index, kUnassignedLayer147 (-1) when
  // explicitly unassigned, or the index of a
  // removed layer when orphaned (kept and
  // named, never silently reassigned).
  int layer_index = kUnassignedLayer147;
  bool operator==(const Entity147& other) const {
    return id == other.id && kind == other.kind &&
           layer_index == other.layer_index;
  }
};

struct State147 {
  std::vector<Layer147> layers;
  std::vector<Entity147> entities;
  bool authored_matrix_only = true;
  // UI-only, excluded from serialization.
  std::string last_error;
  std::string last_status;
  int query_a = 0;  // layer index for the query line
  int query_b = 1;
};

inline State147 make_default_state147() {
  State147 state;
  Layer147 fallback;
  fallback.index = kDefaultLayerIndex147;
  fallback.name = "default";
  fallback.mask =
      detail::layer_bit147(kDefaultLayerIndex147);
  state.layers.push_back(fallback);
  return state;
}

inline const Layer147* find_layer147(
    const State147& state, int index) {
  for (const Layer147& layer : state.layers)
    if (layer.index == index) return &layer;
  return nullptr;
}

inline const Layer147* find_layer_by_name147(
    const State147& state, const std::string& name) {
  for (const Layer147& layer : state.layers)
    if (layer.name == name) return &layer;
  return nullptr;
}

inline const Entity147* find_entity147(
    const State147& state, const std::string& id) {
  for (const Entity147& entity : state.entities)
    if (entity.id == id) return &entity;
  return nullptr;
}

// ---- Validation ------------------------------------
inline std::string validate_state147(
    const State147& state) {
  if (!state.authored_matrix_only)
    return detail::err147("AuthoredMatrixOnlyRequired",
                          "state");
  if (state.layers.empty() ||
      state.layers.size() > kMaxLayers147)
    return detail::err147(
        "TooManyLayers",
        "layers=" + std::to_string(state.layers.size()));
  if (state.entities.size() > kMaxEntities147)
    return detail::err147(
        "TooManyEntities",
        "entities=" +
            std::to_string(state.entities.size()));
  for (std::size_t i = 0; i < state.layers.size(); ++i) {
    const Layer147& layer = state.layers[i];
    if (layer.index < 0 ||
        layer.index >= static_cast<int>(kMaxLayers147))
      return detail::err147(
          "LayerIndexOutOfRange",
          "layer=" + layer.name + " index=" +
              std::to_string(layer.index));
    if (!detail::id_ok147(layer.name))
      return detail::err147("LayerNameInvalid",
                            "name=" + layer.name);
    for (std::size_t j = i + 1; j < state.layers.size();
         ++j) {
      if (state.layers[j].index == layer.index)
        return detail::err147(
            "DuplicateLayerIndex",
            "index=" + std::to_string(layer.index));
      if (state.layers[j].name == layer.name)
        return detail::err147("DuplicateLayerName",
                              "name=" + layer.name);
    }
  }
  if (find_layer147(state, kDefaultLayerIndex147) ==
      nullptr)
    return detail::err147("DefaultLayerMissing",
                          "index=0");
  // Mask bits may only name layers that exist.
  for (const Layer147& layer : state.layers)
    for (int bit = 0;
         bit < static_cast<int>(kMaxLayers147); ++bit) {
      if ((layer.mask & detail::layer_bit147(bit)) != 0 &&
          find_layer147(state, bit) == nullptr)
        return detail::err147(
            "MaskReferencesMissingLayer",
            "layer=" + layer.name + " bit=" +
                std::to_string(bit));
    }
  // The matrix is symmetric: every pair must
  // agree from both sides.
  for (const Layer147& a : state.layers)
    for (const Layer147& b : state.layers) {
      const bool ab =
          (a.mask & detail::layer_bit147(b.index)) != 0;
      const bool ba =
          (b.mask & detail::layer_bit147(a.index)) != 0;
      if (ab != ba)
        return detail::err147(
            "AsymmetricMatrix",
            "pair=" + a.name + "/" + b.name);
    }
  for (std::size_t i = 0; i < state.entities.size();
       ++i) {
    const Entity147& entity = state.entities[i];
    if (!detail::id_ok147(entity.id))
      return detail::err147("EntityIdInvalid",
                            "id=" + entity.id);
    if (entity.kind != EntityKind147::Entity &&
        entity.kind != EntityKind147::RigidBody)
      return detail::err147("EntityKindUnknown",
                            "entity=" + entity.id);
    if (entity.layer_index < kUnassignedLayer147 ||
        entity.layer_index >=
            static_cast<int>(kMaxLayers147))
      return detail::err147(
          "EntityLayerOutOfRange",
          "entity=" + entity.id + " layer=" +
              std::to_string(entity.layer_index));
    // A layer index naming no layer is an orphan
    // row: representable, named in rows/summary,
    // not a validation failure.
    for (std::size_t j = i + 1;
         j < state.entities.size(); ++j)
      if (state.entities[j].id == entity.id)
        return detail::err147("DuplicateEntity",
                              "id=" + entity.id);
  }
  return "";
}

// ---- Rows and queries ------------------------------
struct LayerRow147 {
  int index = 0;
  std::string name;
  std::uint32_t mask = 0;
  bool is_default = false;
  bool self_collides = false;
  bool isolated = false;  // mask zero
  bool unused = false;    // no entity assigned
  std::size_t entity_count = 0;
  std::size_t rigid_body_count = 0;
  std::vector<std::string> collides_with_names;
  std::string status = "ok";
};

struct EntityRow147 {
  std::string id;
  std::string kind;
  int layer_index = kUnassignedLayer147;
  std::string layer_name;  // empty when not assigned
  bool assigned = false;
  bool orphan = false;
  bool unassigned = false;
  std::vector<std::string> collides_with_layers;
  // Other entities on colliding layers; -1
  // withheld for orphan / unassigned rows.
  long long collides_with_entity_count = -1;
  std::string status = "ok";
};

struct Summary147 {
  std::size_t layer_count = 0;
  std::size_t entity_count = 0;
  std::size_t rigid_body_count = 0;
  std::size_t assigned_count = 0;
  std::size_t orphan_count = 0;
  std::size_t unassigned_count = 0;
  std::size_t isolated_layer_count = 0;
  std::size_t unused_layer_count = 0;
  std::size_t pairs_on = 0;
  std::size_t pairs_total = 0;  // n*(n+1)/2
  double density = 0.0;         // pairs_on/pairs_total
  std::string status = "ok";
};

struct Query147 {
  bool known = false;
  bool collides = false;
  std::string status;
};

inline std::vector<LayerRow147> layer_rows147(
    const State147& state) {
  std::vector<LayerRow147> rows;
  for (const Layer147& layer : state.layers) {
    LayerRow147 row;
    row.index = layer.index;
    row.name = layer.name;
    row.mask = layer.mask;
    row.is_default =
        layer.index == kDefaultLayerIndex147;
    row.self_collides =
        (layer.mask & detail::layer_bit147(layer.index)) !=
        0;
    row.isolated = layer.mask == 0;
    for (const Entity147& entity : state.entities)
      if (entity.layer_index == layer.index) {
        ++row.entity_count;
        if (entity.kind == EntityKind147::RigidBody)
          ++row.rigid_body_count;
      }
    row.unused = row.entity_count == 0;
    for (const Layer147& other : state.layers)
      if ((layer.mask &
           detail::layer_bit147(other.index)) != 0)
        row.collides_with_names.push_back(other.name);
    std::string status;
    if (row.isolated)
      status += detail::err147("IsolatedLayer",
                               "layer=" + layer.name);
    if (row.unused) {
      if (!status.empty()) status += ";";
      status += detail::err147("LayerUnused",
                               "layer=" + layer.name);
    }
    row.status = status.empty() ? "ok" : status;
    rows.push_back(row);
  }
  std::sort(rows.begin(), rows.end(),
            [](const LayerRow147& a, const LayerRow147& b) {
              return a.index < b.index;
            });
  return rows;
}

inline std::vector<EntityRow147> entity_rows147(
    const State147& state) {
  std::vector<EntityRow147> rows;
  for (const Entity147& entity : state.entities) {
    EntityRow147 row;
    row.id = entity.id;
    row.kind = entity_kind_name147(entity.kind);
    row.layer_index = entity.layer_index;
    row.unassigned =
        entity.layer_index == kUnassignedLayer147;
    const Layer147* layer =
        row.unassigned
            ? nullptr
            : find_layer147(state, entity.layer_index);
    row.orphan = !row.unassigned && layer == nullptr;
    row.assigned = layer != nullptr;
    if (row.unassigned) {
      row.status = detail::err147(
          "UnassignedEntity", "entity=" + entity.id);
    } else if (row.orphan) {
      row.status = detail::err147(
          "OrphanEntity",
          "entity=" + entity.id + " layer=" +
              std::to_string(entity.layer_index));
    } else {
      row.layer_name = layer->name;
      for (const Layer147& other : state.layers)
        if ((layer->mask &
             detail::layer_bit147(other.index)) != 0)
          row.collides_with_layers.push_back(other.name);
      long long count = 0;
      for (const Entity147& other : state.entities) {
        if (other.id == entity.id) continue;
        if (other.layer_index < 0) continue;
        if (find_layer147(state, other.layer_index) ==
            nullptr)
          continue;  // orphan rows never counted
        if ((layer->mask &
             detail::layer_bit147(other.layer_index)) != 0)
          ++count;
      }
      row.collides_with_entity_count = count;
      row.status =
          layer->mask == 0
              ? detail::err147("IsolatedLayer",
                               "layer=" + layer->name)
              : "ok";
    }
    rows.push_back(row);
  }
  return rows;
}

inline Summary147 summary147(const State147& state) {
  Summary147 summary;
  summary.layer_count = state.layers.size();
  summary.entity_count = state.entities.size();
  const std::vector<LayerRow147> layers =
      layer_rows147(state);
  for (const LayerRow147& row : layers) {
    if (row.isolated) ++summary.isolated_layer_count;
    if (row.unused) ++summary.unused_layer_count;
  }
  for (const Entity147& entity : state.entities) {
    if (entity.kind == EntityKind147::RigidBody)
      ++summary.rigid_body_count;
    if (entity.layer_index == kUnassignedLayer147)
      ++summary.unassigned_count;
    else if (find_layer147(state, entity.layer_index) ==
             nullptr)
      ++summary.orphan_count;
    else
      ++summary.assigned_count;
  }
  const std::size_t n = state.layers.size();
  summary.pairs_total = n * (n + 1) / 2;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = i; j < n; ++j)
      if ((state.layers[i].mask &
           detail::layer_bit147(
               state.layers[j].index)) != 0)
        ++summary.pairs_on;
  summary.density =
      summary.pairs_total == 0
          ? 0.0
          : static_cast<double>(summary.pairs_on) /
                static_cast<double>(summary.pairs_total);
  std::string status;
  const auto add_issue = [&](const std::string& issue) {
    if (!status.empty()) status += ";";
    status += issue;
  };
  if (summary.orphan_count > 0)
    add_issue(detail::err147(
        "OrphanEntities",
        "count=" + std::to_string(summary.orphan_count)));
  if (summary.unassigned_count > 0)
    add_issue(detail::err147(
        "UnassignedEntities",
        "count=" +
            std::to_string(summary.unassigned_count)));
  for (const LayerRow147& row : layers)
    if (row.isolated)
      add_issue(detail::err147("IsolatedLayer",
                               "layer=" + row.name));
  summary.status = status.empty() ? "ok" : status;
  return summary;
}

// Matrix query: collides(a, b) for layer indices.
// A missing layer withholds the answer by name;
// it is never guessed false.
inline Query147 collides147(const State147& state, int a,
                            int b) {
  Query147 query;
  const Layer147* layer_a = find_layer147(state, a);
  const Layer147* layer_b = find_layer147(state, b);
  if (layer_a == nullptr || layer_b == nullptr) {
    query.status = detail::err147(
        "LayerMissing",
        "pair=" + std::to_string(a) + "/" +
            std::to_string(b));
    return query;
  }
  query.known = true;
  query.collides =
      (layer_a->mask & detail::layer_bit147(b)) != 0;
  query.status = query.collides ? "collides" : "no_collision";
  return query;
}

// Entity-pair query through their layers.
// Unassigned / orphan rows withhold by name.
inline Query147 collides_entities147(
    const State147& state, const std::string& id_a,
    const std::string& id_b) {
  Query147 query;
  const Entity147* a = find_entity147(state, id_a);
  const Entity147* b = find_entity147(state, id_b);
  if (a == nullptr || b == nullptr) {
    query.status = detail::err147(
        "EntityMissing", "pair=" + id_a + "/" + id_b);
    return query;
  }
  if (a->layer_index == kUnassignedLayer147 ||
      b->layer_index == kUnassignedLayer147) {
    query.status = detail::err147(
        "UnassignedEntity", "pair=" + id_a + "/" + id_b);
    return query;
  }
  if (find_layer147(state, a->layer_index) == nullptr ||
      find_layer147(state, b->layer_index) == nullptr) {
    query.status = detail::err147(
        "OrphanEntity", "pair=" + id_a + "/" + id_b);
    return query;
  }
  return collides147(state, a->layer_index,
                     b->layer_index);
}

// Layer mask, or -1 when the layer is missing.
inline long long layer_mask147(const State147& state,
                               int index) {
  const Layer147* layer = find_layer147(state, index);
  if (layer == nullptr) return -1;
  return static_cast<long long>(layer->mask);
}

// ---- Serialization ---------------------------------
inline std::string serialize147(const State147& state) {
  std::string out = "weftforge-collision147 1\n";
  out += "settings default_layer=" +
         std::to_string(kDefaultLayerIndex147);
  out += state.authored_matrix_only
             ? " authored_matrix_only=1\n"
             : " authored_matrix_only=0\n";
  std::vector<Layer147> layers = state.layers;
  std::sort(layers.begin(), layers.end(),
            [](const Layer147& a, const Layer147& b) {
              return a.index < b.index;
            });
  out += "layers count=" + std::to_string(layers.size()) +
         "\n";
  for (const Layer147& layer : layers) {
    out += "layer index=" + std::to_string(layer.index);
    out += " name=" + layer.name;
    out += " mask=" + detail::mask_text147(layer.mask);
    out += "\n";
  }
  out += "entities count=" +
         std::to_string(state.entities.size()) + "\n";
  for (const Entity147& entity : state.entities) {
    out += "entity id=" + entity.id;
    out += " kind=";
    out += entity_kind_name147(entity.kind);
    out += " layer=" + std::to_string(entity.layer_index);
    out += "\n";
  }
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines147(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields147(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
inline bool field147(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return !value->empty();
}
inline bool parse_count147(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline bool parse_signed147(const std::string& text,
                            int* value) {
  if (text.empty() || text.size() > 11) return false;
  std::size_t at = 0;
  bool negative = false;
  if (text[0] == '-') {
    negative = true;
    at = 1;
    if (text.size() == 1) return false;
  }
  long long parsed = 0;
  for (; at < text.size(); ++at) {
    const char c = text[at];
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + (c - '0');
    if (parsed > 1000000) return false;
  }
  *value = static_cast<int>(negative ? -parsed : parsed);
  return true;
}
// Strict mask: exactly 0x plus eight hex digits,
// the serialize147 form.
inline bool parse_mask147(const std::string& text,
                          std::uint32_t* value) {
  if (text.size() != 10 || text[0] != '0' ||
      text[1] != 'x')
    return false;
  std::uint32_t parsed = 0;
  for (std::size_t i = 2; i < text.size(); ++i) {
    const char c = text[i];
    unsigned digit = 0;
    if (c >= '0' && c <= '9')
      digit = static_cast<unsigned>(c - '0');
    else if (c >= 'a' && c <= 'f')
      digit = static_cast<unsigned>(c - 'a') + 10u;
    else
      return false;
    parsed = (parsed << 4) | digit;
  }
  *value = parsed;
  return true;
}
inline std::string malformed147(const std::string& where) {
  return err147("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, masks
// in canonical hex, no trailing lines,
// authored_matrix_only must be 1, and the whole
// candidate must validate (symmetry, default
// layer, unique index/name/id). Any malformation
// is refused by name and the target state is
// left byte-identical.
inline std::string deserialize147(const std::string& text,
                                  State147* state) {
  if (state == nullptr)
    return detail::err147("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines147(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields147(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() ||
      lines[0] != "weftforge-collision147 1")
    return detail::malformed147("header");
  at = 1;
  State147 candidate;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  candidate.query_a = state->query_a;
  candidate.query_b = state->query_b;
  {
    const std::vector<std::string> fields = next_fields();
    std::string fallback;
    std::string authored;
    int fallback_value = -1;
    if (fields.size() != 3 || fields[0] != "settings" ||
        !detail::field147(fields, 1, "default_layer",
                          &fallback) ||
        !detail::field147(fields, 2,
                          "authored_matrix_only",
                          &authored) ||
        !detail::parse_signed147(fallback,
                                 &fallback_value))
      return detail::malformed147("settings_line");
    if (authored != "1")
      return detail::err147("AuthoredMatrixOnlyRequired",
                            "settings");
    candidate.authored_matrix_only = true;
    if (fallback_value != kDefaultLayerIndex147)
      return detail::err147(
          "DefaultLayerOutOfRange",
          "default_layer=" + std::to_string(fallback_value));
  }
  std::size_t layer_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "layers" ||
        !detail::field147(fields, 1, "count", &count) ||
        !detail::parse_count147(count, &layer_count))
      return detail::malformed147("layers_line");
  }
  if (layer_count > kMaxLayers147)
    return detail::err147(
        "TooManyLayers",
        "layers=" + std::to_string(layer_count));
  for (std::size_t i = 0; i < layer_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string index;
    std::string name;
    std::string mask;
    Layer147 layer;
    if (fields.size() != 4 || fields[0] != "layer" ||
        !detail::field147(fields, 1, "index", &index) ||
        !detail::field147(fields, 2, "name", &name) ||
        !detail::field147(fields, 3, "mask", &mask) ||
        !detail::parse_signed147(index, &layer.index) ||
        !detail::parse_mask147(mask, &layer.mask))
      return detail::malformed147(
          "layer_line=" + std::to_string(i));
    layer.name = name;
    candidate.layers.push_back(layer);
  }
  std::size_t entity_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "entities" ||
        !detail::field147(fields, 1, "count", &count) ||
        !detail::parse_count147(count, &entity_count))
      return detail::malformed147("entities_line");
  }
  if (entity_count > kMaxEntities147)
    return detail::err147(
        "TooManyEntities",
        "entities=" + std::to_string(entity_count));
  for (std::size_t i = 0; i < entity_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    std::string kind;
    std::string layer;
    Entity147 entity;
    if (fields.size() != 4 || fields[0] != "entity" ||
        !detail::field147(fields, 1, "id", &id) ||
        !detail::field147(fields, 2, "kind", &kind) ||
        !detail::field147(fields, 3, "layer", &layer) ||
        !detail::parse_signed147(layer,
                                 &entity.layer_index))
      return detail::malformed147(
          "entity_line=" + std::to_string(i));
    if (!entity_kind_from_name147(kind, &entity.kind))
      return detail::err147("EntityKindUnknown",
                            "kind=" + kind);
    entity.id = id;
    candidate.entities.push_back(entity);
  }
  if (at >= lines.size() || lines[at] != "end")
    return detail::malformed147("end_line");
  ++at;
  if (at != lines.size())
    return detail::malformed147(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  const std::string valid = validate_state147(candidate);
  if (!valid.empty()) return valid;
  *state = std::move(candidate);
  return "";
}

namespace detail {
// Commit a candidate only when it validates whole;
// on refusal the state is untouched. UI fields
// carry over.
inline std::string commit147(State147* state,
                             State147 candidate) {
  const std::string valid = validate_state147(candidate);
  if (!valid.empty()) return valid;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  candidate.query_a = state->query_a;
  candidate.query_b = state->query_b;
  *state = std::move(candidate);
  return "";
}
inline Layer147* mutable_layer147(State147* state,
                                  int index) {
  for (Layer147& layer : state->layers)
    if (layer.index == index) return &layer;
  return nullptr;
}
inline Entity147* mutable_entity147(
    State147* state, const std::string& id) {
  for (Entity147& entity : state->entities)
    if (entity.id == id) return &entity;
  return nullptr;
}
// Set one symmetric pair inside a candidate: both
// masks move together, always.
inline void set_pair_bits147(State147* candidate, int a,
                             int b, bool on) {
  Layer147* layer_a = mutable_layer147(candidate, a);
  Layer147* layer_b = mutable_layer147(candidate, b);
  if (layer_a == nullptr || layer_b == nullptr) return;
  if (on) {
    layer_a->mask |= layer_bit147(b);
    layer_b->mask |= layer_bit147(a);
  } else {
    layer_a->mask &= ~layer_bit147(b);
    layer_b->mask &= ~layer_bit147(a);
  }
}
}  // namespace detail

// ---- Transactional edits ---------------------------
inline std::string add_layer147(State147* state, int index,
                                const std::string& name) {
  if (state == nullptr)
    return detail::err147("NullTarget", "add_layer");
  if (index < 0 ||
      index >= static_cast<int>(kMaxLayers147))
    return detail::err147(
        "LayerIndexOutOfRange",
        "index=" + std::to_string(index));
  if (!detail::id_ok147(name))
    return detail::err147("LayerNameInvalid",
                          "name=" + name);
  if (state->layers.size() >= kMaxLayers147)
    return detail::err147(
        "TooManyLayers",
        "layers=" + std::to_string(state->layers.size()));
  if (find_layer147(*state, index) != nullptr)
    return detail::err147("DuplicateLayerIndex",
                          "index=" + std::to_string(index));
  if (find_layer_by_name147(*state, name) != nullptr)
    return detail::err147("DuplicateLayerName",
                          "name=" + name);
  State147 candidate = *state;
  Layer147 layer;
  layer.index = index;
  layer.name = name;
  // A new layer collides with itself and with the
  // default layer; every other pair starts off.
  layer.mask = detail::layer_bit147(index) |
               detail::layer_bit147(kDefaultLayerIndex147);
  candidate.layers.push_back(layer);
  detail::set_pair_bits147(&candidate, index,
                           kDefaultLayerIndex147, true);
  return detail::commit147(state, std::move(candidate));
}

inline std::string add_layer_next147(
    State147* state, const std::string& name) {
  if (state == nullptr)
    return detail::err147("NullTarget", "add_layer_next");
  for (int index = 0;
       index < static_cast<int>(kMaxLayers147); ++index)
    if (find_layer147(*state, index) == nullptr)
      return add_layer147(state, index, name);
  return detail::err147(
      "TooManyLayers",
      "layers=" + std::to_string(state->layers.size()));
}

// Removing a layer orphans its entities in the
// same transaction (rows kept and named) and
// clears its matrix row/column everywhere. The
// default layer cannot be removed.
inline std::string remove_layer147(State147* state,
                                   int index) {
  if (state == nullptr)
    return detail::err147("NullTarget", "remove_layer");
  if (index == kDefaultLayerIndex147)
    return detail::err147("DefaultLayerRemovalRefused",
                          "index=0");
  if (find_layer147(*state, index) == nullptr)
    return detail::err147("LayerMissing",
                          "index=" + std::to_string(index));
  State147 candidate = *state;
  candidate.layers.erase(
      std::remove_if(candidate.layers.begin(),
                     candidate.layers.end(),
                     [&](const Layer147& layer) {
                       return layer.index == index;
                     }),
      candidate.layers.end());
  for (Layer147& layer : candidate.layers)
    layer.mask &= ~detail::layer_bit147(index);
  return detail::commit147(state, std::move(candidate));
}

inline std::string rename_layer147(
    State147* state, int index, const std::string& name) {
  if (state == nullptr)
    return detail::err147("NullTarget", "rename_layer");
  if (find_layer147(*state, index) == nullptr)
    return detail::err147("LayerMissing",
                          "index=" + std::to_string(index));
  if (!detail::id_ok147(name))
    return detail::err147("LayerNameInvalid",
                          "name=" + name);
  const Layer147* clash =
      find_layer_by_name147(*state, name);
  if (clash != nullptr && clash->index != index)
    return detail::err147("DuplicateLayerName",
                          "name=" + name);
  State147 candidate = *state;
  detail::mutable_layer147(&candidate, index)->name = name;
  return detail::commit147(state, std::move(candidate));
}

// Symmetric pair edit: both masks move together.
inline std::string set_pair147(State147* state, int a,
                               int b, bool on) {
  if (state == nullptr)
    return detail::err147("NullTarget", "set_pair");
  if (find_layer147(*state, a) == nullptr ||
      find_layer147(*state, b) == nullptr)
    return detail::err147(
        "LayerMissing",
        "pair=" + std::to_string(a) + "/" +
            std::to_string(b));
  State147 candidate = *state;
  detail::set_pair_bits147(&candidate, a, b, on);
  return detail::commit147(state, std::move(candidate));
}

inline std::string toggle_pair147(State147* state, int a,
                                  int b) {
  if (state == nullptr)
    return detail::err147("NullTarget", "toggle_pair");
  const Query147 query = collides147(*state, a, b);
  if (!query.known) return query.status;
  return set_pair147(state, a, b, !query.collides);
}

// The matrix is symmetric (like physics60
// layers_collide): a one-way edit is refused by
// name, never half-applied.
inline std::string set_pair_one_way147(State147* state,
                                       int a, int b,
                                       bool on) {
  (void)on;
  if (state == nullptr)
    return detail::err147("NullTarget",
                          "set_pair_one_way");
  return detail::err147(
      "OneWayMatrixRefused",
      "pair=" + std::to_string(a) + "/" +
          std::to_string(b) + " matrix_is_symmetric");
}

// Set one layer's whole mask; the column in every
// other layer is rewritten to match, so symmetry
// holds by construction. Bits naming missing
// layers are refused.
inline std::string set_layer_mask147(State147* state,
                                     int index,
                                     std::uint32_t mask) {
  if (state == nullptr)
    return detail::err147("NullTarget", "set_layer_mask");
  if (find_layer147(*state, index) == nullptr)
    return detail::err147("LayerMissing",
                          "index=" + std::to_string(index));
  for (int bit = 0; bit < static_cast<int>(kMaxLayers147);
       ++bit)
    if ((mask & detail::layer_bit147(bit)) != 0 &&
        find_layer147(*state, bit) == nullptr)
      return detail::err147(
          "MaskReferencesMissingLayer",
          "index=" + std::to_string(index) + " bit=" +
              std::to_string(bit));
  State147 candidate = *state;
  for (const Layer147& other : state->layers)
    detail::set_pair_bits147(
        &candidate, index, other.index,
        (mask & detail::layer_bit147(other.index)) != 0);
  return detail::commit147(state, std::move(candidate));
}

inline std::string set_all_pairs147(State147* state,
                                    bool on) {
  if (state == nullptr)
    return detail::err147("NullTarget", "set_all_pairs");
  State147 candidate = *state;
  for (const Layer147& a : state->layers)
    for (const Layer147& b : state->layers)
      detail::set_pair_bits147(&candidate, a.index,
                               b.index, on);
  return detail::commit147(state, std::move(candidate));
}

inline std::string add_entity147(State147* state,
                                 const std::string& id,
                                 EntityKind147 kind,
                                 int layer_index) {
  if (state == nullptr)
    return detail::err147("NullTarget", "add_entity");
  if (!detail::id_ok147(id))
    return detail::err147("EntityIdInvalid", "id=" + id);
  if (kind != EntityKind147::Entity &&
      kind != EntityKind147::RigidBody)
    return detail::err147("EntityKindUnknown",
                          "entity=" + id);
  if (state->entities.size() >= kMaxEntities147)
    return detail::err147(
        "TooManyEntities",
        "entities=" +
            std::to_string(state->entities.size()));
  if (find_entity147(*state, id) != nullptr)
    return detail::err147("DuplicateEntity", "id=" + id);
  // Edits never create orphans: a named layer must
  // exist; -1 is the explicit unassigned row.
  if (layer_index != kUnassignedLayer147 &&
      find_layer147(*state, layer_index) == nullptr)
    return detail::err147(
        "LayerMissing",
        "entity=" + id + " layer=" +
            std::to_string(layer_index));
  State147 candidate = *state;
  Entity147 entity;
  entity.id = id;
  entity.kind = kind;
  entity.layer_index = layer_index;
  candidate.entities.push_back(entity);
  return detail::commit147(state, std::move(candidate));
}

inline std::string add_entity_default147(
    State147* state, const std::string& id,
    EntityKind147 kind) {
  return add_entity147(state, id, kind,
                       kDefaultLayerIndex147);
}

inline std::string remove_entity147(State147* state,
                                    const std::string& id) {
  if (state == nullptr)
    return detail::err147("NullTarget", "remove_entity");
  if (find_entity147(*state, id) == nullptr)
    return detail::err147("EntityMissing", "id=" + id);
  State147 candidate = *state;
  candidate.entities.erase(
      std::remove_if(candidate.entities.begin(),
                     candidate.entities.end(),
                     [&](const Entity147& entity) {
                       return entity.id == id;
                     }),
      candidate.entities.end());
  return detail::commit147(state, std::move(candidate));
}

inline std::string assign_entity147(State147* state,
                                    const std::string& id,
                                    int layer_index) {
  if (state == nullptr)
    return detail::err147("NullTarget", "assign_entity");
  if (find_entity147(*state, id) == nullptr)
    return detail::err147("EntityMissing", "id=" + id);
  if (find_layer147(*state, layer_index) == nullptr)
    return detail::err147(
        "LayerMissing",
        "entity=" + id + " layer=" +
            std::to_string(layer_index));
  State147 candidate = *state;
  detail::mutable_entity147(&candidate, id)->layer_index =
      layer_index;
  return detail::commit147(state, std::move(candidate));
}

inline std::string unassign_entity147(
    State147* state, const std::string& id) {
  if (state == nullptr)
    return detail::err147("NullTarget",
                          "unassign_entity");
  if (find_entity147(*state, id) == nullptr)
    return detail::err147("EntityMissing", "id=" + id);
  State147 candidate = *state;
  detail::mutable_entity147(&candidate, id)->layer_index =
      kUnassignedLayer147;
  return detail::commit147(state, std::move(candidate));
}

inline std::string set_entity_kind147(State147* state,
                                      const std::string& id,
                                      EntityKind147 kind) {
  if (state == nullptr)
    return detail::err147("NullTarget", "set_entity_kind");
  if (find_entity147(*state, id) == nullptr)
    return detail::err147("EntityMissing", "id=" + id);
  if (kind != EntityKind147::Entity &&
      kind != EntityKind147::RigidBody)
    return detail::err147("EntityKindUnknown",
                          "entity=" + id);
  State147 candidate = *state;
  detail::mutable_entity147(&candidate, id)->kind = kind;
  return detail::commit147(state, std::move(candidate));
}

inline std::string clear147(State147* state) {
  if (state == nullptr)
    return detail::err147("NullTarget", "clear");
  return detail::commit147(state,
                           make_default_state147());
}

// Disclosed authored example: 6 named layers
// (default / player / enemy / projectile /
// trigger_zone / ghost), a symmetric matrix with
// 8 of 21 pairs on, 7 entity / rigid-body rows
// (5 assigned, stray unassigned, old_prop
// orphaned on removed layer 6), ghost isolated
// and unused. Nothing is imported or solved.
inline std::string load_demo147(State147* state) {
  if (state == nullptr)
    return detail::err147("NullTarget", "load_demo");
  State147 candidate = make_default_state147();
  const auto add_layer = [&](int index, const char* name) {
    Layer147 layer;
    layer.index = index;
    layer.name = name;
    candidate.layers.push_back(layer);
  };
  add_layer(1, "player");
  add_layer(2, "enemy");
  add_layer(3, "projectile");
  add_layer(4, "trigger_zone");
  add_layer(5, "ghost");
  for (Layer147& layer : candidate.layers) layer.mask = 0;
  const int pairs[][2] = {{0, 0}, {0, 1}, {0, 2},
                          {0, 3}, {1, 2}, {1, 4},
                          {2, 2}, {2, 3}};
  for (const auto& pair : pairs)
    detail::set_pair_bits147(&candidate, pair[0], pair[1],
                             true);
  const auto add_entity = [&](const char* id,
                              EntityKind147 kind,
                              int layer_index) {
    Entity147 entity;
    entity.id = id;
    entity.kind = kind;
    entity.layer_index = layer_index;
    candidate.entities.push_back(entity);
  };
  add_entity("hero", EntityKind147::Entity, 1);
  add_entity("crate", EntityKind147::RigidBody, 0);
  add_entity("slime", EntityKind147::RigidBody, 2);
  add_entity("arrow", EntityKind147::Entity, 3);
  add_entity("zone_a", EntityKind147::Entity, 4);
  add_entity("stray", EntityKind147::Entity,
             kUnassignedLayer147);
  // Orphan row: layer 6 is not in the table (as
  // after a remove_layer147), kept and named.
  add_entity("old_prop", EntityKind147::RigidBody, 6);
  return detail::commit147(state, std::move(candidate));
}

inline std::string claim_physics_solve147() {
  return detail::err147("PhysicsSolveNotDone",
                        "collision147");
}
inline std::string claim_scene_import147() {
  return detail::err147("SceneImportNotDone",
                        "collision147");
}
inline std::string claim_persistence147() {
  return detail::err147("PersistenceNotDone",
                        "collision147");
}
inline std::string claim_real_gpu147() {
  return detail::err147("RealGpuNotVerified",
                        "collision147");
}

inline std::string describe147(const State147& state) {
  const Summary147 summary = summary147(state);
  std::string out = "collision147 layers=";
  out += std::to_string(summary.layer_count);
  out += " entities=" +
         std::to_string(summary.entity_count);
  out += " rigid_bodies=" +
         std::to_string(summary.rigid_body_count);
  out += " assigned=" +
         std::to_string(summary.assigned_count);
  out += " orphan=" + std::to_string(summary.orphan_count);
  out += " unassigned=" +
         std::to_string(summary.unassigned_count);
  char pairs[96];
  std::snprintf(pairs, sizeof(pairs),
                " pairs_on=%zu/%zu density=%.4g",
                summary.pairs_on, summary.pairs_total,
                summary.density);
  out += pairs;
  out += " authored_matrix_only=true";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " physics_solve=NOT_DONE";
  out += " scene_import=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Physics panel; drawn
// inside draw_physics below the rigid-body
// editor. Controls edit through the
// transactional API above; the canvas draws the
// layer-by-layer matrix grid (on / off /
// diagonal, isolated rows named), the checkbox
// grid edits symmetric pairs, and the tables
// draw layer rows and entity / rigid-body
// assignment rows with orphan / unassigned rows
// named. Authored data only: no physics is
// solved and no scene is imported (NOT_DONE).

struct Probe147 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t layer_count = 0;
  std::size_t entity_count = 0;
  std::size_t assigned_count = 0;
  std::size_t orphan_count = 0;
  std::size_t unassigned_count = 0;
  std::size_t pairs_on = 0;
  std::size_t pairs_total = 0;
  bool authored_matrix_only = true;
  Summary147 summary;
  std::vector<LayerRow147> layer_rows;
  std::vector<EntityRow147> entity_rows;
};

struct SectionResult147 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t layer_rows_shown = 0;
  std::size_t matrix_cells_shown = 0;
};

namespace detail {
inline void apply_edit147(State147* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text147(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "ok");
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_name147(const State147& state,
                                  const char* prefix) {
  for (int n = 1;; ++n) {
    const std::string name =
        std::string(prefix) + "_" + std::to_string(n);
    if (find_layer_by_name147(state, name) == nullptr &&
        find_entity147(state, name) == nullptr)
      return name;
  }
}
}  // namespace detail

inline SectionResult147 render_section147(
    State147* state, Probe147* probe = nullptr) {
  SectionResult147 result;
  Probe147 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe147();
  if (state == nullptr) {
    result.error =
        detail::err147("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Collision matrix (authored only)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Collision matrix (authored only)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Physics; authored_matrix_only, "
      "physics solve NOT_DONE, scene import "
      "NOT_DONE, real window NOT_VERIFIED)");

  // Authored demo / clear and bulk pair edits
  // through the transactional API; a refusal
  // stands by name below.
  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit147(
        state, load_demo147(state),
        "loaded authored demo (6 layers, 7 entity / "
        "rigid-body rows, nothing imported, nothing "
        "solved)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit147(state, clear147(state),
                          "cleared to the default layer");
  ImGui::SameLine();
  if (ImGui::SmallButton("All Pairs On"))
    detail::apply_edit147(state,
                          set_all_pairs147(state, true),
                          "all matrix pairs on");
  ImGui::SameLine();
  if (ImGui::SmallButton("All Pairs Off"))
    detail::apply_edit147(
        state, set_all_pairs147(state, false),
        "all matrix pairs off (every layer isolated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Layer")) {
    const std::string name =
        detail::unique_name147(*state, "layer");
    detail::apply_edit147(
        state, add_layer_next147(state, name),
        "added layer " + name +
            " (collides with itself and default)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Rigid Body (default)")) {
    const std::string name =
        detail::unique_name147(*state, "body");
    detail::apply_edit147(
        state,
        add_entity_default147(state, name,
                              EntityKind147::RigidBody),
        "added rigid body " + name + " on default");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Unassigned Entity")) {
    const std::string name =
        detail::unique_name147(*state, "entity");
    detail::apply_edit147(
        state,
        add_entity147(state, name, EntityKind147::Entity,
                      kUnassignedLayer147),
        "added unassigned entity " + name);
  }

  const std::vector<LayerRow147> layer_rows =
      layer_rows147(*state);
  const std::vector<EntityRow147> entity_rows =
      entity_rows147(*state);
  const Summary147 summary = summary147(*state);
  probe->layer_rows = layer_rows;
  probe->entity_rows = entity_rows;
  probe->summary = summary;
  probe->layer_count = summary.layer_count;
  probe->entity_count = summary.entity_count;
  probe->assigned_count = summary.assigned_count;
  probe->orphan_count = summary.orphan_count;
  probe->unassigned_count = summary.unassigned_count;
  probe->pairs_on = summary.pairs_on;
  probe->pairs_total = summary.pairs_total;
  probe->authored_matrix_only =
      state->authored_matrix_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu named layers (cap %zu, default layer 0), "
      "%zu entity / rigid-body rows (%zu rigid "
      "bodies, %zu assigned, %zu orphan, %zu "
      "unassigned), matrix pairs on %zu/%zu, "
      "density %.4g, summary %s",
      summary.layer_count, kMaxLayers147,
      summary.entity_count, summary.rigid_body_count,
      summary.assigned_count, summary.orphan_count,
      summary.unassigned_count, summary.pairs_on,
      summary.pairs_total, summary.density,
      summary.status.c_str());
  ImGui::PopStyleColor();

  // Matrix query line: collides(a, b) by layer
  // index combo; a missing layer withholds.
  {
    const auto layer_combo = [&](const char* label,
                                 int* index) {
      const Layer147* current =
          find_layer147(*state, *index);
      const std::string preview =
          current == nullptr
              ? std::to_string(*index) + " (missing)"
              : std::to_string(current->index) + " " +
                    current->name;
      ImGui::SetNextItemWidth(170.0f);
      if (ImGui::BeginCombo(label, preview.c_str())) {
        for (const LayerRow147& row : layer_rows) {
          const std::string item =
              std::to_string(row.index) + " " + row.name;
          if (ImGui::Selectable(item.c_str(),
                                row.index == *index))
            *index = row.index;
        }
        ImGui::EndCombo();
      }
    };
    layer_combo("Query layer A", &state->query_a);
    ImGui::SameLine();
    layer_combo("Query layer B", &state->query_b);
    ImGui::SameLine();
    const Query147 query =
        collides147(*state, state->query_a, state->query_b);
    if (!query.known)
      ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                         "collides withheld: %s",
                         query.status.c_str());
    else if (query.collides)
      ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                         "collides(%d, %d) = true",
                         state->query_a, state->query_b);
    else
      ImGui::TextDisabled("collides(%d, %d) = false",
                          state->query_a, state->query_b);
  }

  // Matrix canvas: one cell per layer pair,
  // symmetric by construction; diagonal cells
  // are self-collision, isolated rows read as a
  // full off row. Preview drawing only.
  const float cell = 36.0f;
  const float label_w = 150.0f;
  const float canvas_h =
      30.0f + cell * static_cast<float>(layer_rows.size()) +
      8.0f;
  if (ImGui::BeginChild(
          "##collision147_canvas", ImVec2(0.0f, canvas_h),
          true,
          ImGuiWindowFlags_NoScrollbar |
              ImGuiWindowFlags_NoScrollWithMouse)) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 grid(origin.x + label_w, origin.y + 26.0f);
    draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                  IM_COL32(215, 218, 226, 255),
                  "layer \\ layer");
    for (std::size_t j = 0; j < layer_rows.size(); ++j) {
      char head[16];
      std::snprintf(head, sizeof(head), "%d",
                    layer_rows[j].index);
      draw->AddText(
          ImVec2(grid.x + cell * static_cast<float>(j) +
                     12.0f,
                 origin.y + 6.0f),
          IM_COL32(215, 218, 226, 255), head);
    }
    for (std::size_t i = 0; i < layer_rows.size(); ++i) {
      const LayerRow147& row = layer_rows[i];
      const float y = grid.y + cell * static_cast<float>(i);
      char label[96];
      std::snprintf(label, sizeof(label), "%d %s%s%s",
                    row.index, row.name.c_str(),
                    row.is_default ? " (default)" : "",
                    row.isolated ? " ISOLATED" : "");
      draw->AddText(
          ImVec2(origin.x + 4.0f, y + 10.0f),
          row.isolated ? IM_COL32(255, 150, 110, 255)
                       : IM_COL32(215, 218, 226, 255),
          label);
      for (std::size_t j = 0; j < layer_rows.size(); ++j) {
        const bool on =
            (row.mask & detail::layer_bit147(
                            layer_rows[j].index)) != 0;
        const ImVec2 cell_min(
            grid.x + cell * static_cast<float>(j), y);
        const ImVec2 cell_max(cell_min.x + cell - 3.0f,
                              cell_min.y + cell - 3.0f);
        ImU32 colour = IM_COL32(42, 45, 56, 255);
        if (on && i == j)
          colour = IM_COL32(90, 170, 235, 255);
        else if (on)
          colour = IM_COL32(90, 200, 110, 255);
        draw->AddRectFilled(cell_min, cell_max, colour);
        draw->AddRect(cell_min, cell_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        draw->AddText(
            ImVec2(cell_min.x + 11.0f, cell_min.y + 9.0f),
            on ? IM_COL32(10, 14, 10, 255)
               : IM_COL32(120, 126, 140, 255),
            on ? "1" : "0");
        ++result.matrix_cells_shown;
      }
    }
    const float legend_x =
        grid.x + cell * static_cast<float>(layer_rows.size()) +
        20.0f;
    float legend_y = grid.y;
    const auto legend = [&](ImU32 colour,
                            const char* text) {
      draw->AddRectFilled(
          ImVec2(legend_x, legend_y),
          ImVec2(legend_x + 16.0f, legend_y + 16.0f),
          colour);
      draw->AddText(ImVec2(legend_x + 22.0f, legend_y),
                    IM_COL32(215, 218, 226, 255), text);
      legend_y += 24.0f;
    };
    legend(IM_COL32(90, 200, 110, 255), "pair collides");
    legend(IM_COL32(90, 170, 235, 255),
           "self-collision (diagonal)");
    legend(IM_COL32(42, 45, 56, 255), "no collision");
    draw->AddText(ImVec2(legend_x, legend_y + 8.0f),
                  IM_COL32(160, 165, 178, 255),
                  "symmetric matrix; one-way\n"
                  "edits refused by name;\n"
                  "no physics solved");
  }
  ImGui::EndChild();

  // Checkbox grid edits symmetric pairs through
  // set_pair147 (both triangles show the same
  // value; editing either moves both masks).
  if (layer_rows.size() <= 10 &&
      ImGui::BeginTable("##collision147_grid",
                        static_cast<int>(layer_rows.size()) +
                            1,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Edit pair", ImGuiTableColumnFlags_WidthFixed,
        150.0f);
    for (const LayerRow147& row : layer_rows) {
      char head[96];
      std::snprintf(head, sizeof(head), "%d %s", row.index,
                    row.name.c_str());
      ImGui::TableSetupColumn(
          head, ImGuiTableColumnFlags_WidthFixed, 74.0f);
    }
    ImGui::TableHeadersRow();
    for (const LayerRow147& row : layer_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%d %s", row.index, row.name.c_str());
      for (std::size_t j = 0; j < layer_rows.size(); ++j) {
        ImGui::TableSetColumnIndex(
            static_cast<int>(j) + 1);
        bool on =
            (row.mask & detail::layer_bit147(
                            layer_rows[j].index)) != 0;
        char id[48];
        std::snprintf(id, sizeof(id), "##pair_%d_%d",
                      row.index, layer_rows[j].index);
        if (ImGui::Checkbox(id, &on))
          detail::apply_edit147(
              state,
              set_pair147(state, row.index,
                          layer_rows[j].index, on),
              "matrix pair updated (symmetric)");
      }
    }
    ImGui::EndTable();
  } else if (layer_rows.size() > 10) {
    ImGui::TextDisabled(
        "Checkbox grid withheld past 10 layers; the "
        "canvas above still shows the whole matrix");
  }

  // Layer rows; unused / isolated named.
  if (!layer_rows.empty() &&
      ImGui::BeginTable("##collision147_layers", 7,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Layer", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Mask", ImGuiTableColumnFlags_WidthFixed, 100.0f);
    ImGui::TableSetupColumn(
        "Entities", ImGuiTableColumnFlags_WidthFixed,
        80.0f);
    ImGui::TableSetupColumn(
        "Rigid bodies", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Self", ImGuiTableColumnFlags_WidthFixed, 60.0f);
    ImGui::TableSetupColumn(
        "Collides with", ImGuiTableColumnFlags_WidthFixed,
        260.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LayerRow147& row : layer_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%d %s%s", row.index, row.name.c_str(),
                  row.is_default ? " (default)" : "");
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(
          detail::mask_text147(row.mask).c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%zu", row.entity_count);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%zu", row.rigid_body_count);
      ImGui::TableSetColumnIndex(4);
      ImGui::TextUnformatted(row.self_collides ? "yes"
                                               : "no");
      ImGui::TableSetColumnIndex(5);
      std::string with;
      for (const std::string& name :
           row.collides_with_names) {
        if (!with.empty()) with += " ";
        with += name;
      }
      if (with.empty()) with = "(none)";
      ImGui::TextWrapped("%s", with.c_str());
      ImGui::TableSetColumnIndex(6);
      detail::status_text147(row.status);
      ++result.layer_rows_shown;
    }
    ImGui::EndTable();
  }

  // Entity / rigid-body assignment rows; orphan
  // and unassigned rows named, counts withheld.
  if (entity_rows.empty()) {
    ImGui::TextDisabled(
        "No entity / rigid-body rows; load the "
        "authored demo above (none is invented)");
  } else if (ImGui::BeginTable(
                 "##collision147_entities", 6,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Entity", ImGuiTableColumnFlags_WidthFixed,
        130.0f);
    ImGui::TableSetupColumn(
        "Kind", ImGuiTableColumnFlags_WidthFixed, 100.0f);
    ImGui::TableSetupColumn(
        "Layer", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Collides with layers",
        ImGuiTableColumnFlags_WidthFixed, 260.0f);
    ImGui::TableSetupColumn(
        "Entities hit", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const EntityRow147& row : entity_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      if (row.assigned)
        ImGui::Text("%d %s", row.layer_index,
                    row.layer_name.c_str());
      else if (row.unassigned)
        ImGui::TextDisabled("unassigned (-1)");
      else
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f),
                           "%d (missing)", row.layer_index);
      ImGui::TableSetColumnIndex(3);
      std::string with;
      for (const std::string& name :
           row.collides_with_layers) {
        if (!with.empty()) with += " ";
        with += name;
      }
      if (with.empty()) with = "(none)";
      ImGui::TextWrapped("%s", with.c_str());
      ImGui::TableSetColumnIndex(4);
      if (row.collides_with_entity_count >= 0)
        ImGui::Text("%lld",
                    row.collides_with_entity_count);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(5);
      detail::status_text147(row.status);
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe147(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::collision147
