#pragma once

// Shuttleforge editor step 8 (fifty-eighth cut,
// 2026-12-26): multi-viewport layout, data layer. Owns
// viewport slots in normalised [0,1]x[0,1] editor space:
// layout builders for single / split / quad arrangements
// with split-ratio validation, slot rect validation
// (inside bounds, minimum size, no overlap), exactly one
// focused viewport, and camera binding uniqueness (one
// camera feeds at most one slot). Header-only;
// real-window rendering, splitter dragging with a mouse
// and real GPU viewports NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::viewport58 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealMouseVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr std::size_t kMaxViewports = 8;
inline constexpr double kMinSlotFraction = 0.1;
inline constexpr double kMinSplitRatio = 0.1;
inline constexpr double kMaxSplitRatio = 0.9;
inline constexpr double kRatioEpsilon = 1e-9;

enum class LayoutKind {
  Single,         // 1 slot
  SplitVertical,  // 2 slots side by side
  SplitHorizontal,// 2 slots stacked
  TripleLeft,     // 1 tall left + 2 stacked right
  Quad,           // 2x2 grid
};

inline const char* layout_kind_name(LayoutKind k) {
  switch (k) {
    case LayoutKind::Single: return "single";
    case LayoutKind::SplitVertical: return "split_vertical";
    case LayoutKind::SplitHorizontal:
      return "split_horizontal";
    case LayoutKind::TripleLeft: return "triple_left";
    case LayoutKind::Quad: return "quad";
  }
  return "?";
}

inline std::size_t layout_slot_count(LayoutKind k) {
  switch (k) {
    case LayoutKind::Single: return 1;
    case LayoutKind::SplitVertical: return 2;
    case LayoutKind::SplitHorizontal: return 2;
    case LayoutKind::TripleLeft: return 3;
    case LayoutKind::Quad: return 4;
  }
  return 0;
}

enum class ViewMode {
  Perspective,
  Top,
  Front,
  Side,
};

inline const char* view_mode_name(ViewMode m) {
  switch (m) {
    case ViewMode::Perspective: return "perspective";
    case ViewMode::Top: return "top";
    case ViewMode::Front: return "front";
    case ViewMode::Side: return "side";
  }
  return "?";
}

// Normalised rect: x/y is the top-left corner, w/h the
// size, all fractions of the editor viewport area.
struct SlotRect {
  double x = 0.0;
  double y = 0.0;
  double w = 1.0;
  double h = 1.0;
  bool operator==(const SlotRect& o) const {
    return x == o.x && y == o.y && w == o.w && h == o.h;
  }
};

struct ViewportSlot {
  std::string id;
  SlotRect rect;
  ViewMode mode = ViewMode::Perspective;
  std::string camera_id;  // empty = unbound
};

namespace detail {
inline bool finite_rect(const SlotRect& r) {
  return std::isfinite(r.x) && std::isfinite(r.y) &&
         std::isfinite(r.w) && std::isfinite(r.h);
}
inline double overlap_area(const SlotRect& a,
                           const SlotRect& b) {
  const double ox =
      std::min(a.x + a.w, b.x + b.w) - std::max(a.x, b.x);
  const double oy =
      std::min(a.y + a.h, b.y + b.h) - std::max(a.y, b.y);
  if (ox <= 0.0 || oy <= 0.0) return 0.0;
  return ox * oy;
}
}  // namespace detail

// One slot rect on its own: finite, inside [0,1]^2, at
// least kMinSlotFraction on each axis.
inline std::string validate_rect(const std::string& id,
                                 const SlotRect& r) {
  if (!detail::finite_rect(r))
    return "ViewportRectNotFinite:id=" + id;
  if (r.x < 0.0 || r.y < 0.0 || r.x + r.w > 1.0 + kRatioEpsilon ||
      r.y + r.h > 1.0 + kRatioEpsilon)
    return "ViewportRectOutOfBounds:id=" + id;
  if (r.w < kMinSlotFraction || r.h < kMinSlotFraction)
    return "ViewportRectTooSmall:id=" + id +
           ":w=" + std::to_string(r.w) +
           ":h=" + std::to_string(r.h);
  return "";
}

// Split ratios for one axis: every share inside
// [kMinSplitRatio, kMaxSplitRatio] and the shares sum to
// 1 (within epsilon). A single share must be exactly 1.
inline std::string validate_split_ratios(
    const std::vector<double>& ratios) {
  if (ratios.empty() || ratios.size() > kMaxViewports)
    return "ViewportSplitRatioCountInvalid:count=" +
           std::to_string(ratios.size());
  double sum = 0.0;
  for (double r : ratios) {
    if (!std::isfinite(r))
      return "ViewportSplitRatioNotFinite";
    if (ratios.size() > 1 &&
        (r < kMinSplitRatio || r > kMaxSplitRatio))
      return "ViewportSplitRatioOutOfRange:ratio=" +
             std::to_string(r);
    sum += r;
  }
  if (std::fabs(sum - 1.0) > 1e-6)
    return "ViewportSplitRatioSumInvalid:sum=" +
           std::to_string(sum);
  return "";
}

class MultiViewportLayout {
 public:
  // Build a stock layout. `ratio` is the first share on
  // the primary split axis (left column / top row); Quad
  // uses it for both axes, TripleLeft also for the right
  // column's horizontal split. Slot ids are "vp0".."vpN",
  // focus starts on vp0, cameras unbound. Refusals leave
  // the previous layout untouched.
  std::string build(LayoutKind kind, double ratio = 0.5) {
    std::vector<ViewportSlot> slots;
    auto add = [&slots](double x, double y, double w,
                        double h) {
      ViewportSlot s;
      s.id = "vp" + std::to_string(slots.size());
      s.rect = SlotRect{x, y, w, h};
      slots.push_back(std::move(s));
    };
    if (kind != LayoutKind::Single) {
      const std::string err =
          validate_split_ratios({ratio, 1.0 - ratio});
      if (!err.empty()) return err;
    } else if (!std::isfinite(ratio)) {
      return "ViewportSplitRatioNotFinite";
    }
    const double r = ratio;
    const double rest = 1.0 - ratio;
    switch (kind) {
      case LayoutKind::Single:
        add(0.0, 0.0, 1.0, 1.0);
        break;
      case LayoutKind::SplitVertical:
        add(0.0, 0.0, r, 1.0);
        add(r, 0.0, rest, 1.0);
        break;
      case LayoutKind::SplitHorizontal:
        add(0.0, 0.0, 1.0, r);
        add(0.0, r, 1.0, rest);
        break;
      case LayoutKind::TripleLeft:
        add(0.0, 0.0, r, 1.0);
        add(r, 0.0, rest, r);
        add(r, r, rest, rest);
        break;
      case LayoutKind::Quad:
        add(0.0, 0.0, r, r);
        add(r, 0.0, rest, r);
        add(0.0, r, r, rest);
        add(r, r, rest, rest);
        break;
    }
    return install(kind, std::move(slots));
  }

  // Install a custom slot set (kind is recorded as given;
  // pass LayoutKind::Single for fully custom sets). All
  // slot invariants are checked before anything changes:
  // 1..kMaxViewports slots, unique non-empty ids, valid
  // rects, pairwise non-overlap, unique camera bindings.
  std::string install(LayoutKind kind,
                      std::vector<ViewportSlot> slots) {
    if (slots.empty() || slots.size() > kMaxViewports)
      return "ViewportSlotCountInvalid:count=" +
             std::to_string(slots.size());
    for (std::size_t i = 0; i < slots.size(); ++i) {
      const ViewportSlot& s = slots[i];
      if (s.id.empty()) return "ViewportSlotIdEmpty";
      const std::string err = validate_rect(s.id, s.rect);
      if (!err.empty()) return err;
      for (std::size_t j = i + 1; j < slots.size(); ++j) {
        const ViewportSlot& o = slots[j];
        if (o.id == s.id)
          return "ViewportSlotIdDuplicate:id=" + s.id;
        if (detail::overlap_area(s.rect, o.rect) >
            kRatioEpsilon)
          return "ViewportSlotOverlap:a=" + s.id +
                 ":b=" + o.id;
        if (!s.camera_id.empty() &&
            s.camera_id == o.camera_id)
          return "ViewportCameraDuplicate:camera=" +
                 s.camera_id + ":a=" + s.id + ":b=" + o.id;
      }
    }
    kind_ = kind;
    slots_ = std::move(slots);
    focused_id_ = slots_.front().id;
    ++revision_;
    return "";
  }

  LayoutKind kind() const { return kind_; }
  std::size_t slot_count() const { return slots_.size(); }
  std::uint64_t revision() const { return revision_; }
  const std::vector<ViewportSlot>& slots() const {
    return slots_;
  }
  const ViewportSlot* find(const std::string& id) const {
    for (const ViewportSlot& s : slots_)
      if (s.id == id) return &s;
    return nullptr;
  }
  // Exactly one slot is focused whenever slots exist;
  // empty only before the first build/install.
  const std::string& focused_id() const { return focused_id_; }

  std::string set_focus(const std::string& id) {
    if (find(id) == nullptr)
      return "ViewportSlotUnknown:id=" + id;
    focused_id_ = id;
    ++revision_;
    return "";
  }
  // Cycle focus in slot order (wraps). Returns the new
  // focused id, or "" when there are no slots.
  std::string focus_next() {
    if (slots_.empty()) return "";
    for (std::size_t i = 0; i < slots_.size(); ++i)
      if (slots_[i].id == focused_id_) {
        focused_id_ = slots_[(i + 1) % slots_.size()].id;
        ++revision_;
        return focused_id_;
      }
    focused_id_ = slots_.front().id;
    ++revision_;
    return focused_id_;
  }

  // Bind a camera to a slot. A camera feeds at most one
  // slot: binding it elsewhere is refused by name until
  // it is unbound. Binding the same camera to the slot
  // that already holds it is a no-op success. An empty
  // camera id unbinds.
  std::string bind_camera(const std::string& slot_id,
                          const std::string& camera_id) {
    ViewportSlot* slot = find_mut(slot_id);
    if (slot == nullptr)
      return "ViewportSlotUnknown:id=" + slot_id;
    if (!camera_id.empty()) {
      for (const ViewportSlot& s : slots_)
        if (s.id != slot_id && s.camera_id == camera_id)
          return "ViewportCameraAlreadyBound:camera=" +
                 camera_id + ":slot=" + s.id;
    }
    if (slot->camera_id != camera_id) {
      slot->camera_id = camera_id;
      ++revision_;
    }
    return "";
  }
  std::string unbind_camera(const std::string& slot_id) {
    return bind_camera(slot_id, "");
  }
  // Slot feeding from `camera_id`, or "" when unbound /
  // unknown. Empty camera_id never matches.
  std::string slot_for_camera(
      const std::string& camera_id) const {
    if (camera_id.empty()) return "";
    for (const ViewportSlot& s : slots_)
      if (s.camera_id == camera_id) return s.id;
    return "";
  }

  std::string set_view_mode(const std::string& slot_id,
                            ViewMode mode) {
    ViewportSlot* slot = find_mut(slot_id);
    if (slot == nullptr)
      return "ViewportSlotUnknown:id=" + slot_id;
    slot->mode = mode;
    ++revision_;
    return "";
  }

  // Move one slot's rect; the result must stay valid and
  // non-overlapping with every other slot.
  std::string set_rect(const std::string& slot_id,
                       const SlotRect& rect) {
    ViewportSlot* slot = find_mut(slot_id);
    if (slot == nullptr)
      return "ViewportSlotUnknown:id=" + slot_id;
    const std::string err = validate_rect(slot_id, rect);
    if (!err.empty()) return err;
    for (const ViewportSlot& s : slots_)
      if (s.id != slot_id &&
          detail::overlap_area(rect, s.rect) > kRatioEpsilon)
        return "ViewportSlotOverlap:a=" + slot_id +
               ":b=" + s.id;
    slot->rect = rect;
    ++revision_;
    return "";
  }

  // Remove a slot. The last slot cannot be removed (the
  // editor always shows something); removing the focused
  // slot moves focus to the first remaining slot.
  std::string remove_slot(const std::string& slot_id) {
    if (find(slot_id) == nullptr)
      return "ViewportSlotUnknown:id=" + slot_id;
    if (slots_.size() <= 1)
      return "ViewportLastSlotRemovalRefused:id=" + slot_id;
    slots_.erase(
        std::remove_if(slots_.begin(), slots_.end(),
                       [&slot_id](const ViewportSlot& s) {
                         return s.id == slot_id;
                       }),
        slots_.end());
    if (focused_id_ == slot_id)
      focused_id_ = slots_.front().id;
    ++revision_;
    return "";
  }

  // Fraction of the editor area covered by slots; stock
  // layouts cover exactly 1.
  double covered_fraction() const {
    double sum = 0.0;
    for (const ViewportSlot& s : slots_)
      sum += s.rect.w * s.rect.h;
    return sum;
  }

 private:
  ViewportSlot* find_mut(const std::string& id) {
    for (ViewportSlot& s : slots_)
      if (s.id == id) return &s;
    return nullptr;
  }

  LayoutKind kind_ = LayoutKind::Single;
  std::vector<ViewportSlot> slots_;
  std::string focused_id_;
  std::uint64_t revision_ = 0;
};

inline std::string describe_layout(
    const MultiViewportLayout& l) {
  return std::string("MultiViewportLayout kind=") +
         layout_kind_name(l.kind()) +
         " slots=" + std::to_string(l.slot_count()) +
         " focused=" + l.focused_id() +
         " revision=" + std::to_string(l.revision()) +
         " real_window=NOT_VERIFIED real_mouse=NOT_VERIFIED"
         " real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::viewport58
