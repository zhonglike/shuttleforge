#pragma once

// Shuttleforge editor, 135th cut B group
// (2026-12-27): entity layers / visibility
// groups mounted in EditorApp plus ini
// persistence. The 134th cut landed the data
// layer and the Hierarchy-panel section render
// (editor_layers134.h) unmounted and without
// file IO; this cut is the mount + persistence
// sibling over that state, no model change:
//
//   1. Mount: EditorApp owns the layers134
//      state behind a pimpl and draws the real
//      render134 section inside the existing
//      Hierarchy panel (below the 129th-cut
//      outline minimap section). A section, not
//      a panel: nothing registers, the app
//      registry stays at 68 panels, the i18n
//      app table stays 114 entries and the
//      palette catalog is unchanged. No new
//      authored copy is drawn (the section
//      reuses the 134th-cut copy, composed only
//      from merged-atlas glyphs), so the CJK
//      merge count stays 359 and editor_cjk112.h
//      / i18n106 are untouched: ripple zero.
//   2. Live gates (the helpers below are what
//      EditorApp calls): selecting an entity in
//      a hidden layer refuses by name
//      (Layers134:HiddenLayerNotSelectable-
//      Refused) with the selection untouched;
//      hiding a layer prunes its entities out
//      of the standing selection in the same
//      step, and the Hierarchy build re-prunes
//      every frame so a hidden-layer selection
//      cannot stand; editing an entity in a
//      locked layer (rename / delete /
//      reparent / transform / components, the
//      check_editable path) refuses by name
//      (Layers134:LockedLayerNotEditable-
//      Refused). The entity's own hidden /
//      locked flags keep their pre-existing
//      host semantics (own-locked already
//      refused by check_editable with its
//      historical message; own-hidden stays
//      selectable in the outline), and
//      visibility toggles stay available so a
//      locked / hidden layer can always be
//      unlocked / shown again. Undo / redo
//      restore is not layer-gated, deleting a
//      parent still takes locked-layer
//      children with it (the same shape as the
//      own-locked rule), and creating a child
//      under a locked-layer parent is not
//      gated; all disclosed, none silent.
//   3. Persistence: the eighth versioned ini
//      sibling under the same opt-in directory
//      as the layout / ImGui / theme / settings
//      / recent / session / camerabookmarks
//      inis, same version gate
//      (dispatch93::kIniVersion):
//      shuttleforge_editor_layers.v1.ini,
//      storing exactly the strict layers134
//      text form. Four startup states
//      (Disabled / SeedDefault / LoadExisting /
//      RefusedNamed) mirroring the 130th-cut
//      bookmarks sibling: a malformed file is a
//      named refusal, the file is preserved
//      byte-identical and no write ever lands
//      on it; writes land on mutation and on
//      clean shutdown only for a clean seed /
//      load startup, and the save preparation
//      re-parses and re-serializes its own text
//      before it may be written. Layers made
//      before init() merge over the restored
//      list transactionally (merge_layers135:
//      a session layer wins its name, session
//      assignments win per entity). The state
//      is app-global, not per document tab:
//      assignments keyed by ObjectId for
//      entities of another tab stand untouched
//      (never auto-pruned, so switching tabs
//      cannot destroy them); a stale assignment
//      for a deleted entity likewise stands in
//      the ini until reassigned, harmless
//      because counts and guards only ever see
//      live document entities.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the whole-window evidence
// mirrors the editor chrome around the real
// layers section, it is not a captured
// EditorApp frame. Per-document layer sets,
// layer undo history and viewport draw-list
// filtering by layer (visible_entities134 is
// the shape, the scene renderer does not
// consume it yet) are not done. A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including
// this header needs the vendored ImGui include
// path (through editor_layers134.h); only .cpp
// files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_layers134.h"

namespace wf::editor::layers135 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
// Mounted in EditorApp by this cut (the
// 134th-cut header keeps its own historical
// kEditorAppMounted=false for that cut).
inline constexpr bool kEditorAppMounted = true;
// A section of the Hierarchy panel, not a
// panel: no registry entry, count stays 68.
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInHierarchy = true;
inline constexpr std::size_t kAppPanelCount135 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Layers135:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Live gates -----------------------------------
// "" when the entity may be selected, else the
// named hidden-layer refusal (the exact
// layers134 guard string). The entity's own
// hidden flag is deliberately not consulted:
// own-hidden keeps its host semantics (header
// note 2), only the layer gate is new.
inline std::string select_refusal135(
    const layers134::State134& state, ObjectId entity) {
  layers134::EntityRef134 ref;
  ref.id = entity;
  ref.hidden = false;
  ref.locked = false;
  return layers134::select_guard134(state, ref);
}

// "" when the entity may be edited, else the
// named locked-layer refusal (the exact
// layers134 guard string). The entity's own
// locked flag is not consulted: check_editable
// already refuses it with its historical
// message before this gate is reached.
inline std::string edit_refusal135(
    const layers134::State134& state, ObjectId entity) {
  layers134::EntityRef134 ref;
  ref.id = entity;
  ref.hidden = false;
  ref.locked = false;
  return layers134::edit_guard134(state, ref);
}

// Remove selection entries whose layer is
// hidden. Stale entries (not in refs) and
// own-hidden entries are left standing: stale
// pruning is execute()'s existing invariant
// and own-hidden keeps its host semantics.
// Returns how many were removed.
inline std::size_t prune_hidden_layer_selection135(
    const layers134::State134& state,
    const std::vector<layers134::EntityRef134>& refs,
    std::set<ObjectId>* selection) {
  if (selection == nullptr) return 0;
  std::set<ObjectId> known;
  for (const layers134::EntityRef134& ref : refs)
    known.insert(ref.id);
  std::size_t removed = 0;
  for (auto it = selection->begin();
       it != selection->end();) {
    const bool hidden_layer =
        known.count(*it) != 0 &&
        !layers134::layer_visible134(
            state, layers134::entity_layer134(state, *it));
    if (hidden_layer) {
      it = selection->erase(it);
      ++removed;
    } else {
      ++it;
    }
  }
  return removed;
}

// True when a pre-init session state carries
// anything worth merging over a restored list:
// a non-default layer, an assignment, or
// changed default-layer flags.
inline bool session_layers_nontrivial135(
    const layers134::State134& state) {
  if (state.layers.size() > 1) return true;
  if (!state.assignments.empty()) return true;
  const layers134::Layer134* fallback =
      layers134::find_layer134(
          state, layers134::kDefaultLayerId134);
  return fallback == nullptr || !fallback->visible ||
         fallback->locked;
}

// ---- Persistence: layers ini sibling --------------
// Eighth versioned sibling under the same
// opt-in directory as the layout / ImGui /
// theme / settings / recent / session /
// camerabookmarks inis, same version gate
// (dispatch93::kIniVersion).
inline constexpr int kLayersIniVersion =
    dispatch93::kIniVersion;

inline std::string layers_ini_filename135(int version) {
  return "shuttleforge_editor_layers.v" +
         std::to_string(version) + ".ini";
}

struct LayersIniPath135 {
  std::string error;
  std::string path;
  bool ok() const { return error.empty(); }
};

inline LayersIniPath135 layers_ini_path135(
    const std::string& directory,
    int version = kLayersIniVersion) {
  LayersIniPath135 out;
  if (version != kLayersIniVersion) {
    out.error = detail::err(
        "LayersIniVersionMismatch",
        "config_version=" + std::to_string(version) +
            ":expected=" +
            std::to_string(kLayersIniVersion));
    return out;
  }
  const std::string folded_directory =
      dispatch93::fold_ini_directory(directory);
  const std::string dir_error =
      dispatch93::validate_ini_directory(
          folded_directory);
  if (!dir_error.empty()) {
    out.error = detail::err("DirectoryRefused", dir_error);
    return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.path = prefix + layers_ini_filename135(version);
  return out;
}

enum class LayersStartupDecision135 {
  Disabled,      // host did not enable persistence
  SeedDefault,   // enabled, no layers file yet
  LoadExisting,  // enabled, layers file parsed ok
  RefusedNamed,  // enabled, refused; file preserved
};

inline const char* layers_startup_decision_name135(
    LayersStartupDecision135 decision) {
  switch (decision) {
    case LayersStartupDecision135::Disabled:
      return "disabled";
    case LayersStartupDecision135::SeedDefault:
      return "seed_default";
    case LayersStartupDecision135::LoadExisting:
      return "load_existing";
    case LayersStartupDecision135::RefusedNamed:
      return "refused_named";
  }
  return "unknown";
}

struct LayersStartup135 {
  LayersStartupDecision135 decision =
      LayersStartupDecision135::Disabled;
  std::string status;
  std::string path;
  // State to run with: restored on LoadExisting,
  // the default state otherwise. On
  // RefusedNamed the default state is NOT
  // silent -- the status names the refusal, the
  // file is preserved, and prepare_save135
  // refuses.
  layers134::State134 state =
      layers134::make_default_state134();
  bool persistence_active() const {
    return decision ==
               LayersStartupDecision135::SeedDefault ||
           decision ==
               LayersStartupDecision135::LoadExisting;
  }
};

// Pure startup decision, mirroring
// camerabookmark130::decide_bookmark_startup130.
// A read error on an existing file is the
// caller's to turn into a refusal (never seed
// over an unreadable file); EditorApp does
// that first.
inline LayersStartup135 decide_layers_startup135(
    bool enabled, const std::string& directory,
    const std::optional<std::string>& existing_text) {
  LayersStartup135 out;
  if (!enabled) {
    out.decision = LayersStartupDecision135::Disabled;
    out.status =
        "LayersIniDisabled:host_not_enabled:layers=1";
    return out;
  }
  const LayersIniPath135 path =
      layers_ini_path135(directory);
  if (!path.ok()) {
    out.decision = LayersStartupDecision135::RefusedNamed;
    out.status = path.error +
                 ":layers_persistence_disabled"
                 ":file_preserved";
    return out;
  }
  out.path = path.path;
  if (!existing_text.has_value()) {
    out.decision = LayersStartupDecision135::SeedDefault;
    out.status = "LayersIniSeedDefault:path=" + path.path +
                 ":layers=1";
    return out;
  }
  layers134::State134 parsed;
  const std::string error =
      layers134::parse134(*existing_text, &parsed);
  if (!error.empty()) {
    out.decision = LayersStartupDecision135::RefusedNamed;
    out.status = error +
                 ":layers_persistence_disabled"
                 ":file_preserved:path=" +
                 path.path;
    return out;
  }
  out.decision = LayersStartupDecision135::LoadExisting;
  out.state = parsed;
  out.status = "LayersIniLoaded:path=" + path.path +
               ":layers=" +
               std::to_string(parsed.layers.size()) +
               ":assignments=" +
               std::to_string(parsed.assignments.size());
  return out;
}

struct LayersSave135 {
  std::string error;
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare a write (after a mutation, and at
// shutdown). Disabled/refused startups never
// produce a write. The serialized text is
// re-parsed and re-serialized before it may be
// written, so what lands on disk is exactly
// what the next startup will accept.
inline LayersSave135 prepare_save135(
    const LayersStartup135& startup,
    const layers134::State134& state) {
  LayersSave135 out;
  if (!startup.persistence_active()) {
    out.error = detail::err(
        "LayersIniSaveRefused",
        std::string("decision=") +
            layers_startup_decision_name135(
                startup.decision) +
            ":no_silent_overwrite");
    return out;
  }
  std::string text;
  const std::string error =
      layers134::serialize134(state, &text);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  layers134::State134 round_trip;
  const std::string parse_error =
      layers134::parse134(text, &round_trip);
  std::string reserialized;
  const std::string reserialize_error =
      parse_error.empty()
          ? layers134::serialize134(round_trip,
                                    &reserialized)
          : parse_error;
  const bool same =
      round_trip.layers == state.layers &&
      round_trip.assignments == state.assignments &&
      round_trip.selected_layer == state.selected_layer &&
      round_trip.next_id == state.next_id;
  if (!parse_error.empty() || !same ||
      !reserialize_error.empty() || reserialized != text) {
    out.error = detail::err("LayersIniSaveRefused",
                            "round_trip_failed:" +
                                parse_error);
    return out;
  }
  out.path = startup.path;
  out.text = std::move(text);
  return out;
}

// Fold layers made before the startup decision
// ran (made before init) over the restored
// list: a session layer wins its name (its
// visible / locked flags land on the restored
// layer of that name, or it is appended with a
// fresh id), session assignments win per
// entity, and the session's default-layer
// flags and selected layer stand. Restored
// layers and assignments the session does not
// touch stand. Transactional: a refusal (e.g.
// capacity) leaves *base untouched and names
// itself.
inline std::string merge_layers135(
    layers134::State134* base,
    const layers134::State134& overlay) {
  if (base == nullptr)
    return detail::err("NullTarget", "merge_layers135");
  std::string error = layers134::validate_state134(*base);
  if (!error.empty()) return error;
  error = layers134::validate_state134(overlay);
  if (!error.empty()) return error;
  layers134::State134 candidate = *base;
  std::map<layers134::LayerId, layers134::LayerId> remap;
  remap[layers134::kDefaultLayerId134] =
      layers134::kDefaultLayerId134;
  for (const layers134::Layer134& entry : overlay.layers) {
    if (entry.is_default()) {
      for (layers134::Layer134& held : candidate.layers)
        if (held.is_default()) {
          held.visible = entry.visible;
          held.locked = entry.locked;
        }
      continue;
    }
    const layers134::Layer134* holder =
        layers134::find_layer_by_name134(candidate,
                                         entry.name);
    if (holder != nullptr) {
      remap[entry.id] = holder->id;
      for (layers134::Layer134& held : candidate.layers)
        if (held.id == holder->id) {
          held.visible = entry.visible;
          held.locked = entry.locked;
        }
      continue;
    }
    layers134::Layer134 merged = entry;
    merged.id = candidate.next_id++;
    remap[entry.id] = merged.id;
    candidate.layers.push_back(merged);
  }
  for (const auto& entry : overlay.assignments) {
    const auto found = remap.find(entry.second);
    if (found == remap.end())
      return detail::err(
          "MergeLayerGoneRefused",
          "layer=" + std::to_string(entry.second));
    if (found->second == layers134::kDefaultLayerId134) {
      candidate.assignments.erase(entry.first);
    } else {
      candidate.assignments[entry.first] = found->second;
    }
  }
  if (overlay.selected_layer != layers134::kNoLayer134) {
    const auto found = remap.find(overlay.selected_layer);
    if (found != remap.end())
      candidate.selected_layer = found->second;
  }
  error = layers134::validate_state134(candidate);
  if (!error.empty()) return error;
  const std::string status = base->status;
  const std::uint64_t refusals = base->refusals;
  *base = std::move(candidate);
  base->status = status;
  base->refusals = refusals;
  return "";
}

inline std::string describe135(
    const layers134::State134& state,
    const std::vector<layers134::EntityRef134>& refs,
    const LayersStartup135& startup, std::size_t writes) {
  std::size_t hidden_layers = 0;
  std::size_t locked_layers = 0;
  for (const layers134::Layer134& layer : state.layers) {
    if (!layer.visible) ++hidden_layers;
    if (layer.locked) ++locked_layers;
  }
  char buffer[512];
  std::snprintf(
      buffer, sizeof(buffer),
      "layers135 layers=%zu assignments=%zu entities=%zu "
      "visible_entities=%zu hidden_layers=%zu "
      "locked_layers=%zu selected_layer=%llu "
      "registry=68 panel=0 mounted=1 ini_decision=%s "
      "ini_writes=%zu real_window=NOT_VERIFIED "
      "real_click=NOT_VERIFIED gpu=NOT_VERIFIED",
      state.layers.size(), state.assignments.size(),
      refs.size(),
      layers134::visible_entities134(state, refs).size(),
      hidden_layers, locked_layers,
      static_cast<unsigned long long>(state.selected_layer),
      layers_startup_decision_name135(startup.decision),
      writes);
  std::string out = buffer;
  if (!state.status.empty()) out += " status=" + state.status;
  return out;
}

}  // namespace wf::editor::layers135
