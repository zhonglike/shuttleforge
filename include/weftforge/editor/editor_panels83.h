#pragma once

// Shuttleforge editor step 32 (eighty-third cut B
// group, 2026-12-26): eighth batch of real ImGui
// rendering for registry panels that were data-layer
// stubs after the eighty-second cut. The six panels,
// by registry id (panel name in parentheses), each
// drawn from its existing data layer, never from
// invented rows:
//
//   hot_reload (Hot Update Packages)
//     -- hotreload71 HotReloadPanel: current ->
//     target semver on a channel, package kind /
//     apply window / restart flag, delta manifest
//     rows (add/modify/delete, sizes, checksums)
//     with size-share bars and the manifest
//     checksum, rollback point and signature
//     reference (algorithm, key id, reference --
//     never key material). Edited through
//     set_versions/set_apply_policy/add_delta/
//     remove_delta/set_rollback/set_signature;
//     applied=false and apply_update/rollback_now
//     are refused by name, real download/hot update
//     NOT_VERIFIED. The empty document does not
//     validate (HotReloadEmptyManifest is its named
//     empty state, no signature is invented for
//     it); one explicit scaffold button authors a
//     minimal package (one delta, rollback point,
//     signature reference) on user action only,
//     validated as a whole before it commits.
//   mod (Mod Manifests) -- mod71 ModPanel: engine
//     version, manifest rows (version, engine
//     range, entry point, dependencies with ranges,
//     requested permissions with their effective
//     deny-by-default decision), permission grant
//     rows (high-risk allows need a written
//     justification) and the deterministic load
//     order. Edited through add_mod/remove_mod/
//     set_mod_enabled/set_permission_grant/
//     set_engine_version; loaded=false and load_mods
//     is refused by name, real mod loading
//     NOT_VERIFIED.
//   adnl (ADNL Character) -- adnl72 AdnlPanel:
//     agent id and provenance (mock / real_brain /
//     imported_organ, never relabelled), category
//     filter and time window, perception/action/
//     memory entry rows (label, timestamp,
//     confidence bar, payload byte count -- entry
//     content is never stored or shown) as one
//     viewer scope sees them, memory redacted for
//     non-private viewers. Red lines hold in the
//     window: connected=false,
//     checkpoint_public=false, memory_public=false,
//     personalized_training=false; connect_to_brain,
//     export_data (checkpoint/memory to public or
//     research scope refused under its own red-line
//     name) and request_personalized_training are
//     refused by name, real-brain connection
//     NOT_VERIFIED.
//   character_asset (Character Assets (VRM))
//     -- character72 CharacterPanel: asset rows
//     with VRM manifest counts (version, bones,
//     materials, textures, polygons, vertices, file
//     bytes, checksum presence), licence terms and
//     private-likeness flag, polygon/bone bars.
//     The public profile carries no physical
//     location: the location field is shown empty
//     and a location attempt is refused by name,
//     never stored and never echoed. A private
//     likeness is never public distribution, never
//     redistribution, its file never public.
//     imported=false, files_public=false, and
//     import_vrm/export_public_file are refused by
//     name, real VRM import NOT_VERIFIED.
//   behaviour_tree (Behaviour Tree)
//     -- behaviortree72 BehaviorTreePanel (registry
//     id is the British spelling): blackboard rows
//     (key, type, writable), node rows (selector /
//     sequence / decorator with parameters / leaf
//     with action or condition reference and
//     blackboard access) in preorder when the tree
//     is strictly valid, sorted draft order with
//     the strict error named while it is not.
//     Edited through add_node/remove_node/set_root/
//     add_blackboard_key/remove_blackboard_key
//     (composites are authored over unparented
//     draft nodes); executed=false and
//     execute_tree/tick_node are refused by name,
//     real execution NOT_VERIFIED.
//   ui_editor (UI Editor) -- ui62 UiPanel: canvas
//     design/reference size, scale mode and match,
//     widget rows (kind, parent, anchors, pivot,
//     offsets, min size, text/font or image id,
//     visible/enabled) with resolved rects, and a
//     canvas preview drawing the resolved rects
//     and pivot points. Edited through set_canvas/
//     add_widget/update_widget/remove_widget/
//     remove_subtree; export_node_tree is a counted
//     preview only, applied=false and applying to
//     the runtime is refused by name in this layer
//     (ui62 has no apply entry point), real UI
//     runtime presentation NOT_VERIFIED.
//
// All six were verified against the registry and
// the panels76..82 rendered sets before this batch:
// none was already implemented, so implemented
// panels are 40 + 6 = 46 of 65 and the remaining
// data-layer stubs are 19; stub_panels83 below is
// the stub set EditorApp still submits as labelled
// stubs. Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. Documents start empty (mod
// / adnl / character_asset / ui_editor validate
// empty, behaviour_tree is a valid empty draft,
// hot_reload's empty manifest is named) and draw
// their named empty states; nothing is fabricated
// to fill a panel (Add buttons author new rows with
// data-layer defaults on user action only, and the
// default_panel() examples -- authored deltas and
// signature, example mods, example entries, example
// characters, example tree -- are not used as
// starting documents). Caliber: kRealWindowVerified
// stays false -- the VM has no DISPLAY, real-window
// GUI rendering is NOT_VERIFIED, and real clicks are
// not verified either. What is verified headless
// (tests/test_editor83.cpp) is that each draw
// function submits real ImGui vertices/draw commands
// for real data-layer rows in a headless ImGui
// context. A3 stays unauthorized; no AiPolicy is
// widened. Header-only; the vendored ImGui is the
// docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_adnl72.h"
#include "weftforge/editor/editor_behaviortree72.h"
#include "weftforge/editor/editor_character72.h"
#include "weftforge/editor/editor_hotreload71.h"
#include "weftforge/editor/editor_mod71.h"
#include "weftforge/editor/editor_panels82.h"
#include "weftforge/editor/editor_ui62.h"

namespace wf::editor::panels83 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels82's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels82::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels82::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles every batch identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"hot_reload", "Hot Update Packages",
     "editor_hotreload71.h"},
    {"mod", "Mod Manifests", "editor_mod71.h"},
    {"adnl", "ADNL Character", "editor_adnl72.h"},
    {"character_asset", "Character Assets (VRM)",
     "editor_character72.h"},
    {"behaviour_tree", "Behaviour Tree",
     "editor_behaviortree72.h"},
    {"ui_editor", "UI Editor", "editor_ui62.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: panels82 total
// plus the six newly rendered stubs (none of the six
// was already implemented; validate_rendered checks
// that against every earlier batch).
inline constexpr std::size_t kImplementedTotal =
    panels82::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered83(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76..82 or this one).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels82::is_rendered_any(panel_id) ||
         is_rendered83(panel_id);
}

// "" when every rendered id exists in the registry
// and none collides with an earlier batch's window
// (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels82::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels83UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels82::is_rendered_any(panel.panel_id))
      return std::string("Panels83AlreadyImplemented:id=") +
             panel.panel_id;
  }
  return "";
}

// Data-layer stubs remaining after this batch:
// registry panels with no real window at all.
inline std::size_t stub_remaining_count(
    const reg::PanelRegistry& registry) {
  if (registry.panels.size() <= kImplementedTotal) return 0;
  return registry.panels.size() - kImplementedTotal;
}

// Visible panels EditorApp still submits as labelled
// data-layer stubs (panels82 stub set minus the six
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels83(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels82::stub_panels82(registry, visibility))
    if (!is_rendered83(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header as new windows,
// registry sorted order.
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered83(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels83(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels83 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered83=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels83(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

// The hot-reload starting document: the data layer's
// own struct defaults (1.4.2 -> 1.5.0, stable,
// content, on_editor_idle) with no deltas, no
// rollback point and no signature. It does not
// validate -- HotReloadEmptyManifest is the named
// empty state -- because a validating package needs
// an authored manifest and signature reference, and
// inventing those in a fresh editor would fabricate
// a signed update. Not hotreload71::default_panel(),
// whose authored deltas/signature are an example.
inline hotreload71::HotReloadPanel
empty_hot_reload_document() {
  return hotreload71::HotReloadPanel{};
}

// Author a minimal hot-update package scaffold on
// explicit user action only: one authored delta
// (placeholder size/checksum, not measured from any
// file), a rollback point pinned to the current
// version and a signature reference (algorithm, key
// id and reference id only, never key material and
// not a real signature). The candidate is validated
// as a whole through the data layer before it
// commits; on refusal the panel is left untouched.
// Refused by name when the panel already carries a
// manifest, so it cannot silently replace one.
inline std::string author_hot_reload_scaffold(
    hotreload71::HotReloadPanel* panel, int* next_id) {
  if (panel == nullptr || next_id == nullptr)
    return "Panels83NullRefused:hot_reload_scaffold";
  if (!panel->deltas.empty())
    return "HotReloadScaffoldRefused:manifest_not_empty"
           ":deltas=" +
           std::to_string(panel->deltas.size()) +
           ":applied=false";
  hotreload71::HotReloadPanel candidate = *panel;
  hotreload71::DeltaEntry delta;
  delta.path = "content/authored_delta_" +
               std::to_string(*next_id) + ".bin";
  delta.action = hotreload71::DeltaAction::Modify;
  delta.size_bytes = 1024;
  delta.checksum = 0x9e3779b97f4a7c15ull +
                   static_cast<std::uint64_t>(*next_id);
  candidate.deltas.push_back(delta);
  candidate.manifest_checksum =
      hotreload71::compute_manifest_checksum(candidate.deltas);
  candidate.rollback.point_id =
      "pre_update_" + std::to_string(*next_id);
  candidate.rollback.from_version = candidate.current_version;
  candidate.rollback.snapshot_bytes = 1048576;
  candidate.rollback.retain_days = 14;
  candidate.signature.algorithm = "ed25519";
  candidate.signature.key_id = "authored_signing_key";
  candidate.signature.signature_ref =
      "authored_signature_ref_" + std::to_string(*next_id);
  ++(*next_id);
  const std::string error =
      hotreload71::validate_panel(candidate);
  if (!error.empty()) return error;
  *panel = candidate;
  return "";
}

// Applying the authored UI document to the runtime
// is outside ui62 (it has no apply entry point) and
// is refused by name in this layer, document intact,
// applied=false either way.
inline std::string refuse_apply_ui_editor(
    const ui62::UiPanel& panel) {
  const std::string error = ui62::validate_panel(panel);
  if (!error.empty()) return error;
  return "UiEditorApplyRefused:canvas=" + panel.canvas.id +
         ":widgets=" + std::to_string(panel.widgets.size()) +
         ":applied=false:real_ui_runtime=NOT_VERIFIED";
}

namespace detail {

inline bool slider_float(const char* label, float* value,
                         float lo, float hi,
                         const char* fmt) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderFloat(label, value, lo, hi, fmt);
}

inline bool slider_int(const char* label, int* value, int lo,
                       int hi) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderInt(label, value, lo, hi);
}

inline void error_line(const std::string& error) {
  if (!error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s",
                       error.c_str());
}

// First "<prefix>_<n>" id (n from *next) the exists
// predicate does not know; *next advances past it.
template <typename Exists>
std::string unique_id(const char* prefix, int* next,
                      Exists&& exists) {
  for (;;) {
    const std::string id =
        std::string(prefix) + "_" + std::to_string(*next);
    ++(*next);
    if (!exists(id)) return id;
  }
}

// Enum combo over a name table; returns true and
// writes *index when the user picks another entry.
inline bool combo_index(const char* label, int* index,
                        const char* const* names, int count) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::Combo(label, index, names, count);
}

inline float clamp01(float value) {
  return std::clamp(value, 0.0f, 1.0f);
}

inline bool text_input(const char* label, char* buffer,
                       std::size_t capacity) {
  ImGui::SetNextItemWidth(220.0f);
  return ImGui::InputText(
      label, buffer, capacity,
      ImGuiInputTextFlags_EnterReturnsTrue);
}

inline void copy_to_buffer(char* buffer, std::size_t capacity,
                           const std::string& value) {
  std::snprintf(buffer, capacity, "%s", value.c_str());
}

}  // namespace detail

// ---- Hot Update Packages (hot_reload) --------------
struct HotReloadState {
  std::string selected_delta;  // empty = none (path)
  int next_id = 1;
  std::string last_error;
};

struct HotReloadResult {
  DrawResult draw;  // rows = delta entries
  std::size_t deltas_shown = 0;
  std::size_t adds_shown = 0;
  std::size_t modifies_shown = 0;
  std::size_t deletes_shown = 0;
  std::size_t bars_shown = 0;
  bool signature_present_shown = false;
  bool applied = false;  // nothing is applied here
  std::string validation_error;
};

inline HotReloadResult draw_hot_update(
    const char* window_title, HotReloadState* state,
    hotreload71::HotReloadPanel* panel) {
  HotReloadResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels83NullRefused:hot_reload";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Hot Update Packages");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%s -> %s, %zu deltas; applied=false, real "
        "download/hot update NOT_VERIFIED)",
        hotreload71::semver_text(panel->current_version)
            .c_str(),
        hotreload71::semver_text(panel->target_version)
            .c_str(),
        panel->deltas.size());
    result.validation_error =
        hotreload71::validate_panel(*panel);
    result.applied = panel->applied;
    result.signature_present_shown =
        hotreload71::validate_signature(panel->signature)
            .empty();
    detail::error_line(result.validation_error);

    // Versions and channel; contradictions (target
    // not ahead, prerelease on stable, release on a
    // prerelease channel) are refused by name through
    // set_versions, document intact.
    {
      hotreload71::SemVer current = panel->current_version;
      hotreload71::SemVer target = panel->target_version;
      hotreload71::Channel channel = panel->channel;
      bool edited = false;
      ImGui::TextDisabled("Current version:");
      edited |= detail::slider_int("Current major",
                                   &current.major, 0, 20);
      ImGui::SameLine();
      edited |= detail::slider_int("Current minor",
                                   &current.minor, 0, 99);
      ImGui::SameLine();
      edited |= detail::slider_int("Current patch",
                                   &current.patch, 0, 99);
      ImGui::TextDisabled("Target version:");
      edited |= detail::slider_int("Target major",
                                   &target.major, 0, 20);
      ImGui::SameLine();
      edited |= detail::slider_int("Target minor",
                                   &target.minor, 0, 99);
      ImGui::SameLine();
      edited |= detail::slider_int("Target patch",
                                   &target.patch, 0, 99);
      static const char* const kChannelNames[] = {
          "stable", "beta", "nightly"};
      int channel_index = static_cast<int>(channel);
      if (detail::combo_index("Channel", &channel_index,
                              kChannelNames, 3)) {
        channel =
            static_cast<hotreload71::Channel>(channel_index);
        edited = true;
      }
      ImGui::SameLine();
      ImGui::TextDisabled(
          "target prerelease: %s",
          target.prerelease.empty()
              ? "(none)"
              : target.prerelease.c_str());
      if (ImGui::SmallButton("Author target prerelease beta.1")) {
        target.prerelease = "beta.1";
        edited = true;
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Clear target prerelease")) {
        target.prerelease.clear();
        edited = true;
      }
      if (edited)
        state->last_error = hotreload71::set_versions(
            panel, current, target, channel);
    }
    // Apply policy; code/mixed or major packages
    // without restart and unsafe immediate windows
    // are refused by name.
    {
      hotreload71::PackageKind kind = panel->kind;
      hotreload71::ApplyWindow window = panel->window;
      bool restart = panel->requires_restart;
      bool edited = false;
      static const char* const kKindNames[] = {"content",
                                               "code", "mixed"};
      int kind_index = static_cast<int>(kind);
      if (detail::combo_index("Package kind", &kind_index,
                              kKindNames, 3)) {
        kind =
            static_cast<hotreload71::PackageKind>(kind_index);
        edited = true;
      }
      ImGui::SameLine();
      static const char* const kWindowNames[] = {
          "immediate", "on_editor_idle", "on_restart",
          "manual"};
      int window_index = static_cast<int>(window);
      if (detail::combo_index("Apply window", &window_index,
                              kWindowNames, 4)) {
        window = static_cast<hotreload71::ApplyWindow>(
            window_index);
        edited = true;
      }
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Requires restart", &restart);
      if (edited)
        state->last_error = hotreload71::set_apply_policy(
            panel, kind, window, restart);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Delta manifest");
    if (panel->deltas.empty()) {
      ImGui::TextDisabled(
          "No delta entries in this panel (empty "
          "document; no manifest, rollback point or "
          "signature is invented -- author the package "
          "scaffold below)");
      if (ImGui::SmallButton(
              "Author Package Scaffold (delta + rollback "
              "+ signature reference)")) {
        state->last_error = author_hot_reload_scaffold(
            panel, &state->next_id);
        if (state->last_error.empty() &&
            !panel->deltas.empty())
          state->selected_delta = panel->deltas.front().path;
      }
      ImGui::SameLine();
      ImGui::TextDisabled(
          "(authored placeholder delta/checksum and "
          "signature reference only, not measured or "
          "signed)");
    }
    const std::uint64_t total_bytes =
        hotreload71::total_delta_bytes(*panel);
    for (const hotreload71::DeltaEntry& entry : panel->deltas) {
      ImGui::PushID(entry.path.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label), "%s [%s] %llu bytes "
                                "checksum %016llx",
          entry.path.c_str(),
          hotreload71::delta_action_name(entry.action),
          static_cast<unsigned long long>(entry.size_bytes),
          static_cast<unsigned long long>(entry.checksum));
      if (ImGui::Selectable(
              label, state->selected_delta == entry.path))
        state->selected_delta = entry.path;
      char bar_label[192];
      std::snprintf(bar_label, sizeof(bar_label), "%s %llu/%llu",
                    entry.path.c_str(),
                    static_cast<unsigned long long>(
                        entry.size_bytes),
                    static_cast<unsigned long long>(total_bytes));
      ImGui::ProgressBar(
          total_bytes == 0
              ? 0.0f
              : detail::clamp01(
                    static_cast<float>(entry.size_bytes) /
                    static_cast<float>(total_bytes)),
          ImVec2(320.0f, 0.0f), bar_label);
      ++result.bars_shown;
      switch (entry.action) {
        case hotreload71::DeltaAction::Add:
          ++result.adds_shown;
          break;
        case hotreload71::DeltaAction::Modify:
          ++result.modifies_shown;
          break;
        case hotreload71::DeltaAction::Delete:
          ++result.deletes_shown;
          break;
      }
      ++result.deltas_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (!panel->deltas.empty())
      ImGui::TextDisabled(
          "Manifest checksum %016llx, total %llu bytes "
          "(package cap %llu)",
          static_cast<unsigned long long>(
              panel->manifest_checksum),
          static_cast<unsigned long long>(total_bytes),
          static_cast<unsigned long long>(
              hotreload71::kMaxPackageBytes));
    const auto add_delta = [&](hotreload71::DeltaAction action) {
      hotreload71::DeltaEntry entry;
      const std::string stem = detail::unique_id(
          "authored_delta", &state->next_id,
          [&](const std::string& id) {
            const std::string path = "content/" + id + ".bin";
            for (const hotreload71::DeltaEntry& existing :
                 panel->deltas)
              if (existing.path == path) return true;
            return false;
          });
      entry.path = "content/" + stem + ".bin";
      entry.action = action;
      if (action != hotreload71::DeltaAction::Delete) {
        entry.size_bytes = 1024;
        entry.checksum = 0x9e3779b97f4a7c15ull +
                         static_cast<std::uint64_t>(
                             state->next_id);
      }
      state->last_error =
          hotreload71::add_delta(panel, entry);
      if (state->last_error.empty())
        state->selected_delta = entry.path;
    };
    if (ImGui::SmallButton("Add Modify Delta"))
      add_delta(hotreload71::DeltaAction::Modify);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Add Delta"))
      add_delta(hotreload71::DeltaAction::Add);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Delete Delta"))
      add_delta(hotreload71::DeltaAction::Delete);
    if (!state->selected_delta.empty()) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Delta")) {
        state->last_error = hotreload71::remove_delta(
            panel, state->selected_delta);
        if (state->last_error.empty())
          state->selected_delta.clear();
      }
    }

    // Rollback point and signature reference.
    ImGui::Separator();
    ImGui::TextDisabled(
        "Rollback point: %s from %s, snapshot %llu "
        "bytes",
        panel->rollback.point_id.empty()
            ? "(none authored)"
            : panel->rollback.point_id.c_str(),
        hotreload71::semver_text(panel->rollback.from_version)
            .c_str(),
        static_cast<unsigned long long>(
            panel->rollback.snapshot_bytes));
    {
      hotreload71::RollbackPoint edit = panel->rollback;
      if (detail::slider_int("Rollback retain (days)",
                             &edit.retain_days, 1, 90))
        state->last_error =
            hotreload71::set_rollback(panel, edit);
    }
    ImGui::TextDisabled(
        "Signature reference: algorithm %s, key %s, "
        "ref %s (reference only, never key material)",
        panel->signature.algorithm.empty()
            ? "(none authored)"
            : panel->signature.algorithm.c_str(),
        panel->signature.key_id.empty()
            ? "(none)"
            : panel->signature.key_id.c_str(),
        panel->signature.signature_ref.empty()
            ? "(none)"
            : panel->signature.signature_ref.c_str());
    {
      static const char* const kAlgorithmNames[] = {
          "ed25519", "ecdsa_p256"};
      int algorithm_index =
          panel->signature.algorithm == "ecdsa_p256" ? 1 : 0;
      if (detail::combo_index("Signature algorithm",
                              &algorithm_index,
                              kAlgorithmNames, 2)) {
        hotreload71::SignatureSpec edit = panel->signature;
        edit.algorithm = kAlgorithmNames[algorithm_index];
        state->last_error =
            hotreload71::set_signature(panel, edit);
      }
    }

    const hotreload71::HotReloadReport report =
        hotreload71::report_hotreload(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %s -> %s, add %zu modify %zu delete "
          "%zu, %llu bytes, signature %s; applied=false "
          "(report only)",
          report.current_version.c_str(),
          report.target_version.c_str(), report.add_count,
          report.modify_count, report.delete_count,
          static_cast<unsigned long long>(report.total_bytes),
          report.signature_present ? "present" : "missing");
    if (ImGui::SmallButton("Apply Update"))
      state->last_error = hotreload71::apply_update(*panel);
    ImGui::SameLine();
    if (ImGui::SmallButton("Rollback Now"))
      state->last_error = hotreload71::rollback_now(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(both refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", hotreload71::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Mod Manifests (mod) ---------------------------
struct ModState {
  std::string selected_mod;  // empty = none
  char justification[128] = {};
  int next_id = 1;
  std::string last_error;
};

struct ModResult {
  DrawResult draw;  // rows = mods + dependencies + grants
  std::size_t mods_shown = 0;
  std::size_t enabled_shown = 0;
  std::size_t dependencies_shown = 0;
  std::size_t grants_shown = 0;
  std::size_t load_order_shown = 0;
  std::size_t allowed_shown = 0;
  std::size_t denied_shown = 0;
  bool loaded = false;  // nothing is loaded here
  std::string validation_error;
};

inline ModResult draw_mod_manifests(
    const char* window_title, ModState* state,
    mod71::ModPanel* panel) {
  ModResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels83NullRefused:mod";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Mod Manifests");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(engine %s, %zu mods, permission default "
        "deny; loaded=false, real mod loading "
        "NOT_VERIFIED)",
        mod71::semver_text(panel->engine_version).c_str(),
        panel->mods.size());
    result.validation_error = mod71::validate_panel(*panel);
    result.loaded = panel->loaded;
    detail::error_line(result.validation_error);

    // Engine version; an enabled mod outside its
    // engine range refuses the edit by name.
    {
      mod71::SemVer engine = panel->engine_version;
      bool edited = false;
      edited |= detail::slider_int("Engine major",
                                   &engine.major, 0, 20);
      ImGui::SameLine();
      edited |= detail::slider_int("Engine minor",
                                   &engine.minor, 0, 99);
      ImGui::SameLine();
      edited |= detail::slider_int("Engine patch",
                                   &engine.patch, 0, 99);
      if (edited)
        state->last_error =
            mod71::set_engine_version(panel, engine);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Mods");
    if (panel->mods.empty())
      ImGui::TextDisabled(
          "No mods in this panel (empty document; add "
          "one below, none is invented)");
    const std::vector<std::string> order =
        mod71::load_order(*panel);
    const auto order_position = [&](const std::string& id) {
      for (std::size_t i = 0; i < order.size(); ++i)
        if (order[i] == id) return static_cast<int>(i) + 1;
      return 0;
    };
    for (const mod71::ModManifest& mod : panel->mods) {
      ImGui::PushID(mod.mod_id.c_str());
      char label[1024];
      std::snprintf(
          label, sizeof(label),
          "%s \"%s\" v%s engine [%s, %s) entry %s %s "
          "load #%d",
          mod.mod_id.c_str(), mod.display_name.c_str(),
          mod71::semver_text(mod.version).c_str(),
          mod71::semver_text(mod.engine_min).c_str(),
          mod.has_engine_max
              ? mod71::semver_text(mod.engine_max_exclusive)
                    .c_str()
              : "none",
          mod.entry_point.c_str(),
          mod.enabled ? "enabled" : "disabled",
          order_position(mod.mod_id));
      if (ImGui::Selectable(label,
                            state->selected_mod == mod.mod_id))
        state->selected_mod = mod.mod_id;
      if (mod.enabled) ++result.enabled_shown;
      ++result.mods_shown;
      ++result.draw.rows_shown;
      for (const mod71::ModDependency& dep :
           mod.dependencies) {
        ImGui::TextDisabled(
            "  depends on %s [%s, %s)%s", dep.mod_id.c_str(),
            mod71::semver_text(dep.min_version).c_str(),
            dep.has_max
                ? mod71::semver_text(dep.max_version_exclusive)
                      .c_str()
                : "none",
            dep.optional ? " optional" : " required");
        ++result.dependencies_shown;
        ++result.draw.rows_shown;
      }
      if (mod.requested_permissions.empty())
        ImGui::TextDisabled(
            "  requested permissions: (none)");
      for (mod71::Permission permission :
           mod.requested_permissions) {
        const mod71::PermissionDecision effective =
            mod71::effective_permission(*panel, mod.mod_id,
                                        permission);
        ImGui::TextDisabled(
            "  permission %s%s: effective %s (deny by "
            "default)",
            mod71::permission_name(permission),
            mod71::permission_high_risk(permission)
                ? " (high risk)"
                : "",
            mod71::decision_name(effective));
        if (mod.enabled) {
          if (effective == mod71::PermissionDecision::Allow)
            ++result.allowed_shown;
          else
            ++result.denied_shown;
        }
      }
      ImGui::PopID();
    }
    const auto add_mod = [&](bool request_network) {
      mod71::ModManifest mod;
      mod.mod_id = detail::unique_id(
          "mod", &state->next_id, [&](const std::string& id) {
            return panel->find_mod(id) != nullptr;
          });
      mod.display_name = mod.mod_id;
      mod.version = mod71::SemVer{0, 1, 0, ""};
      mod.engine_min = mod71::SemVer{1, 0, 0, ""};
      if (request_network)
        mod.requested_permissions = {mod71::Permission::Network};
      mod.entry_point = "scripts/" + mod.mod_id + ".aicl";
      state->last_error = mod71::add_mod(panel, mod);
      if (state->last_error.empty())
        state->selected_mod = mod.mod_id;
    };
    if (ImGui::SmallButton("Add Mod")) add_mod(false);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Mod (requests network)"))
      add_mod(true);
    const mod71::ModManifest* selected =
        panel->find_mod(state->selected_mod);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton(
              selected->enabled ? "Disable Mod" : "Enable Mod")) {
        state->last_error = mod71::set_mod_enabled(
            panel, state->selected_mod, !selected->enabled);
        selected = panel->find_mod(state->selected_mod);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Mod")) {
        state->last_error =
            mod71::remove_mod(panel, state->selected_mod);
        if (state->last_error.empty())
          state->selected_mod.clear();
        selected = panel->find_mod(state->selected_mod);
      }
    }
    ImGui::TextDisabled(
        "(dependencies are authored via the data "
        "layer; no dependency edit API is invented "
        "here)");

    // Permission grants for the selected mod. A
    // high-risk allow without a written justification
    // is refused by name, document intact.
    ImGui::Separator();
    ImGui::TextUnformatted("Permission grants");
    if (panel->grants.empty())
      ImGui::TextDisabled(
          "No permission grants in this panel (every "
          "requested permission is denied by default)");
    for (const mod71::PermissionGrant& grant : panel->grants) {
      ImGui::TextDisabled(
          "%s %s: %s%s%s", grant.mod_id.c_str(),
          mod71::permission_name(grant.permission),
          mod71::decision_name(grant.decision),
          grant.justification.empty() ? "" : " -- ",
          grant.justification.c_str());
      ++result.grants_shown;
      ++result.draw.rows_shown;
    }
    detail::text_input("Grant justification (authored)",
                       state->justification,
                       sizeof(state->justification));
    if (selected != nullptr) {
      for (mod71::Permission permission :
           selected->requested_permissions) {
        ImGui::PushID(static_cast<int>(permission));
        ImGui::TextDisabled(
            "%s %s:", selected->mod_id.c_str(),
            mod71::permission_name(permission));
        ImGui::SameLine();
        if (ImGui::SmallButton("Allow")) {
          mod71::PermissionGrant grant;
          grant.mod_id = selected->mod_id;
          grant.permission = permission;
          grant.decision = mod71::PermissionDecision::Allow;
          grant.justification = state->justification;
          state->last_error =
              mod71::set_permission_grant(panel, grant);
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Deny")) {
          mod71::PermissionGrant grant;
          grant.mod_id = selected->mod_id;
          grant.permission = permission;
          grant.decision = mod71::PermissionDecision::Deny;
          grant.justification = state->justification;
          state->last_error =
              mod71::set_permission_grant(panel, grant);
        }
        ImGui::PopID();
      }
      if (selected->requested_permissions.empty())
        ImGui::TextDisabled(
            "Selected mod requests no permissions; a "
            "grant for one it did not request is refused "
            "by name in the data layer");
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Load order (deterministic)");
    if (order.empty())
      ImGui::TextDisabled(
          "No enabled mods to order (empty load order)");
    for (std::size_t i = 0; i < order.size(); ++i) {
      ImGui::TextDisabled("%zu. %s", i + 1, order[i].c_str());
      ++result.load_order_shown;
    }
    const mod71::ModReport report = mod71::report_mods(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu mods, %zu enabled, %zu allowed / "
          "%zu denied requested permissions; "
          "loaded=false (report only)",
          report.mod_count, report.enabled_count,
          report.allowed_permission_count,
          report.denied_permission_count);
    if (ImGui::SmallButton("Load Mods"))
      state->last_error = mod71::load_mods(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        mod71::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- ADNL Character (adnl) -------------------------
struct AdnlState {
  std::string selected_entry;  // empty = none
  // Viewer scope the entry list is drawn for:
  // 0 private_agent, 1 local_operator, 2 research,
  // 3 public. Memory is only ever shown to
  // private_agent; research/public asking for memory
  // is refused by name in the data layer.
  int viewer_index = 0;
  float authored_confidence = 0.5f;
  int authored_payload_bytes = 0;
  int next_id = 1;
  std::string last_error;
};

struct AdnlResult {
  DrawResult draw;  // rows = entries shown to the viewer
  std::size_t entries_shown = 0;
  std::size_t perception_shown = 0;
  std::size_t action_shown = 0;
  std::size_t memory_shown = 0;
  std::size_t memory_redacted_shown = 0;
  std::size_t bars_shown = 0;
  bool connected = false;  // nothing connects here
  bool checkpoint_public = false;
  bool memory_public = false;
  bool personalized_training = false;
  std::string validation_error;
  std::string query_error;
};

inline AdnlResult draw_adnl_character(
    const char* window_title, AdnlState* state,
    adnl72::AdnlPanel* panel) {
  AdnlResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels83NullRefused:adnl";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("ADNL Character");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(agent %s, provenance %s, %zu entries; "
        "connected=false checkpoint_public=false "
        "memory_public=false "
        "personalized_training=false, real-brain "
        "connection NOT_VERIFIED)",
        panel->agent_id.c_str(),
        adnl72::provenance_name(panel->provenance),
        panel->entries.size());
    result.validation_error = adnl72::validate_panel(*panel);
    result.connected = panel->connected;
    result.checkpoint_public = panel->checkpoint_public;
    result.memory_public = panel->memory_public;
    result.personalized_training =
        panel->personalized_training;
    detail::error_line(result.validation_error);
    ImGui::TextDisabled(
        "Entry content is never stored or shown here: "
        "a label and a payload byte count are all the "
        "panel carries (content_included=false)");

    // Filter: category switches, time window and the
    // visible cap, through set_filter. Showing
    // nothing is refused by name.
    {
      adnl72::EntryFilter edit = panel->filter;
      bool edited = false;
      edited |=
          ImGui::Checkbox("Perception", &edit.show_perception);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Action", &edit.show_action);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Memory", &edit.show_memory);
      int since = static_cast<int>(edit.since_ms);
      if (detail::slider_int("Since (ms, authored)", &since,
                             0, 100000)) {
        edit.since_ms = since;
        if (edit.has_until && edit.until_ms < edit.since_ms)
          edit.until_ms = edit.since_ms;
        edited = true;
      }
      ImGui::SameLine();
      if (ImGui::Checkbox("Has until", &edit.has_until)) {
        edit.until_ms = edit.has_until ? edit.since_ms : 0;
        edited = true;
      }
      if (edit.has_until) {
        int until = static_cast<int>(edit.until_ms);
        if (detail::slider_int("Until (ms, authored)", &until,
                               since, 100000)) {
          edit.until_ms = until;
          edited = true;
        }
      }
      int max_visible = static_cast<int>(edit.max_visible);
      if (detail::slider_int("Max visible", &max_visible, 1,
                             static_cast<int>(
                                 adnl72::kMaxEntries))) {
        edit.max_visible =
            static_cast<std::size_t>(max_visible);
        edited = true;
      }
      int cap =
          static_cast<int>(panel->max_entries_per_category);
      if (detail::slider_int("Max entries per category",
                             &cap, 1,
                             static_cast<int>(
                                 adnl72::kMaxEntriesPerCategory)))
        state->last_error = adnl72::set_max_per_category(
            panel, static_cast<std::size_t>(cap));
      if (edited)
        state->last_error = adnl72::set_filter(panel, edit);
    }
    static const char* const kViewerNames[] = {
        "private_agent", "local_operator", "research",
        "public"};
    detail::combo_index("Viewer scope", &state->viewer_index,
                        kViewerNames, 4);
    const adnl72::ViewerScope viewer =
        static_cast<adnl72::ViewerScope>(state->viewer_index);

    ImGui::Separator();
    ImGui::TextUnformatted("Entries");
    const adnl72::QueryResult query =
        adnl72::query_entries(*panel, viewer);
    result.query_error = query.error;
    result.memory_redacted_shown = query.memory_redacted;
    detail::error_line(result.query_error);
    if (panel->entries.empty())
      ImGui::TextDisabled(
          "No perception/action/memory entries in this "
          "panel (empty document; author one below, "
          "none is invented and none is read from a "
          "brain)");
    else if (query.ok() && query.entries.empty())
      ImGui::TextDisabled(
          "No entries match the filter for viewer %s "
          "(%zu memory entries redacted)",
          kViewerNames[state->viewer_index],
          query.memory_redacted);
    for (const adnl72::PanelEntry& entry : query.entries) {
      ImGui::PushID(entry.entry_id.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label),
          "%s [%s] %lld ms label %s confidence %.3g "
          "payload %lld bytes visibility %s provenance "
          "%s content_included=false",
          entry.entry_id.c_str(),
          adnl72::entry_category_name(entry.category),
          static_cast<long long>(entry.timestamp_ms),
          entry.label.c_str(),
          static_cast<double>(entry.confidence),
          static_cast<long long>(entry.payload_bytes),
          adnl72::viewer_scope_name(entry.visibility),
          adnl72::provenance_name(entry.provenance));
      if (ImGui::Selectable(
              label, state->selected_entry == entry.entry_id))
        state->selected_entry = entry.entry_id;
      char bar_label[160];
      std::snprintf(bar_label, sizeof(bar_label),
                    "%s confidence %.3g",
                    entry.entry_id.c_str(),
                    static_cast<double>(entry.confidence));
      ImGui::ProgressBar(detail::clamp01(entry.confidence),
                         ImVec2(320.0f, 0.0f), bar_label);
      ++result.bars_shown;
      switch (entry.category) {
        case adnl72::EntryCategory::Perception:
          ++result.perception_shown;
          break;
        case adnl72::EntryCategory::Action:
          ++result.action_shown;
          break;
        case adnl72::EntryCategory::Memory:
          ++result.memory_shown;
          break;
      }
      ++result.entries_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (query.ok() && query.memory_redacted > 0)
      ImGui::TextDisabled(
          "%zu memory entries redacted for viewer %s "
          "(counted, never shown)",
          query.memory_redacted,
          kViewerNames[state->viewer_index]);

    // Author entries on user action only, with the
    // panel's own provenance and private visibility;
    // timestamps advance past the latest entry so
    // the authored order stays sorted.
    detail::slider_float("Authored confidence",
                         &state->authored_confidence, 0.0f,
                         1.0f, "%.3g");
    ImGui::SameLine();
    detail::slider_int("Authored payload bytes",
                       &state->authored_payload_bytes, 0,
                       65536);
    const auto add_entry = [&](adnl72::EntryCategory category) {
      adnl72::PanelEntry entry;
      entry.entry_id = detail::unique_id(
          "entry", &state->next_id,
          [&](const std::string& id) {
            return panel->find_entry(id) != nullptr;
          });
      entry.category = category;
      entry.timestamp_ms =
          panel->entries.empty()
              ? 1000
              : panel->entries.back().timestamp_ms + 1000;
      entry.label =
          std::string("authored_") +
          adnl72::entry_category_name(category);
      entry.confidence = state->authored_confidence;
      entry.payload_bytes = state->authored_payload_bytes;
      entry.visibility = adnl72::ViewerScope::PrivateAgent;
      entry.provenance = panel->provenance;
      entry.content_included = false;
      state->last_error = adnl72::add_entry(panel, entry);
      if (state->last_error.empty())
        state->selected_entry = entry.entry_id;
    };
    if (ImGui::SmallButton("Author Perception Entry"))
      add_entry(adnl72::EntryCategory::Perception);
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Action Entry"))
      add_entry(adnl72::EntryCategory::Action);
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Memory Entry"))
      add_entry(adnl72::EntryCategory::Memory);
    if (panel->find_entry(state->selected_entry) != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Entry")) {
        state->last_error = adnl72::remove_entry(
            panel, state->selected_entry);
        if (state->last_error.empty())
          state->selected_entry.clear();
      }
    }

    // Provenance cannot be relabelled after the fact.
    ImGui::Separator();
    ImGui::TextDisabled(
        "Provenance: %s (authored once; relabelling "
        "is refused by name)",
        adnl72::provenance_name(panel->provenance));
    if (ImGui::SmallButton("Relabel as real_brain"))
      state->last_error = adnl72::set_provenance(
          panel, adnl72::Provenance::RealBrain);
    ImGui::SameLine();
    if (ImGui::SmallButton("Relabel as imported_organ"))
      state->last_error = adnl72::set_provenance(
          panel, adnl72::Provenance::ImportedOrgan);
    ImGui::SameLine();
    if (ImGui::SmallButton("Relabel as mock"))
      state->last_error = adnl72::set_provenance(
          panel, adnl72::Provenance::Mock);

    const adnl72::AdnlReport report =
        adnl72::report_panel(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu entries (perception %zu, action "
          "%zu, memory %zu), %lld..%lld ms; "
          "connected=false (report only)",
          report.entry_count, report.perception_count,
          report.action_count, report.memory_count,
          static_cast<long long>(report.earliest_ms),
          static_cast<long long>(report.latest_ms));
    // Red-line actions, each refused by name in the
    // data layer, document intact.
    if (ImGui::SmallButton("Connect to Brain"))
      state->last_error = adnl72::connect_to_brain(*panel);
    ImGui::SameLine();
    if (ImGui::SmallButton("Export Checkpoint (public)"))
      state->last_error = adnl72::export_data(
          *panel, adnl72::ExportPayload::Checkpoint,
          adnl72::ViewerScope::Public);
    ImGui::SameLine();
    if (ImGui::SmallButton("Export Memory (research)"))
      state->last_error = adnl72::export_data(
          *panel, adnl72::ExportPayload::Memory,
          adnl72::ViewerScope::Research);
    if (ImGui::SmallButton("Export Perception Summary"))
      state->last_error = adnl72::export_data(
          *panel, adnl72::ExportPayload::PerceptionSummary,
          adnl72::ViewerScope::LocalOperator);
    ImGui::SameLine();
    if (ImGui::SmallButton("Request Personalized Training"))
      state->last_error =
          adnl72::request_personalized_training(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(all refused by name; checkpoint/memory "
        "never public, training always refused)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        adnl72::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Character Assets (VRM) (character_asset) ------
struct CharacterAssetState {
  std::string selected_asset;  // empty = none
  char display_name_buf[64] = {};
  char role_buf[64] = {};
  std::string buffer_asset_id;  // buffers' owner
  int next_id = 1;
  std::string last_error;
};

struct CharacterAssetResult {
  DrawResult draw;  // rows = character assets
  std::size_t assets_shown = 0;
  std::size_t private_likeness_shown = 0;
  std::size_t public_distribution_shown = 0;
  std::size_t bars_shown = 0;
  bool imported = false;  // nothing is imported here
  bool files_public = false;
  std::string validation_error;
};

inline CharacterAssetResult draw_character_assets(
    const char* window_title, CharacterAssetState* state,
    character72::CharacterPanel* panel) {
  CharacterAssetResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error =
        "Panels83NullRefused:character_asset";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Character Assets (VRM)");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(%zu assets; imported=false "
        "files_public=false, real VRM import "
        "NOT_VERIFIED)",
        panel->assets.size());
    result.validation_error =
        character72::validate_panel(*panel);
    result.imported = panel->imported;
    result.files_public = panel->files_public;
    detail::error_line(result.validation_error);
    ImGui::TextDisabled(
        "Public profiles carry no physical location: "
        "location_id stays empty, a location attempt "
        "is refused by name and never stored or "
        "echoed; a private likeness is never public");

    ImGui::Separator();
    ImGui::TextUnformatted("Assets");
    if (panel->assets.empty())
      ImGui::TextDisabled(
          "No character assets in this panel (empty "
          "document; author a manifest below, no file "
          "is imported and none is invented)");
    for (const character72::CharacterAsset& asset :
         panel->assets) {
      ImGui::PushID(asset.asset_id.c_str());
      char label[1280];
      std::snprintf(
          label, sizeof(label),
          "%s profile %s role %s location_id=(empty) "
          "height %d cm%s VRM %d.%d bones %d materials "
          "%d textures %d polygons %lld vertices %lld "
          "file %lld bytes sha256 %s licence %s author "
          "%s commercial=%s redistribution=%s "
          "modification=%s attribution=%s "
          "public_distribution=%s imported=false "
          "file_public=false",
          asset.asset_id.c_str(),
          asset.profile.display_name_id.c_str(),
          asset.profile.role_id.c_str(), asset.height_cm,
          asset.private_likeness ? " private_likeness" : "",
          asset.vrm.version_major, asset.vrm.version_minor,
          asset.vrm.bone_count, asset.vrm.material_count,
          asset.vrm.texture_count,
          static_cast<long long>(asset.vrm.polygon_count),
          static_cast<long long>(asset.vrm.vertex_count),
          static_cast<long long>(asset.vrm.file_bytes),
          asset.vrm.sha256_hex.empty() ? "(none authored)"
                                       : "(authored)",
          character72::license_name(asset.terms.license),
          asset.terms.author_id.c_str(),
          asset.terms.commercial_use ? "true" : "false",
          asset.terms.redistribution ? "true" : "false",
          asset.terms.modification ? "true" : "false",
          asset.terms.attribution_required ? "true" : "false",
          asset.terms.public_distribution ? "true" : "false");
      if (ImGui::Selectable(
              label, state->selected_asset == asset.asset_id))
        state->selected_asset = asset.asset_id;
      char bar_label[192];
      std::snprintf(bar_label, sizeof(bar_label),
                    "%s polygons %lld/%lld",
                    asset.asset_id.c_str(),
                    static_cast<long long>(
                        asset.vrm.polygon_count),
                    static_cast<long long>(
                        character72::kMaxPolygonCount));
      ImGui::ProgressBar(
          detail::clamp01(
              static_cast<float>(asset.vrm.polygon_count) /
              static_cast<float>(
                  character72::kMaxPolygonCount)),
          ImVec2(320.0f, 0.0f), bar_label);
      ++result.bars_shown;
      std::snprintf(bar_label, sizeof(bar_label),
                    "%s bones %d/%d", asset.asset_id.c_str(),
                    asset.vrm.bone_count,
                    character72::kMaxBoneCount);
      ImGui::ProgressBar(
          detail::clamp01(
              static_cast<float>(asset.vrm.bone_count) /
              static_cast<float>(character72::kMaxBoneCount)),
          ImVec2(320.0f, 0.0f), bar_label);
      ++result.bars_shown;
      if (asset.private_likeness)
        ++result.private_likeness_shown;
      if (asset.terms.public_distribution)
        ++result.public_distribution_shown;
      ++result.assets_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const auto add_asset = [&](bool private_likeness) {
      character72::CharacterAsset asset;
      asset.asset_id = detail::unique_id(
          private_likeness ? "private_character"
                           : "character",
          &state->next_id, [&](const std::string& id) {
            return panel->find_asset(id) != nullptr;
          });
      asset.profile.display_name_id = asset.asset_id;
      asset.profile.role_id = "authored_role";
      // location_id stays empty: public material
      // never states a physical location.
      asset.terms.license =
          character72::AssetLicense::PrivateOnly;
      asset.terms.author_id = "local_author";
      asset.private_likeness = private_likeness;
      state->last_error =
          character72::add_asset(panel, asset);
      if (state->last_error.empty())
        state->selected_asset = asset.asset_id;
    };
    if (ImGui::SmallButton("Author Asset Manifest"))
      add_asset(false);
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Private Likeness"))
      add_asset(true);
    const character72::CharacterAsset* selected =
        panel->find_asset(state->selected_asset);
    if (selected != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Asset")) {
        state->last_error = character72::remove_asset(
            panel, state->selected_asset);
        if (state->last_error.empty())
          state->selected_asset.clear();
        selected = panel->find_asset(state->selected_asset);
      }
    }
    ImGui::TextDisabled(
        "(manifest counts are authored claims checked "
        "for range/consistency, not measurements of a "
        "real file; height/VRM counts are authored via "
        "the data layer)");

    if (selected != nullptr) {
      // Public profile editing. The location attempt
      // button submits a location through set_profile
      // so the refusal is the data layer's own named
      // rule; the submitted value is never displayed,
      // stored or echoed.
      ImGui::Separator();
      ImGui::TextUnformatted("Selected public profile");
      if (state->buffer_asset_id != selected->asset_id) {
        state->buffer_asset_id = selected->asset_id;
        detail::copy_to_buffer(state->display_name_buf,
                               sizeof(state->display_name_buf),
                               selected->profile.display_name_id);
        detail::copy_to_buffer(state->role_buf,
                               sizeof(state->role_buf),
                               selected->profile.role_id);
      }
      detail::text_input("Display name id (authored)",
                         state->display_name_buf,
                         sizeof(state->display_name_buf));
      detail::text_input("Role id (authored)", state->role_buf,
                         sizeof(state->role_buf));
      ImGui::TextDisabled("location_id: (empty, refused "
                          "by name if authored)");
      if (ImGui::SmallButton("Apply Profile")) {
        character72::PublicProfile profile;
        profile.display_name_id = state->display_name_buf;
        profile.role_id = state->role_buf;
        state->last_error = character72::set_profile(
            panel, selected->asset_id, profile);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton(
              "Attempt Public Location (refused)")) {
        character72::PublicProfile profile =
            selected->profile;
        profile.location_id = "authored_location_attempt";
        state->last_error = character72::set_profile(
            panel, selected->asset_id, profile);
      }

      // Licence terms; attribution is coupled to the
      // licence kind, contradictions (private-only
      // with public terms, private likeness with
      // redistribution/public distribution, unknown
      // licence) are refused by name.
      ImGui::Separator();
      ImGui::TextUnformatted("Selected licence terms");
      character72::LicenseTerms edit = selected->terms;
      bool edited = false;
      static const char* const kLicenseNames[] = {
          "unknown", "private_only", "cc0",
          "cc_by",   "cc_by_sa",     "custom"};
      int license_index = static_cast<int>(edit.license);
      if (detail::combo_index("Licence", &license_index,
                              kLicenseNames, 6)) {
        edit.license = static_cast<character72::AssetLicense>(
            license_index);
        edited = true;
      }
      edited |= ImGui::Checkbox("Commercial use",
                                &edit.commercial_use);
      ImGui::SameLine();
      edited |=
          ImGui::Checkbox("Redistribution", &edit.redistribution);
      ImGui::SameLine();
      edited |=
          ImGui::Checkbox("Modification", &edit.modification);
      edited |= ImGui::Checkbox("Attribution required",
                                &edit.attribution_required);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Public distribution",
                                &edit.public_distribution);
      if (edited) {
        if (edit.license == character72::AssetLicense::Custom) {
          if (edit.license_id.empty())
            edit.license_id = "authored_custom_license";
        } else {
          edit.license_id.clear();
        }
        if (edit.license == character72::AssetLicense::CcBy ||
            edit.license == character72::AssetLicense::CcBySa)
          edit.attribution_required = true;
        if (edit.license == character72::AssetLicense::Cc0)
          edit.attribution_required = false;
        state->last_error = character72::set_terms(
            panel, selected->asset_id, edit);
      }
    }

    const character72::CharacterReport report =
        character72::report_panel(*panel);
    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu assets (%zu private likeness, "
          "%zu public distribution), %lld polygons, "
          "%lld file bytes, max bones %d; "
          "imported=false files_public=false (report "
          "only)",
          report.asset_count, report.private_likeness_count,
          report.public_distribution_count,
          static_cast<long long>(report.total_polygon_count),
          static_cast<long long>(report.total_file_bytes),
          report.max_bone_count);
    if (selected != nullptr) {
      if (ImGui::SmallButton("Import VRM"))
        state->last_error =
            character72::import_vrm(*panel, *selected);
      ImGui::SameLine();
      if (ImGui::SmallButton("Export Public File"))
        state->last_error = character72::export_public_file(
            *panel, selected->asset_id);
      ImGui::SameLine();
      ImGui::TextDisabled(
          "(both refused by name; a private likeness "
          "file is never public)");
    }
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", character72::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Behaviour Tree (behaviour_tree) ---------------
struct BehaviourTreeState {
  std::string selected_node;  // empty = none
  std::string selected_key;   // empty = none
  int next_id = 1;
  std::string last_error;
};

struct BehaviourTreeResult {
  DrawResult draw;  // rows = nodes + blackboard keys
  std::size_t nodes_shown = 0;
  std::size_t selectors_shown = 0;
  std::size_t sequences_shown = 0;
  std::size_t decorators_shown = 0;
  std::size_t leaves_shown = 0;
  std::size_t blackboard_shown = 0;
  std::size_t preorder_shown = 0;
  std::size_t max_depth_shown = 0;
  bool strict_valid_shown = false;
  bool executed = false;  // nothing executes here
  std::string validation_error;  // strict whole-tree
  std::string shape_error;       // draft graph shape
};

inline BehaviourTreeResult draw_behaviour_tree(
    const char* window_title, BehaviourTreeState* state,
    behaviortree72::BehaviorTreePanel* panel) {
  BehaviourTreeResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error =
        "Panels83NullRefused:behaviour_tree";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Behaviour Tree");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(tree %s, root %s, %zu nodes, %zu blackboard "
        "keys; executed=false, real execution "
        "NOT_VERIFIED)",
        panel->tree_id.c_str(),
        panel->root_id.empty() ? "(none authored)"
                               : panel->root_id.c_str(),
        panel->nodes.size(), panel->blackboard.size());
    result.validation_error =
        behaviortree72::validate_panel(*panel);
    result.shape_error =
        behaviortree72::validate_graph_shape(*panel);
    result.strict_valid_shown = result.validation_error.empty();
    result.executed = panel->executed;
    detail::error_line(result.shape_error);
    if (result.shape_error.empty() &&
        !result.validation_error.empty())
      ImGui::TextDisabled(
          "Draft tree (strict whole-tree check): %s",
          result.validation_error.c_str());

    // Blackboard rows.
    ImGui::Separator();
    ImGui::TextUnformatted("Blackboard");
    if (panel->blackboard.empty())
      ImGui::TextDisabled(
          "No blackboard keys in this panel (empty "
          "document; author one below, none is "
          "invented)");
    for (const behaviortree72::BlackboardEntry& entry :
         panel->blackboard) {
      ImGui::PushID(entry.key.c_str());
      char label[384];
      std::snprintf(label, sizeof(label), "%s [%s] %s",
                    entry.key.c_str(),
                    behaviortree72::blackboard_type_name(
                        entry.type),
                    entry.writable ? "writable" : "read-only");
      if (ImGui::Selectable(label,
                            state->selected_key == entry.key))
        state->selected_key = entry.key;
      ++result.blackboard_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Author Blackboard Bool Key")) {
      behaviortree72::BlackboardEntry entry;
      entry.key = detail::unique_id(
          "key", &state->next_id, [&](const std::string& id) {
            return panel->find_key(id) != nullptr;
          });
      entry.type = behaviortree72::BlackboardType::Bool;
      entry.writable = true;
      state->last_error =
          behaviortree72::add_blackboard_key(panel, entry);
      if (state->last_error.empty())
        state->selected_key = entry.key;
    }
    if (panel->find_key(state->selected_key) != nullptr) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Blackboard Key")) {
        state->last_error =
            behaviortree72::remove_blackboard_key(
                panel, state->selected_key);
        if (state->last_error.empty())
          state->selected_key.clear();
      }
    }

    // Node rows: preorder with depth indentation when
    // strictly valid, sorted draft order otherwise.
    ImGui::Separator();
    ImGui::TextUnformatted("Nodes");
    if (panel->nodes.empty())
      ImGui::TextDisabled(
          "No behaviour nodes in this panel (empty "
          "draft; author leaves below, then composites "
          "over unparented nodes, none is invented)");
    const behaviortree72::BehaviorTreeReport report =
        behaviortree72::report_panel(*panel);
    const auto depth_of = [&](const std::string& node_id) {
      std::size_t depth = 0;
      std::string cursor = node_id;
      for (std::size_t guard = 0;
           guard <= panel->nodes.size(); ++guard) {
        std::string parent;
        for (const behaviortree72::TreeNode& node :
             panel->nodes)
          for (const std::string& child : node.children)
            if (child == cursor) parent = node.node_id;
        if (parent.empty()) break;
        cursor = parent;
        ++depth;
      }
      return depth;
    };
    std::vector<std::string> row_order;
    if (report.ok()) {
      row_order = report.preorder;
      result.preorder_shown = row_order.size();
      result.max_depth_shown = report.max_depth;
    } else {
      for (const behaviortree72::TreeNode& node : panel->nodes)
        row_order.push_back(node.node_id);
    }
    for (const std::string& node_id : row_order) {
      const behaviortree72::TreeNode* node =
          panel->find_node(node_id);
      if (node == nullptr) continue;
      ImGui::PushID(node->node_id.c_str());
      std::string children;
      for (const std::string& child : node->children) {
        if (!children.empty()) children += ",";
        children += child;
      }
      char label[1280];
      std::snprintf(
          label, sizeof(label),
          "%s%s [%s%s%s] children [%s] blackboard %s "
          "%s %s%s",
          std::string(depth_of(node->node_id) * 2, ' ')
              .c_str(),
          node->node_id.c_str(),
          behaviortree72::node_type_name(node->type),
          node->type == behaviortree72::NodeType::Decorator
              ? " "
              : "",
          node->type == behaviortree72::NodeType::Decorator
              ? behaviortree72::decorator_kind_name(
                    node->decorator_kind)
              : (node->type == behaviortree72::NodeType::Leaf
                     ? behaviortree72::leaf_kind_name(
                           node->leaf_kind)
                     : ""),
          children.c_str(),
          node->blackboard_key.empty()
              ? "(none)"
              : node->blackboard_key.c_str(),
          behaviortree72::blackboard_type_name(
              node->blackboard_type),
          behaviortree72::blackboard_access_name(
              node->blackboard_access),
          panel->root_id == node->node_id ? " (root)" : "");
      if (ImGui::Selectable(
              label, state->selected_node == node->node_id))
        state->selected_node = node->node_id;
      if (node->type == behaviortree72::NodeType::Decorator)
        ImGui::TextDisabled(
            "  decorator params repeat %d cooldown %d "
            "ms timeout %d ms",
            node->repeat_count, node->cooldown_ms,
            node->timeout_ms);
      if (node->type == behaviortree72::NodeType::Leaf)
        ImGui::TextDisabled("  leaf ref %s",
                            node->leaf_ref.c_str());
      switch (node->type) {
        case behaviortree72::NodeType::Selector:
          ++result.selectors_shown;
          break;
        case behaviortree72::NodeType::Sequence:
          ++result.sequences_shown;
          break;
        case behaviortree72::NodeType::Decorator:
          ++result.decorators_shown;
          break;
        case behaviortree72::NodeType::Leaf:
          ++result.leaves_shown;
          break;
      }
      ++result.nodes_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }

    // Authoring: leaves first, then composites over
    // the first unparented draft nodes (a composite
    // with too few children is refused by name in
    // this layer before the data layer is asked).
    const auto unparented = [&]() {
      std::vector<std::string> out;
      for (const behaviortree72::TreeNode& node : panel->nodes) {
        if (node.node_id == panel->root_id) continue;
        bool has_parent = false;
        for (const behaviortree72::TreeNode& other :
             panel->nodes)
          for (const std::string& child : other.children)
            if (child == node.node_id) has_parent = true;
        if (!has_parent) out.push_back(node.node_id);
      }
      return out;
    };
    if (ImGui::SmallButton("Author Action Leaf")) {
      behaviortree72::TreeNode node;
      node.node_id = detail::unique_id(
          "act", &state->next_id, [&](const std::string& id) {
            return panel->find_node(id) != nullptr;
          });
      node.type = behaviortree72::NodeType::Leaf;
      node.leaf_kind = behaviortree72::LeafKind::Action;
      node.leaf_ref = "authored_" + node.node_id;
      state->last_error =
          behaviortree72::add_node(panel, node);
      if (state->last_error.empty())
        state->selected_node = node.node_id;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Condition Leaf")) {
      const behaviortree72::BlackboardEntry* key = nullptr;
      for (const behaviortree72::BlackboardEntry& entry :
           panel->blackboard)
        if (entry.type == behaviortree72::BlackboardType::Bool)
          key = &entry;
      if (key == nullptr) {
        state->last_error =
            "BehaviourTreeAuthorConditionRefused:no_bool_"
            "blackboard_key:executed=false";
      } else {
        behaviortree72::TreeNode node;
        node.node_id = detail::unique_id(
            "cond", &state->next_id,
            [&](const std::string& id) {
              return panel->find_node(id) != nullptr;
            });
        node.type = behaviortree72::NodeType::Leaf;
        node.leaf_kind = behaviortree72::LeafKind::Condition;
        node.leaf_ref = "authored_" + node.node_id;
        node.blackboard_key = key->key;
        node.blackboard_type = key->type;
        node.blackboard_access =
            behaviortree72::BlackboardAccess::Read;
        state->last_error =
            behaviortree72::add_node(panel, node);
        if (state->last_error.empty())
          state->selected_node = node.node_id;
      }
    }
    const auto add_composite =
        [&](behaviortree72::NodeType type, const char* prefix) {
          const std::vector<std::string> free_nodes =
              unparented();
          if (free_nodes.size() < 2) {
            state->last_error =
                "BehaviourTreeAuthorCompositeRefused:"
                "unparented_nodes=" +
                std::to_string(free_nodes.size()) +
                ":need=2:executed=false";
            return;
          }
          behaviortree72::TreeNode node;
          node.node_id = detail::unique_id(
              prefix, &state->next_id,
              [&](const std::string& id) {
                return panel->find_node(id) != nullptr;
              });
          node.type = type;
          node.children = {free_nodes[0], free_nodes[1]};
          state->last_error =
              behaviortree72::add_node(panel, node);
          if (state->last_error.empty())
            state->selected_node = node.node_id;
        };
    if (ImGui::SmallButton("Author Selector (2 unparented)"))
      add_composite(behaviortree72::NodeType::Selector, "sel");
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Sequence (2 unparented)"))
      add_composite(behaviortree72::NodeType::Sequence, "seq");
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Inverter (1 unparented)")) {
      const std::vector<std::string> free_nodes = unparented();
      if (free_nodes.empty()) {
        state->last_error =
            "BehaviourTreeAuthorDecoratorRefused:"
            "unparented_nodes=0:need=1:executed=false";
      } else {
        behaviortree72::TreeNode node;
        node.node_id = detail::unique_id(
            "dec", &state->next_id, [&](const std::string& id) {
              return panel->find_node(id) != nullptr;
            });
        node.type = behaviortree72::NodeType::Decorator;
        node.decorator_kind =
            behaviortree72::DecoratorKind::Inverter;
        node.children = {free_nodes[0]};
        state->last_error =
            behaviortree72::add_node(panel, node);
        if (state->last_error.empty())
          state->selected_node = node.node_id;
      }
    }
    ImGui::TextDisabled(
        "(%zu unparented draft nodes; child lists are "
        "authored via the data layer beyond this)",
        unparented().size());
    const behaviortree72::TreeNode* selected =
        panel->find_node(state->selected_node);
    if (selected != nullptr) {
      if (ImGui::SmallButton("Set Root to Selected")) {
        state->last_error = behaviortree72::set_root(
            panel, state->selected_node);
        selected = panel->find_node(state->selected_node);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Node")) {
        state->last_error = behaviortree72::remove_node(
            panel, state->selected_node);
        if (state->last_error.empty())
          state->selected_node.clear();
        selected = panel->find_node(state->selected_node);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Tick Selected Node"))
        state->last_error = behaviortree72::tick_node(
            *panel, state->selected_node);
    }

    if (report.ok())
      ImGui::TextDisabled(
          "Report: %zu nodes (selector %zu, sequence "
          "%zu, decorator %zu, leaf %zu), %zu "
          "blackboard keys, max depth %zu; "
          "executed=false (report only)",
          report.node_count, report.selector_count,
          report.sequence_count, report.decorator_count,
          report.leaf_count, report.blackboard_key_count,
          report.max_depth);
    if (ImGui::SmallButton("Execute Tree"))
      state->last_error =
          behaviortree72::execute_tree(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(refused by name in the data layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", behaviortree72::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- UI Editor (ui_editor) -------------------------
struct UiEditorState {
  std::string selected_widget;  // empty = none
  char text_buf[256] = {};
  std::string buffer_widget_id;  // text buffer owner
  int next_id = 1;
  // Counted export preview only; -1 = not run yet.
  int last_export_nodes = -1;
  std::string last_error;
};

struct UiEditorResult {
  DrawResult draw;  // rows = widgets
  std::size_t widgets_shown = 0;
  std::size_t roots_shown = 0;
  std::size_t containers_shown = 0;
  std::size_t canvas_widgets_shown = 0;
  std::size_t max_depth_shown = 0;
  float ui_scale_shown = 0.0f;
  bool applied = false;  // nothing applies to runtime
  std::string validation_error;
  std::string resolve_error;
};

inline UiEditorResult draw_ui_editor(
    const char* window_title, UiEditorState* state,
    ui62::UiPanel* panel) {
  UiEditorResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels83NullRefused:ui_editor";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("UI Editor");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(canvas %s %.3gx%.3g %s, %zu widgets; "
        "applied=false, real UI runtime NOT_VERIFIED)",
        panel->canvas.id.c_str(),
        static_cast<double>(panel->canvas.design_w),
        static_cast<double>(panel->canvas.design_h),
        ui62::scale_mode_name(panel->canvas.scale_mode),
        panel->widgets.size());
    result.validation_error = ui62::validate_panel(*panel);
    result.applied = false;
    result.roots_shown = panel->children_of("").size();
    result.max_depth_shown = ui62::max_depth(*panel);
    detail::error_line(result.validation_error);

    // Canvas settings through set_canvas; slider
    // bounds keep authored sizes inside the data
    // layer's caps.
    {
      ui62::Canvas edit = panel->canvas;
      bool edited = false;
      edited |= detail::slider_float(
          "Design width", &edit.design_w, 320.0f, 3840.0f,
          "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Design height", &edit.design_h, 240.0f, 2160.0f,
          "%.3g");
      edited |= detail::slider_float(
          "Reference width", &edit.reference_w, 320.0f,
          3840.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Reference height", &edit.reference_h, 240.0f,
          2160.0f, "%.3g");
      edited |= detail::slider_float("Match (0 width, 1 height)",
                                     &edit.match, 0.0f, 1.0f,
                                     "%.3g");
      ImGui::SameLine();
      static const char* const kScaleNames[] = {
          "constant-pixel", "scale-with-size", "expand"};
      int scale_index = static_cast<int>(edit.scale_mode);
      if (detail::combo_index("Scale mode", &scale_index,
                              kScaleNames, 3)) {
        edit.scale_mode =
            static_cast<ui62::ScaleMode>(scale_index);
        edited = true;
      }
      if (edited)
        state->last_error = ui62::set_canvas(panel, edit);
    }

    // Resolved rects at the design size drive both
    // the row readouts and the preview canvas.
    const ui62::ResolveAllResult resolved = ui62::resolve_all(
        *panel, panel->canvas.design_w, panel->canvas.design_h);
    result.resolve_error = resolved.error;
    result.ui_scale_shown = resolved.ui_scale;
    detail::error_line(result.resolve_error);
    const auto depth_of = [&](const ui62::Widget& widget) {
      std::size_t depth = 0;
      std::string parent = widget.parent_id;
      for (std::size_t guard = 0;
           guard <= panel->widgets.size() && !parent.empty();
           ++guard) {
        ++depth;
        const ui62::Widget* up = panel->find_widget(parent);
        if (up == nullptr) break;
        parent = up->parent_id;
      }
      return depth;
    };

    ImGui::Separator();
    ImGui::TextUnformatted("Widgets");
    if (panel->widgets.empty())
      ImGui::TextDisabled(
          "No widgets in this panel (empty document; "
          "author one below, none is invented)");
    for (const ui62::Widget& widget : panel->widgets) {
      ImGui::PushID(widget.id.c_str());
      const wf::framework::UiRect* rect =
          resolved.find(widget.id);
      char label[1536];
      std::snprintf(
          label, sizeof(label),
          "%s%s [%s] parent %s anchor (%.3g,%.3g)-(%.3g,"
          "%.3g) pivot (%.3g,%.3g) offsets (%.3g,%.3g)-"
          "(%.3g,%.3g) min (%.3g,%.3g)%s%s font %.3g%s%s "
          "resolved %s",
          std::string(depth_of(widget) * 2, ' ').c_str(),
          widget.id.c_str(), ui62::widget_kind_name(widget.kind),
          widget.parent_id.empty() ? "(canvas)"
                                   : widget.parent_id.c_str(),
          static_cast<double>(widget.anchor_min_x),
          static_cast<double>(widget.anchor_min_y),
          static_cast<double>(widget.anchor_max_x),
          static_cast<double>(widget.anchor_max_y),
          static_cast<double>(widget.pivot_x),
          static_cast<double>(widget.pivot_y),
          static_cast<double>(widget.offset_min_x),
          static_cast<double>(widget.offset_min_y),
          static_cast<double>(widget.offset_max_x),
          static_cast<double>(widget.offset_max_y),
          static_cast<double>(widget.min_w),
          static_cast<double>(widget.min_h),
          ui62::kind_has_text(widget.kind) ? " text " : "",
          ui62::kind_has_text(widget.kind)
              ? widget.text.c_str()
              : "",
          static_cast<double>(widget.font_size),
          widget.visible ? " visible" : " hidden",
          widget.enabled ? " enabled" : " disabled",
          rect != nullptr ? "yes" : "no");
      if (ImGui::Selectable(
              label, state->selected_widget == widget.id))
        state->selected_widget = widget.id;
      if (rect != nullptr)
        ImGui::TextDisabled(
            "  resolved rect x %.3g y %.3g w %.3g h %.3g "
            "at ui_scale %.3g",
            static_cast<double>(rect->x),
            static_cast<double>(rect->y),
            static_cast<double>(rect->w),
            static_cast<double>(rect->h),
            static_cast<double>(resolved.ui_scale));
      if (ui62::kind_is_container(widget.kind))
        ++result.containers_shown;
      ++result.widgets_shown;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    const ui62::Widget* selected =
        panel->find_widget(state->selected_widget);
    const auto add_widget = [&](ui62::WidgetKind kind,
                                const char* prefix) {
      ui62::Widget widget;
      widget.id = detail::unique_id(
          prefix, &state->next_id, [&](const std::string& id) {
            return panel->find_widget(id) != nullptr;
          });
      widget.kind = kind;
      // Parent: the selected container, else canvas.
      if (selected != nullptr &&
          ui62::kind_is_container(selected->kind))
        widget.parent_id = selected->id;
      widget.offset_max_x = 200.0f;
      widget.offset_max_y =
          kind == ui62::WidgetKind::Box ? 120.0f : 40.0f;
      if (ui62::kind_has_text(widget.kind))
        widget.text = "authored_" + widget.id;
      state->last_error = ui62::add_widget(panel, widget);
      if (state->last_error.empty())
        state->selected_widget = widget.id;
    };
    if (ImGui::SmallButton("Author Box"))
      add_widget(ui62::WidgetKind::Box, "box");
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Text"))
      add_widget(ui62::WidgetKind::Text, "text");
    ImGui::SameLine();
    if (ImGui::SmallButton("Author Button"))
      add_widget(ui62::WidgetKind::Button, "button");
    ImGui::TextDisabled(
        "(new widgets parent to the selected container, "
        "else the canvas root)");
    selected = panel->find_widget(state->selected_widget);
    if (selected != nullptr) {
      if (ImGui::SmallButton("Remove Widget")) {
        state->last_error =
            ui62::remove_widget(panel, state->selected_widget);
        if (state->last_error.empty())
          state->selected_widget.clear();
        selected = panel->find_widget(state->selected_widget);
      }
      if (selected != nullptr) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Remove Subtree")) {
          std::size_t removed = 0;
          state->last_error = ui62::remove_subtree(
              panel, state->selected_widget, &removed);
          if (state->last_error.empty())
            state->selected_widget.clear();
          selected =
              panel->find_widget(state->selected_widget);
        }
      }
    }

    // Selected widget editing through update_widget
    // (id and parent are kept; reparenting is a data
    // layer move, not invented here). Anchor sliders
    // are coupled so min never passes max.
    selected = panel->find_widget(state->selected_widget);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::TextUnformatted("Selected widget");
      ui62::Widget edit = *selected;
      bool edited = false;
      edited |= ImGui::Checkbox("Visible", &edit.visible);
      ImGui::SameLine();
      edited |= ImGui::Checkbox("Enabled", &edit.enabled);
      edited |= detail::slider_float(
          "Anchor min x", &edit.anchor_min_x, 0.0f,
          edit.anchor_max_x, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Anchor max x", &edit.anchor_max_x, edit.anchor_min_x,
          1.0f, "%.3g");
      edited |= detail::slider_float(
          "Anchor min y", &edit.anchor_min_y, 0.0f,
          edit.anchor_max_y, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Anchor max y", &edit.anchor_max_y, edit.anchor_min_y,
          1.0f, "%.3g");
      edited |= detail::slider_float(
          "Offset max x (width)", &edit.offset_max_x, 0.0f,
          2000.0f, "%.3g");
      ImGui::SameLine();
      edited |= detail::slider_float(
          "Offset max y (height)", &edit.offset_max_y, 0.0f,
          2000.0f, "%.3g");
      if (ui62::kind_has_text(edit.kind))
        edited |= detail::slider_float(
            "Font size", &edit.font_size, ui62::kMinFontSize,
            ui62::kMaxFontSize, "%.3g");
      if (edited)
        state->last_error = ui62::update_widget(panel, edit);
      if (ui62::kind_has_text(selected->kind)) {
        if (state->buffer_widget_id != selected->id) {
          state->buffer_widget_id = selected->id;
          detail::copy_to_buffer(state->text_buf,
                                 sizeof(state->text_buf),
                                 selected->text);
        }
        detail::text_input("Widget text (authored)",
                           state->text_buf,
                           sizeof(state->text_buf));
        if (ImGui::SmallButton("Apply Text")) {
          ui62::Widget text_edit = *selected;
          text_edit.text = state->text_buf;
          state->last_error =
              ui62::update_widget(panel, text_edit);
        }
      }
    }

    // Canvas preview: resolved rects scaled into the
    // preview area, pivot points marked. Invisible
    // widgets are drawn dim and still counted.
    ImGui::Separator();
    ImGui::TextUnformatted("Canvas preview (resolved)");
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float preview_w = 480.0f;
    const float preview_h =
        panel->canvas.design_w > 0.0f
            ? preview_w * panel->canvas.design_h /
                  panel->canvas.design_w
            : 270.0f;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRect(
        origin, ImVec2(origin.x + preview_w,
                       origin.y + preview_h),
        IM_COL32(160, 160, 170, 255));
    if (resolved.ok()) {
      const float scale_x =
          preview_w / panel->canvas.design_w;
      const float scale_y =
          preview_h / panel->canvas.design_h;
      for (const ui62::Widget& widget : panel->widgets) {
        const wf::framework::UiRect* rect =
            resolved.find(widget.id);
        if (rect == nullptr) continue;
        const ImVec2 min(origin.x + rect->x * scale_x,
                         origin.y + rect->y * scale_y);
        const ImVec2 max(
            origin.x + (rect->x + rect->w) * scale_x,
            origin.y + (rect->y + rect->h) * scale_y);
        const ImU32 color =
            !widget.visible
                ? IM_COL32(90, 90, 100, 160)
                : (state->selected_widget == widget.id
                       ? IM_COL32(90, 200, 120, 255)
                       : IM_COL32(90, 150, 230, 255));
        draw_list->AddRect(min, max, color);
        const std::pair<float, float> pivot =
            ui62::pivot_point(widget, *rect);
        draw_list->AddCircleFilled(
            ImVec2(origin.x + pivot.first * scale_x,
                   origin.y + pivot.second * scale_y),
            2.5f, color);
        ++result.canvas_widgets_shown;
      }
    }
    ImGui::Dummy(ImVec2(preview_w, preview_h));
    if (panel->widgets.empty())
      ImGui::TextDisabled(
          "Canvas preview is empty (no widgets to "
          "resolve)");

    ImGui::TextDisabled(
        "Report: %zu widgets, %zu roots, %zu "
        "containers, max depth %zu, ui_scale %.3g; "
        "applied=false (report only)",
        panel->widgets.size(), result.roots_shown,
        result.containers_shown, result.max_depth_shown,
        static_cast<double>(resolved.ui_scale));
    if (ImGui::SmallButton("Export Node Tree (preview)")) {
      const ui62::NodeExportResult exported =
          ui62::export_node_tree(*panel,
                                 panel->canvas.design_w,
                                 panel->canvas.design_h);
      state->last_error = exported.error;
      if (exported.ok()) {
        int count = 0;
        std::vector<const wf::ui::Node*> stack;
        stack.push_back(&exported.root);
        while (!stack.empty()) {
          const wf::ui::Node* node = stack.back();
          stack.pop_back();
          ++count;
          for (const wf::ui::Node& child : node->children)
            stack.push_back(&child);
        }
        state->last_export_nodes = count;
      }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Apply to Runtime"))
      state->last_error = refuse_apply_ui_editor(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(export is a counted preview; apply refused "
        "by name, applied=false)");
    if (state->last_export_nodes >= 0)
      ImGui::TextDisabled(
          "Last export preview: %d runtime nodes "
          "(canvas root included, nothing applied)",
          state->last_export_nodes);
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        ui62::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels83
