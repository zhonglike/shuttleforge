#pragma once

// Shuttleforge editor step 12 (sixty-second cut,
// 2026-12-26): UI editor panel, data layer.
// Canvas (design size, scale mode) plus a flat widget
// list forming a tree by parent id (empty parent =
// canvas root). Each widget carries anchor fractions
// (anchor_min/anchor_max per axis, 0..1, min <= max),
// a pivot (0..1) and pixel offsets (offset_min /
// offset_max), validated field by field; every
// illegal value is refused by name with the widget id
// and the offending field, never clamped silently.
// Tree edits (add / update / move / remove / remove
// subtree) are transactional: a refused edit leaves
// the document untouched. Cycles, unknown parents,
// children under leaf kinds and depth beyond
// kMaxDepth are refused by name.
//
// Adaptation, not a rewrite: anchor fields mirror
// wf::framework::UiAnchorLayout one-to-one
// (to_framework_anchor is an exact copy; pivot and
// min size are editor-side extras the framework type
// has no slot for) and resolve_widget reproduces
// wf::framework::resolve_anchor_layout arithmetic
// (that function lives in a .cpp, so this header-only
// layer cannot call it; negative resolved size is
// refused by name here instead of floored at min_w).
// Widget kinds map onto wf::ui::NodeKind and
// export_node_tree builds the runtime wf::ui::Node
// tree; Node's AnchorPoint placement cannot express
// anchor fractions, so exported nodes carry resolved
// style sizes and use_anchor=false -- the exact
// anchor path stays UiAnchorLayout. There is no
// include/weftforge/ui/ tree; the runtime UI lives in
// framework/ui_foundation.h + ui_layout_widgets.h and
// the editor ImGui adapter (editor/ui_context.h) has
// no widget-document interface to adapt to.
// Header-only; real-window panel rendering and real
// UI runtime presentation NOT_VERIFIED. Nothing here
// draws, hit-tests, or writes files.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/ui_foundation.h"
#include "weftforge/framework/ui_layout_widgets.h"

namespace wf::editor::ui62 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealUiRuntimeVerified = false;
inline constexpr std::size_t kMaxWidgets = 4096;
inline constexpr std::size_t kMaxDepth = 32;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxTextLength = 1024;
inline constexpr float kMaxCanvasSize = 16384.0f;
inline constexpr float kMaxOffsetPx = 100000.0f;
inline constexpr float kMinFontSize = 6.0f;
inline constexpr float kMaxFontSize = 256.0f;

enum class ScaleMode {
  ConstantPixel,   // offsets/sizes used as authored
  ScaleWithSize,   // scale by canvas vs reference size
  Expand,          // scale by the smaller axis ratio
};

inline const char* scale_mode_name(ScaleMode mode) {
  switch (mode) {
    case ScaleMode::ConstantPixel: return "constant-pixel";
    case ScaleMode::ScaleWithSize: return "scale-with-size";
    case ScaleMode::Expand: return "expand";
  }
  return "?";
}

// Mirrors wf::ui::NodeKind one-to-one (see
// to_node_kind); kept as an editor enum so document
// validation does not depend on runtime widget state.
enum class WidgetKind {
  Box,
  FlexRow,
  FlexColumn,
  Grid,
  Text,
  Button,
  Slider,
  Toggle,
  TextInput,
  Scroll,
  Image,
};

inline const char* widget_kind_name(WidgetKind kind) {
  switch (kind) {
    case WidgetKind::Box: return "box";
    case WidgetKind::FlexRow: return "flex-row";
    case WidgetKind::FlexColumn: return "flex-column";
    case WidgetKind::Grid: return "grid";
    case WidgetKind::Text: return "text";
    case WidgetKind::Button: return "button";
    case WidgetKind::Slider: return "slider";
    case WidgetKind::Toggle: return "toggle";
    case WidgetKind::TextInput: return "text-input";
    case WidgetKind::Scroll: return "scroll";
    case WidgetKind::Image: return "image";
  }
  return "?";
}

inline wf::ui::NodeKind to_node_kind(WidgetKind kind) {
  switch (kind) {
    case WidgetKind::Box: return wf::ui::NodeKind::Box;
    case WidgetKind::FlexRow: return wf::ui::NodeKind::FlexRow;
    case WidgetKind::FlexColumn:
      return wf::ui::NodeKind::FlexColumn;
    case WidgetKind::Grid: return wf::ui::NodeKind::Grid;
    case WidgetKind::Text: return wf::ui::NodeKind::Text;
    case WidgetKind::Button: return wf::ui::NodeKind::Button;
    case WidgetKind::Slider: return wf::ui::NodeKind::Slider;
    case WidgetKind::Toggle: return wf::ui::NodeKind::Toggle;
    case WidgetKind::TextInput:
      return wf::ui::NodeKind::TextInput;
    case WidgetKind::Scroll: return wf::ui::NodeKind::Scroll;
    case WidgetKind::Image: return wf::ui::NodeKind::Image;
  }
  return wf::ui::NodeKind::Box;
}

// Containers may hold children; the rest are leaves.
inline bool kind_is_container(WidgetKind kind) {
  return kind == WidgetKind::Box ||
         kind == WidgetKind::FlexRow ||
         kind == WidgetKind::FlexColumn ||
         kind == WidgetKind::Grid ||
         kind == WidgetKind::Scroll;
}

inline bool kind_has_text(WidgetKind kind) {
  return kind == WidgetKind::Text ||
         kind == WidgetKind::Button ||
         kind == WidgetKind::Toggle ||
         kind == WidgetKind::TextInput;
}

struct Canvas {
  std::string id = "canvas";
  float design_w = 1920.0f;
  float design_h = 1080.0f;
  ScaleMode scale_mode = ScaleMode::ScaleWithSize;
  // Reference size for ScaleWithSize / Expand.
  float reference_w = 1920.0f;
  float reference_h = 1080.0f;
  // 0 = match width, 1 = match height (ScaleWithSize).
  float match = 0.5f;
  bool operator==(const Canvas& o) const {
    return id == o.id && design_w == o.design_w &&
           design_h == o.design_h &&
           scale_mode == o.scale_mode &&
           reference_w == o.reference_w &&
           reference_h == o.reference_h && match == o.match;
  }
};

struct Widget {
  std::string id;
  // Empty = direct child of the canvas.
  std::string parent_id;
  WidgetKind kind = WidgetKind::Box;
  // Anchor fractions of the parent rect, 0..1.
  float anchor_min_x = 0.0f, anchor_min_y = 0.0f;
  float anchor_max_x = 0.0f, anchor_max_y = 0.0f;
  // Pivot inside the widget rect, 0..1 (rotation /
  // scale origin; editor-side, no framework slot).
  float pivot_x = 0.5f, pivot_y = 0.5f;
  // Pixel offsets from the anchor edges at scale 1,
  // same meaning as UiAnchorLayout offset_min/max.
  float offset_min_x = 0.0f, offset_min_y = 0.0f;
  float offset_max_x = 100.0f, offset_max_y = 40.0f;
  float min_w = 0.0f, min_h = 0.0f;
  std::string text;
  float font_size = 16.0f;
  std::string image_id;
  bool visible = true;
  bool enabled = true;
  bool operator==(const Widget& o) const {
    return id == o.id && parent_id == o.parent_id &&
           kind == o.kind &&
           anchor_min_x == o.anchor_min_x &&
           anchor_min_y == o.anchor_min_y &&
           anchor_max_x == o.anchor_max_x &&
           anchor_max_y == o.anchor_max_y &&
           pivot_x == o.pivot_x && pivot_y == o.pivot_y &&
           offset_min_x == o.offset_min_x &&
           offset_min_y == o.offset_min_y &&
           offset_max_x == o.offset_max_x &&
           offset_max_y == o.offset_max_y &&
           min_w == o.min_w && min_h == o.min_h &&
           text == o.text && font_size == o.font_size &&
           image_id == o.image_id && visible == o.visible &&
           enabled == o.enabled;
  }
};

struct UiPanel {
  Canvas canvas;
  // Sibling order is list order among equal parent_id.
  std::vector<Widget> widgets;
  const Widget* find_widget(const std::string& id) const {
    for (const Widget& widget : widgets)
      if (widget.id == id) return &widget;
    return nullptr;
  }
  std::vector<const Widget*> children_of(
      const std::string& parent_id) const {
    std::vector<const Widget*> out;
    for (const Widget& widget : widgets)
      if (widget.parent_id == parent_id) out.push_back(&widget);
    return out;
  }
  bool operator==(const UiPanel& o) const {
    return canvas == o.canvas && widgets == o.widgets;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline bool fraction_ok(float value) {
  return std::isfinite(value) && value >= 0.0f &&
         value <= 1.0f;
}
inline bool offset_ok(float value) {
  return std::isfinite(value) &&
         std::fabs(value) <= kMaxOffsetPx;
}
// Depth of a widget (canvas children = 1). Returns
// kMaxDepth + 1 when a cycle or dangling parent makes
// the walk exceed the cap; callers validate first.
inline std::size_t depth_of(const UiPanel& panel,
                            const Widget& widget) {
  std::size_t depth = 1;
  std::string parent = widget.parent_id;
  while (!parent.empty()) {
    if (depth > kMaxDepth) return depth;
    const Widget* up = panel.find_widget(parent);
    if (up == nullptr) return kMaxDepth + 1;
    parent = up->parent_id;
    ++depth;
  }
  return depth;
}
inline bool is_ancestor(const UiPanel& panel,
                        const std::string& ancestor_id,
                        const std::string& id) {
  std::string cursor = id;
  for (std::size_t guard = 0; guard <= kMaxWidgets + 1;
       ++guard) {
    if (cursor == ancestor_id) return true;
    const Widget* widget = panel.find_widget(cursor);
    if (widget == nullptr || widget->parent_id.empty())
      return false;
    cursor = widget->parent_id;
  }
  return true;  // cycle: treat as ancestor, refuse
}
inline std::size_t subtree_height(const UiPanel& panel,
                                  const std::string& id) {
  std::size_t best = 1;
  for (const Widget* child : panel.children_of(id))
    best = std::max(best, 1 + subtree_height(panel, child->id));
  return best;
}
}  // namespace detail

inline std::string validate_canvas(const Canvas& canvas) {
  if (!detail::valid_id(canvas.id))
    return "UiCanvasIdInvalid:id=" + canvas.id;
  const std::string where = "id=" + canvas.id;
  const auto size_ok = [](float v) {
    return std::isfinite(v) && v > 0.0f && v <= kMaxCanvasSize;
  };
  if (!size_ok(canvas.design_w))
    return "UiCanvasDesignWidthInvalid:" + where +
           ":design_w=" + detail::fmt(canvas.design_w);
  if (!size_ok(canvas.design_h))
    return "UiCanvasDesignHeightInvalid:" + where +
           ":design_h=" + detail::fmt(canvas.design_h);
  if (!size_ok(canvas.reference_w))
    return "UiCanvasReferenceWidthInvalid:" + where +
           ":reference_w=" + detail::fmt(canvas.reference_w);
  if (!size_ok(canvas.reference_h))
    return "UiCanvasReferenceHeightInvalid:" + where +
           ":reference_h=" + detail::fmt(canvas.reference_h);
  if (!detail::fraction_ok(canvas.match))
    return "UiCanvasMatchOutOfRange:" + where +
           ":match=" + detail::fmt(canvas.match) +
           ":range=0..1";
  return "";
}

inline std::string validate_widget(const Widget& widget) {
  if (!detail::valid_id(widget.id))
    return "UiWidgetIdInvalid:id=" + widget.id;
  const std::string where = "id=" + widget.id;
  if (!widget.parent_id.empty() &&
      !detail::valid_id(widget.parent_id))
    return "UiWidgetParentIdInvalid:" + where +
           ":parent_id=" + widget.parent_id;
  if (widget.parent_id == widget.id)
    return "UiWidgetParentSelf:" + where;
  struct FractionField {
    const char* name;
    float value;
  };
  const FractionField fractions[] = {
      {"anchor_min_x", widget.anchor_min_x},
      {"anchor_min_y", widget.anchor_min_y},
      {"anchor_max_x", widget.anchor_max_x},
      {"anchor_max_y", widget.anchor_max_y},
      {"pivot_x", widget.pivot_x},
      {"pivot_y", widget.pivot_y},
  };
  for (const FractionField& field : fractions)
    if (!detail::fraction_ok(field.value))
      return std::string("UiWidgetFractionOutOfRange:") +
             where + ":" + field.name + "=" +
             detail::fmt(field.value) + ":range=0..1";
  if (widget.anchor_min_x > widget.anchor_max_x)
    return "UiWidgetAnchorInvertedX:" + where +
           ":anchor_min_x=" +
           detail::fmt(widget.anchor_min_x) +
           ":anchor_max_x=" +
           detail::fmt(widget.anchor_max_x);
  if (widget.anchor_min_y > widget.anchor_max_y)
    return "UiWidgetAnchorInvertedY:" + where +
           ":anchor_min_y=" +
           detail::fmt(widget.anchor_min_y) +
           ":anchor_max_y=" +
           detail::fmt(widget.anchor_max_y);
  struct OffsetField {
    const char* name;
    float value;
  };
  const OffsetField offsets[] = {
      {"offset_min_x", widget.offset_min_x},
      {"offset_min_y", widget.offset_min_y},
      {"offset_max_x", widget.offset_max_x},
      {"offset_max_y", widget.offset_max_y},
  };
  for (const OffsetField& field : offsets)
    if (!detail::offset_ok(field.value))
      return std::string("UiWidgetOffsetOutOfRange:") + where +
             ":" + field.name + "=" +
             detail::fmt(field.value) + ":range=-" +
             detail::fmt(kMaxOffsetPx) + ".." +
             detail::fmt(kMaxOffsetPx);
  if (!std::isfinite(widget.min_w) || widget.min_w < 0.0f ||
      widget.min_w > kMaxOffsetPx)
    return "UiWidgetMinWidthInvalid:" + where +
           ":min_w=" + detail::fmt(widget.min_w);
  if (!std::isfinite(widget.min_h) || widget.min_h < 0.0f ||
      widget.min_h > kMaxOffsetPx)
    return "UiWidgetMinHeightInvalid:" + where +
           ":min_h=" + detail::fmt(widget.min_h);
  if (widget.text.size() > kMaxTextLength)
    return "UiWidgetTextTooLong:" + where + ":length=" +
           std::to_string(widget.text.size()) + ":max=" +
           std::to_string(kMaxTextLength);
  if (!kind_has_text(widget.kind) && !widget.text.empty())
    return "UiWidgetTextOnNonTextKind:" + where +
           ":kind=" + widget_kind_name(widget.kind);
  if (kind_has_text(widget.kind) &&
      (!std::isfinite(widget.font_size) ||
       widget.font_size < kMinFontSize ||
       widget.font_size > kMaxFontSize))
    return "UiWidgetFontSizeOutOfRange:" + where +
           ":font_size=" + detail::fmt(widget.font_size) +
           ":range=" + detail::fmt(kMinFontSize) + ".." +
           detail::fmt(kMaxFontSize);
  if (widget.kind == WidgetKind::Image &&
      !detail::valid_id(widget.image_id))
    return "UiWidgetImageIdInvalid:" + where +
           ":image_id=" + widget.image_id;
  if (widget.kind != WidgetKind::Image &&
      !widget.image_id.empty())
    return "UiWidgetImageOnNonImageKind:" + where +
           ":kind=" + widget_kind_name(widget.kind);
  return "";
}

// Whole-panel validation: canvas, caps, every widget,
// duplicate ids, parent existence / container rule,
// cycles and the depth cap.
inline std::string validate_panel(const UiPanel& panel) {
  const std::string canvas_err = validate_canvas(panel.canvas);
  if (!canvas_err.empty()) return canvas_err;
  if (panel.widgets.size() > kMaxWidgets)
    return "UiWidgetCountInvalid:count=" +
           std::to_string(panel.widgets.size()) + ":max=" +
           std::to_string(kMaxWidgets);
  for (std::size_t i = 0; i < panel.widgets.size(); ++i) {
    const Widget& widget = panel.widgets[i];
    const std::string err = validate_widget(widget);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.widgets.size(); ++j)
      if (panel.widgets[j].id == widget.id)
        return "UiWidgetIdDuplicate:id=" + widget.id;
  }
  for (const Widget& widget : panel.widgets) {
    if (!widget.parent_id.empty()) {
      const Widget* parent =
          panel.find_widget(widget.parent_id);
      if (parent == nullptr)
        return "UiWidgetParentUnknown:id=" + widget.id +
               ":parent_id=" + widget.parent_id;
      if (!kind_is_container(parent->kind))
        return "UiWidgetParentNotContainer:id=" + widget.id +
               ":parent_id=" + widget.parent_id +
               ":parent_kind=" +
               widget_kind_name(parent->kind);
    }
    if (detail::depth_of(panel, widget) > kMaxDepth)
      return "UiWidgetDepthExceeded:id=" + widget.id +
             ":max_depth=" + std::to_string(kMaxDepth) +
             ":cycle_or_too_deep=true";
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_widget(UiPanel* panel,
                              const Widget& widget) {
  UiPanel next = *panel;
  next.widgets.push_back(widget);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Update keeps id and parent; reparenting goes
// through move_widget so cycle/depth checks are named
// as moves, not silent field edits.
inline std::string update_widget(UiPanel* panel,
                                 const Widget& widget) {
  UiPanel next = *panel;
  bool found = false;
  for (Widget& entry : next.widgets)
    if (entry.id == widget.id) {
      if (entry.parent_id != widget.parent_id)
        return "UiWidgetUpdateReparent:id=" + widget.id +
               ":from=" + entry.parent_id +
               ":to=" + widget.parent_id +
               ":use=move_widget";
      entry = widget;
      found = true;
    }
  if (!found) return "UiWidgetUnknown:id=" + widget.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Move under a new parent (empty = canvas) at a
// sibling index (index == sibling count appends).
// Moving a widget under itself or a descendant is a
// named cycle refusal; the resulting subtree depth
// must stay within kMaxDepth.
inline std::string move_widget(UiPanel* panel,
                               const std::string& id,
                               const std::string& new_parent_id,
                               std::size_t sibling_index) {
  const Widget* widget = panel->find_widget(id);
  if (widget == nullptr) return "UiWidgetUnknown:id=" + id;
  if (!new_parent_id.empty()) {
    const Widget* parent = panel->find_widget(new_parent_id);
    if (parent == nullptr)
      return "UiWidgetParentUnknown:id=" + id +
             ":parent_id=" + new_parent_id;
    if (!kind_is_container(parent->kind))
      return "UiWidgetParentNotContainer:id=" + id +
             ":parent_id=" + new_parent_id +
             ":parent_kind=" + widget_kind_name(parent->kind);
    if (detail::is_ancestor(*panel, id, new_parent_id))
      return "UiWidgetMoveCycle:id=" + id +
             ":new_parent_id=" + new_parent_id;
  }
  std::size_t siblings = 0;
  for (const Widget& entry : panel->widgets)
    if (entry.parent_id == new_parent_id && entry.id != id)
      ++siblings;
  if (sibling_index > siblings)
    return "UiWidgetMoveIndexOutOfRange:id=" + id +
           ":sibling_index=" +
           std::to_string(sibling_index) + ":siblings=" +
           std::to_string(siblings);
  UiPanel next = *panel;
  Widget moved;
  std::vector<Widget> kept;
  for (const Widget& entry : next.widgets)
    if (entry.id == id)
      moved = entry;
    else
      kept.push_back(entry);
  moved.parent_id = new_parent_id;
  // Insert so exactly sibling_index siblings of the new
  // parent precede it in list order.
  std::vector<Widget> reordered;
  std::size_t seen = 0;
  bool inserted = false;
  for (const Widget& entry : kept) {
    if (!inserted && entry.parent_id == new_parent_id &&
        seen == sibling_index) {
      reordered.push_back(moved);
      inserted = true;
    }
    if (entry.parent_id == new_parent_id) ++seen;
    reordered.push_back(entry);
  }
  if (!inserted) reordered.push_back(moved);
  next.widgets = reordered;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Removing a widget with children is refused by name;
// remove_subtree is the explicit cascade.
inline std::string remove_widget(UiPanel* panel,
                                 const std::string& id) {
  if (panel->find_widget(id) == nullptr)
    return "UiWidgetUnknown:id=" + id;
  const std::size_t children = panel->children_of(id).size();
  if (children > 0)
    return "UiWidgetHasChildren:id=" + id +
           ":children=" + std::to_string(children) +
           ":use=remove_subtree";
  UiPanel next = *panel;
  std::vector<Widget> kept;
  for (const Widget& entry : next.widgets)
    if (entry.id != id) kept.push_back(entry);
  next.widgets = kept;
  *panel = next;
  return "";
}
inline std::string remove_subtree(UiPanel* panel,
                                  const std::string& id,
                                  std::size_t* removed_count) {
  if (panel->find_widget(id) == nullptr)
    return "UiWidgetUnknown:id=" + id;
  UiPanel next = *panel;
  std::vector<Widget> kept;
  std::size_t removed = 0;
  for (const Widget& entry : next.widgets)
    if (entry.id == id ||
        detail::is_ancestor(next, id, entry.id))
      ++removed;
    else
      kept.push_back(entry);
  next.widgets = kept;
  *panel = next;
  if (removed_count != nullptr) *removed_count = removed;
  return "";
}
inline std::string set_canvas(UiPanel* panel,
                              const Canvas& canvas) {
  UiPanel next = *panel;
  next.canvas = canvas;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

// Exact copy into the framework runtime type. Pivot
// has no framework slot and stays editor-side.
inline wf::framework::UiAnchorLayout to_framework_anchor(
    const Widget& widget) {
  wf::framework::UiAnchorLayout layout;
  layout.anchor_min_x = widget.anchor_min_x;
  layout.anchor_min_y = widget.anchor_min_y;
  layout.anchor_max_x = widget.anchor_max_x;
  layout.anchor_max_y = widget.anchor_max_y;
  layout.offset_min_x = widget.offset_min_x;
  layout.offset_min_y = widget.offset_min_y;
  layout.offset_max_x = widget.offset_max_x;
  layout.offset_max_y = widget.offset_max_y;
  layout.min_w = widget.min_w;
  layout.min_h = widget.min_h;
  return layout;
}

struct ResolveResult {
  std::string error;
  wf::framework::UiRect rect{};
  bool ok() const { return error.empty(); }
};

// Same arithmetic as resolve_anchor_layout, except a
// negative raw size is refused by name instead of
// being floored at min_w/min_h silently; min size
// still floors a non-negative raw size.
inline ResolveResult resolve_widget(
    const Widget& widget, wf::framework::UiRect parent,
    float ui_scale) {
  ResolveResult result;
  const std::string err = validate_widget(widget);
  if (!err.empty()) {
    result.error = err;
    return result;
  }
  if (!std::isfinite(ui_scale) || ui_scale <= 0.0f) {
    result.error = "UiResolveScaleInvalid:id=" + widget.id +
                   ":ui_scale=" + detail::fmt(ui_scale);
    return result;
  }
  if (!std::isfinite(parent.x) || !std::isfinite(parent.y) ||
      !std::isfinite(parent.w) || !std::isfinite(parent.h) ||
      parent.w < 0.0f || parent.h < 0.0f) {
    result.error = "UiResolveParentRectInvalid:id=" + widget.id;
    return result;
  }
  const float x0 = parent.x + widget.anchor_min_x * parent.w +
                   widget.offset_min_x * ui_scale;
  const float y0 = parent.y + widget.anchor_min_y * parent.h +
                   widget.offset_min_y * ui_scale;
  const float x1 = parent.x + widget.anchor_max_x * parent.w +
                   widget.offset_max_x * ui_scale;
  const float y1 = parent.y + widget.anchor_max_y * parent.h +
                   widget.offset_max_y * ui_scale;
  if (x1 < x0 || y1 < y0) {
    result.error = "UiResolvedSizeNegative:id=" + widget.id +
                   ":w=" + detail::fmt(x1 - x0) +
                   ":h=" + detail::fmt(y1 - y0);
    return result;
  }
  result.rect.x = x0;
  result.rect.y = y0;
  result.rect.w = std::max(x1 - x0, widget.min_w * ui_scale);
  result.rect.h = std::max(y1 - y0, widget.min_h * ui_scale);
  return result;
}

// Canvas scale factor for a real viewport size.
inline float canvas_scale(const Canvas& canvas, float view_w,
                          float view_h) {
  if (canvas.scale_mode == ScaleMode::ConstantPixel)
    return 1.0f;
  const float ratio_w = view_w / canvas.reference_w;
  const float ratio_h = view_h / canvas.reference_h;
  if (canvas.scale_mode == ScaleMode::Expand)
    return std::min(ratio_w, ratio_h);
  // ScaleWithSize: geometric blend by match, as in
  // common canvas scalers; deterministic.
  return std::pow(ratio_w, 1.0f - canvas.match) *
         std::pow(ratio_h, canvas.match);
}

struct ResolveAllResult {
  std::string error;
  // Pre-order (parent before children, sibling order
  // preserved): id -> resolved rect in canvas space.
  std::vector<std::pair<std::string, wf::framework::UiRect>>
      rects;
  float ui_scale = 1.0f;
  bool ok() const { return error.empty(); }
  const wf::framework::UiRect* find(
      const std::string& id) const {
    for (const auto& entry : rects)
      if (entry.first == id) return &entry.second;
    return nullptr;
  }
};

namespace detail {
inline std::string resolve_children(
    const UiPanel& panel, const std::string& parent_id,
    wf::framework::UiRect parent_rect, float ui_scale,
    ResolveAllResult* out) {
  for (const Widget* child : panel.children_of(parent_id)) {
    const ResolveResult resolved =
        resolve_widget(*child, parent_rect, ui_scale);
    if (!resolved.ok()) return resolved.error;
    out->rects.push_back({child->id, resolved.rect});
    const std::string err = resolve_children(
        panel, child->id, resolved.rect, ui_scale, out);
    if (!err.empty()) return err;
  }
  return "";
}
}  // namespace detail

inline ResolveAllResult resolve_all(const UiPanel& panel,
                                    float view_w, float view_h) {
  ResolveAllResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  if (!std::isfinite(view_w) || !std::isfinite(view_h) ||
      view_w <= 0.0f || view_h <= 0.0f ||
      view_w > kMaxCanvasSize || view_h > kMaxCanvasSize) {
    result.error = "UiResolveViewportInvalid:view_w=" +
                   detail::fmt(view_w) +
                   ":view_h=" + detail::fmt(view_h);
    return result;
  }
  result.ui_scale = canvas_scale(panel.canvas, view_w, view_h);
  const wf::framework::UiRect canvas_rect{0.0f, 0.0f, view_w,
                                          view_h};
  result.error = detail::resolve_children(
      panel, "", canvas_rect, result.ui_scale, &result);
  if (!result.error.empty()) result.rects.clear();
  return result;
}

// Pivot point of a resolved rect (rotation origin).
inline std::pair<float, float> pivot_point(
    const Widget& widget, wf::framework::UiRect rect) {
  return {rect.x + widget.pivot_x * rect.w,
          rect.y + widget.pivot_y * rect.h};
}

struct NodeExportResult {
  std::string error;
  wf::ui::Node root;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline wf::ui::Node build_node(
    const UiPanel& panel, const Widget& widget,
    const ResolveAllResult& resolved) {
  wf::ui::Node node;
  node.id = widget.id;
  node.kind = to_node_kind(widget.kind);
  node.text = widget.text;
  node.font_size = widget.font_size;
  node.image_id = widget.image_id;
  node.a11y_label = widget.text.empty() ? widget.id : widget.text;
  // Anchor fractions are not representable in Node's
  // AnchorPoint placement; carry the resolved size.
  node.use_anchor = false;
  const wf::framework::UiRect* rect = resolved.find(widget.id);
  if (rect != nullptr) {
    node.style.width = rect->w;
    node.style.height = rect->h;
  }
  node.button.enabled = widget.enabled;
  node.slider.enabled = widget.enabled;
  node.toggle.enabled = widget.enabled;
  node.input.enabled = widget.enabled;
  for (const Widget* child : panel.children_of(widget.id))
    node.children.push_back(build_node(panel, *child, resolved));
  return node;
}
}  // namespace detail

// Runtime tree under a synthetic canvas root node.
inline NodeExportResult export_node_tree(const UiPanel& panel,
                                         float view_w,
                                         float view_h) {
  NodeExportResult result;
  const ResolveAllResult resolved =
      resolve_all(panel, view_w, view_h);
  if (!resolved.ok()) {
    result.error = resolved.error;
    return result;
  }
  result.root.id = panel.canvas.id;
  result.root.kind = wf::ui::NodeKind::Box;
  result.root.style.width = view_w;
  result.root.style.height = view_h;
  for (const Widget* child : panel.children_of(""))
    result.root.children.push_back(
        detail::build_node(panel, *child, resolved));
  return result;
}

inline std::size_t max_depth(const UiPanel& panel) {
  std::size_t best = 0;
  for (const Widget& widget : panel.widgets)
    best = std::max(best, detail::depth_of(panel, widget));
  return best;
}

inline std::string describe_panel(const UiPanel& panel) {
  return "UiPanel canvas=" + panel.canvas.id +
         " design=" + detail::fmt(panel.canvas.design_w) +
         "x" + detail::fmt(panel.canvas.design_h) +
         " scale_mode=" +
         scale_mode_name(panel.canvas.scale_mode) +
         " widgets=" + std::to_string(panel.widgets.size()) +
         " roots=" +
         std::to_string(panel.children_of("").size()) +
         " max_depth=" + std::to_string(max_depth(panel)) +
         " real_window=NOT_VERIFIED"
         " real_ui_runtime=NOT_VERIFIED";
}

}  // namespace wf::editor::ui62
