#pragma once

// Shuttleforge editor step 4 (fifty-fourth cut, 2026-12-26):
// menu / toolbar action registry, data layer. Every menu
// item and toolbar button is a registered action: stable
// id, label, menu path, shortcut, enable condition, and an
// execute callback supplied by the app. Duplicate id or
// duplicate shortcut registration is a named refusal (two
// actions fighting over Ctrl+S must fail loudly at startup,
// not at keypress). Executing an unknown, disabled, or
// unbound action is a named refusal; the callback's own
// error propagates. Enable conditions read an explicit
// context (play mode / selection / document / dirty), so
// Play/Stop/Save-Layout enablement is testable headless.
// Real-window GUI NOT_VERIFIED. Header-only.

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"

namespace wf::editor::actions54 {

inline constexpr bool kRealWindowVerified = false;

enum class EnableWhen {
  Always,
  HasDocument,
  HasSelection,
  SelectionUnlocked,  // selection present and not locked
  EditModeOnly,       // PlayMode::Edit (Play, Save Layout)
  PlayingOnly,        // PlayInEditor or Paused (Stop)
  PausedOrPlaying,    // resume/pause toggle surface
  DocumentDirty,      // unsaved changes (Save Scene)
};
inline const char* enable_when_name(EnableWhen w) {
  switch (w) {
    case EnableWhen::Always: return "always";
    case EnableWhen::HasDocument: return "has_document";
    case EnableWhen::HasSelection: return "has_selection";
    case EnableWhen::SelectionUnlocked:
      return "selection_unlocked";
    case EnableWhen::EditModeOnly: return "edit_mode_only";
    case EnableWhen::PlayingOnly: return "playing_only";
    case EnableWhen::PausedOrPlaying:
      return "paused_or_playing";
    case EnableWhen::DocumentDirty: return "document_dirty";
  }
  return "?";
}

struct ActionContext {
  shell::PlayMode play = shell::PlayMode::Edit;
  bool has_document = false;
  bool has_selection = false;
  bool selection_locked = false;
  bool document_dirty = false;
};

inline bool enable_condition_met(EnableWhen w,
                                 const ActionContext& ctx) {
  switch (w) {
    case EnableWhen::Always: return true;
    case EnableWhen::HasDocument: return ctx.has_document;
    case EnableWhen::HasSelection: return ctx.has_selection;
    case EnableWhen::SelectionUnlocked:
      return ctx.has_selection && !ctx.selection_locked;
    case EnableWhen::EditModeOnly:
      return ctx.play == shell::PlayMode::Edit;
    case EnableWhen::PlayingOnly:
      return ctx.play == shell::PlayMode::PlayInEditor ||
             ctx.play == shell::PlayMode::Paused;
    case EnableWhen::PausedOrPlaying:
      return ctx.play == shell::PlayMode::PlayInEditor ||
             ctx.play == shell::PlayMode::Paused;
    case EnableWhen::DocumentDirty:
      return ctx.has_document && ctx.document_dirty;
  }
  return false;
}

// Callback returns "" on success or a named error.
using ActionFn =
    std::function<std::string(const ActionContext&)>;

struct ActionDesc {
  std::string id;         // "play", "save_layout", ...
  std::string label;      // menu/toolbar text
  std::string menu_path;  // "Play/Play", "Window/Save Layout"
  std::string shortcut;   // "Ctrl+S", "F5", "" = none
  EnableWhen enable = EnableWhen::Always;
  bool in_toolbar = false;
  ActionFn run;  // bound by the app; empty = unbound
};

// Shortcut shape: [Ctrl+][Alt+][Shift+]<Key>, Key is one
// printable char or F1..F12 / Delete / Escape / Space.
// "" (no shortcut) is valid. Returns "" or a named error.
inline std::string validate_shortcut(const std::string& sc) {
  if (sc.empty()) return "";
  std::string rest = sc;
  auto eat = [&rest](const char* prefix) {
    const std::string p = prefix;
    if (rest.compare(0, p.size(), p) == 0) {
      rest = rest.substr(p.size());
      return true;
    }
    return false;
  };
  const bool ctrl = eat("Ctrl+");
  const bool alt = eat("Alt+");
  const bool shift = eat("Shift+");
  (void)ctrl;
  (void)alt;
  (void)shift;
  if (rest.empty() ||
      rest.find('+') != std::string::npos ||
      rest.find(' ') != std::string::npos)
    return "ActionShortcutMalformed:shortcut=" + sc;
  if (rest.size() == 1) {
    const char c = rest[0];
    const bool ok = (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9');
    return ok ? "" : "ActionShortcutMalformed:shortcut=" + sc;
  }
  static const char* kNamed[] = {"F1", "F2", "F3", "F4", "F5",
                                 "F6", "F7", "F8", "F9", "F10",
                                 "F11", "F12", "Delete",
                                 "Escape", "Space"};
  for (const char* n : kNamed)
    if (rest == n) return "";
  return "ActionShortcutMalformed:shortcut=" + sc;
}

class ActionRegistry {
 public:
  // Duplicate id / duplicate non-empty shortcut / empty
  // id or label / malformed shortcut: named refusal, the
  // registry is left unchanged.
  std::string register_action(ActionDesc desc) {
    if (desc.id.empty()) return "ActionIdEmpty";
    if (desc.label.empty())
      return "ActionLabelEmpty:id=" + desc.id;
    const std::string sc = validate_shortcut(desc.shortcut);
    if (!sc.empty()) return sc + ":id=" + desc.id;
    for (const ActionDesc& a : actions_) {
      if (a.id == desc.id)
        return "ActionDuplicateId:id=" + desc.id;
      if (!desc.shortcut.empty() &&
          a.shortcut == desc.shortcut)
        return "ActionDuplicateShortcut:shortcut=" +
               desc.shortcut + ":id=" + desc.id +
               ":held_by=" + a.id;
    }
    actions_.push_back(std::move(desc));
    return "";
  }

  // Bind (or rebind) the execute callback. Unknown id is
  // a named refusal; binding an empty fn unbinds.
  std::string bind(const std::string& id, ActionFn fn) {
    for (ActionDesc& a : actions_)
      if (a.id == id) {
        a.run = std::move(fn);
        return "";
      }
    return "ActionUnknown:id=" + id;
  }

  const ActionDesc* find(const std::string& id) const {
    for (const ActionDesc& a : actions_)
      if (a.id == id) return &a;
    return nullptr;
  }
  const ActionDesc* find_by_shortcut(
      const std::string& shortcut) const {
    if (shortcut.empty()) return nullptr;
    for (const ActionDesc& a : actions_)
      if (a.shortcut == shortcut) return &a;
    return nullptr;
  }
  bool is_enabled(const std::string& id,
                  const ActionContext& ctx) const {
    const ActionDesc* a = find(id);
    return a != nullptr &&
           enable_condition_met(a->enable, ctx);
  }
  std::vector<const ActionDesc*> toolbar_actions() const {
    std::vector<const ActionDesc*> out;
    for (const ActionDesc& a : actions_)
      if (a.in_toolbar) out.push_back(&a);
    return out;
  }
  std::size_t size() const { return actions_.size(); }
  const std::vector<ActionDesc>& actions() const {
    return actions_;
  }

  // Execute by id: unknown / disabled / unbound are named
  // refusals and the callback does not run; otherwise the
  // callback's error (or "") is the result.
  std::string execute(const std::string& id,
                      const ActionContext& ctx) const {
    const ActionDesc* a = find(id);
    if (a == nullptr) return "ActionUnknown:id=" + id;
    if (!enable_condition_met(a->enable, ctx))
      return "ActionDisabled:id=" + id + ":requires=" +
             enable_when_name(a->enable) + ":play=" +
             shell::play_mode_name(ctx.play);
    if (!a->run) return "ActionUnbound:id=" + id;
    return a->run(ctx);
  }

  std::string execute_shortcut(
      const std::string& shortcut,
      const ActionContext& ctx) const {
    const ActionDesc* a = find_by_shortcut(shortcut);
    if (a == nullptr)
      return "ActionShortcutUnbound:shortcut=" + shortcut;
    return execute(a->id, ctx);
  }

 private:
  std::vector<ActionDesc> actions_;
};

// Built-in menu/toolbar set (descriptors only; the app
// binds callbacks). Play/Stop mirror the shell play-mode
// machine; Save Layout is edit-mode only (layout53 ini).
inline std::vector<ActionDesc> builtin_action_descs() {
  auto make = [](const char* id, const char* label,
                 const char* menu, const char* shortcut,
                 EnableWhen enable, bool toolbar) {
    ActionDesc d;
    d.id = id;
    d.label = label;
    d.menu_path = menu;
    d.shortcut = shortcut;
    d.enable = enable;
    d.in_toolbar = toolbar;
    return d;
  };
  return {
      make("save_scene", "Save Scene", "File/Save Scene",
           "Ctrl+S", EnableWhen::DocumentDirty, true),
      make("undo", "Undo", "Edit/Undo", "Ctrl+Z",
           EnableWhen::HasDocument, true),
      make("redo", "Redo", "Edit/Redo", "Ctrl+Shift+Z",
           EnableWhen::HasDocument, true),
      make("delete_selection", "Delete", "Edit/Delete",
           "Delete", EnableWhen::SelectionUnlocked, false),
      make("play", "Play", "Play/Play", "F5",
           EnableWhen::EditModeOnly, true),
      make("pause", "Pause", "Play/Pause", "F6",
           EnableWhen::PausedOrPlaying, true),
      make("stop", "Stop", "Play/Stop", "Shift+F5",
           EnableWhen::PlayingOnly, true),
      make("save_layout", "Save Layout",
           "Window/Save Layout", "Ctrl+Shift+L",
           EnableWhen::EditModeOnly, false),
      make("reset_layout", "Reset Layout",
           "Window/Reset Layout", "", EnableWhen::Always,
           false),
  };
}

// Registry pre-loaded with the builtins (unbound). Returns
// "" or the first registration error (should not happen).
inline std::string register_builtin_actions(
    ActionRegistry& reg) {
  for (ActionDesc& d : builtin_action_descs()) {
    const std::string err = reg.register_action(std::move(d));
    if (!err.empty()) return err;
  }
  return "";
}

}  // namespace wf::editor::actions54
