// WF-M7-009 UI foundation slice implementation. See header.

#include "weftforge/framework/ui_foundation.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {
namespace {
float linearize(float c) {
  c = std::clamp(c, 0.0f, 1.0f);
  return c <= 0.03928f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}
bool color_in_range(UiColor c) {
  return c.r >= 0 && c.r <= 1 && c.g >= 0 && c.g <= 1 && c.b >= 0 && c.b <= 1 &&
         c.a >= 0 && c.a <= 1;
}
}  // namespace

float ui_relative_luminance(UiColor color) {
  return 0.2126f * linearize(color.r) + 0.7152f * linearize(color.g) +
         0.0722f * linearize(color.b);
}

float ui_contrast_ratio(UiColor fg, UiColor bg) {
  const float lf = ui_relative_luminance(fg);
  const float lb = ui_relative_luminance(bg);
  const float hi = std::max(lf, lb), lo = std::min(lf, lb);
  return (hi + 0.05f) / (lo + 0.05f);
}

const char* to_string(UiMaterialKind kind) {
  switch (kind) {
    case UiMaterialKind::Glass: return "glass";
    case UiMaterialKind::Metal: return "metal";
    case UiMaterialKind::Paper: return "paper";
    case UiMaterialKind::Flat: return "flat";
  }
  return "unknown";
}

Status validate_ui_material(const UiMaterial& m, std::string* warning) {
  if (warning) warning->clear();
  if (!color_in_range(m.tint) || !color_in_range(m.border_color))
    return make_error(ErrorCode::InvalidArgument, "ui material color out of range");
  if (m.opacity < 0 || m.opacity > 1)
    return make_error(ErrorCode::InvalidArgument, "ui material opacity out of 0..1");
  if (m.blur_radius_px < 0 || m.corner_radius_px < 0 || m.border_width_px < 0)
    return make_error(ErrorCode::InvalidArgument, "ui material pixel parameter negative");
  if (m.roughness < 0 || m.roughness > 1)
    return make_error(ErrorCode::InvalidArgument, "ui material roughness out of 0..1");
  if (m.kind != UiMaterialKind::Glass && m.blur_radius_px > 0)
    return make_error(ErrorCode::InvalidArgument,
                      "backdrop blur is a glass-only parameter");
  if (warning && m.kind == UiMaterialKind::Glass && m.opacity >= 1.0f &&
      m.blur_radius_px == 0)
    *warning = "glass material fully opaque without blur (indistinguishable from flat)";
  return Status();
}

AccessibilitySettings clamp_accessibility(AccessibilitySettings s) {
  s.ui_scale = std::clamp(s.ui_scale, 0.75f, 2.0f);
  if (s.high_contrast) s.min_text_contrast = std::max(s.min_text_contrast, 7.0f);
  s.min_text_contrast = std::clamp(s.min_text_contrast, 1.0f, 21.0f);
  return s;
}

Result<UiColor> enforce_text_contrast(UiColor fg, UiColor bg, float floor_ratio) {
  if (floor_ratio < 1.0f || floor_ratio > 21.0f)
    return make_error(ErrorCode::InvalidArgument, "contrast floor out of 1..21");
  if (ui_contrast_ratio(fg, bg) >= floor_ratio) return fg;
  // Try both poles; pick the reachable one closer to fg.
  const UiColor black{0, 0, 0, fg.a}, white{1, 1, 1, fg.a};
  const bool black_ok = ui_contrast_ratio(black, bg) >= floor_ratio;
  const bool white_ok = ui_contrast_ratio(white, bg) >= floor_ratio;
  if (!black_ok && !white_ok)
    return make_error(ErrorCode::Unavailable,
                      "contrast floor unreachable against this background "
                      "(change background too)");
  // Binary-search blend fg->pole for the smallest change
  // that meets the floor (monotonic along the blend when
  // moving away from bg luminance; pole choice ensures it).
  const bool to_black = black_ok && (!white_ok ||
      ui_relative_luminance(fg) <= ui_relative_luminance(bg));
  const UiColor pole = to_black ? black : white;
  float lo = 0.0f, hi = 1.0f;
  for (int i = 0; i < 40; ++i) {
    const float t = (lo + hi) * 0.5f;
    UiColor blended{fg.r + (pole.r - fg.r) * t, fg.g + (pole.g - fg.g) * t,
                    fg.b + (pole.b - fg.b) * t, fg.a};
    if (ui_contrast_ratio(blended, bg) >= floor_ratio) hi = t; else lo = t;
  }
  return UiColor{fg.r + (pole.r - fg.r) * hi, fg.g + (pole.g - fg.g) * hi,
                 fg.b + (pole.b - fg.b) * hi, fg.a};
}

Result<UiRect> resolve_anchor_layout(UiRect parent, const UiAnchorLayout& l,
                                     float ui_scale) {
  if (ui_scale <= 0)
    return make_error(ErrorCode::InvalidArgument, "ui_scale must be positive");
  if (l.anchor_min_x < 0 || l.anchor_min_x > 1 || l.anchor_max_x < l.anchor_min_x ||
      l.anchor_max_x > 1 || l.anchor_min_y < 0 || l.anchor_min_y > 1 ||
      l.anchor_max_y < l.anchor_min_y || l.anchor_max_y > 1)
    return make_error(ErrorCode::InvalidArgument, "anchor fractions invalid");
  UiRect out;
  out.x = parent.x + l.anchor_min_x * parent.w + l.offset_min_x * ui_scale;
  out.y = parent.y + l.anchor_min_y * parent.h + l.offset_min_y * ui_scale;
  const float x2 = parent.x + l.anchor_max_x * parent.w + l.offset_max_x * ui_scale;
  const float y2 = parent.y + l.anchor_max_y * parent.h + l.offset_max_y * ui_scale;
  out.w = std::max(x2 - out.x, l.min_w * ui_scale);
  out.h = std::max(y2 - out.y, l.min_h * ui_scale);
  return out;
}

Status UiFocusNavigator::add_item(Item item) {
  if (item.id.empty())
    return make_error(ErrorCode::InvalidArgument, "focus item id empty");
  for (const auto& existing : items_)
    if (existing.id == item.id)
      return make_error(ErrorCode::AlreadyExists, "duplicate focus item: " + item.id);
  const bool first_enabled = focused_.empty() && item.enabled;
  items_.push_back(std::move(item));
  if (first_enabled) focused_ = items_.back().id;
  return Status();
}

Status UiFocusNavigator::set_enabled(const std::string& id, bool enabled) {
  for (auto& item : items_) {
    if (item.id == id) {
      item.enabled = enabled;
      if (!enabled && focused_ == id) {
        focused_.clear();
        for (const auto& other : items_)
          if (other.enabled) { focused_ = other.id; break; }
      }
      return Status();
    }
  }
  return make_error(ErrorCode::NotFound, "unknown focus item: " + id);
}

Status UiFocusNavigator::set_focus(const std::string& id) {
  for (const auto& item : items_) {
    if (item.id == id) {
      if (!item.enabled)
        return make_error(ErrorCode::Unavailable, "focus item disabled: " + id);
      focused_ = id;
      return Status();
    }
  }
  return make_error(ErrorCode::NotFound, "unknown focus item: " + id);
}

std::string UiFocusNavigator::move(UiNavDirection direction) {
  if (items_.empty()) return "";
  std::size_t current = items_.size();
  for (std::size_t i = 0; i < items_.size(); ++i)
    if (items_[i].id == focused_) current = i;
  if (direction == UiNavDirection::Next || direction == UiNavDirection::Previous) {
    const int step = direction == UiNavDirection::Next ? 1 : -1;
    for (std::size_t k = 1; k <= items_.size(); ++k) {
      const std::size_t idx =
          (current + items_.size() + step * static_cast<int>(k)) % items_.size();
      if (items_[idx].enabled) {
        focused_ = items_[idx].id;
        return focused_;
      }
    }
    return "";
  }
  if (current >= items_.size()) return "";
  const UiRect from = items_[current].rect;
  float best_score = 0;
  std::size_t best = items_.size();
  for (std::size_t i = 0; i < items_.size(); ++i) {
    if (i == current || !items_[i].enabled) continue;
    const float dx = items_[i].rect.center_x() - from.center_x();
    const float dy = items_[i].rect.center_y() - from.center_y();
    float primary = 0, cross = 0;
    switch (direction) {
      case UiNavDirection::Right: primary = dx; cross = std::fabs(dy); break;
      case UiNavDirection::Left: primary = -dx; cross = std::fabs(dy); break;
      case UiNavDirection::Down: primary = dy; cross = std::fabs(dx); break;
      case UiNavDirection::Up: primary = -dy; cross = std::fabs(dx); break;
      default: break;
    }
    if (primary <= 0) continue;
    const float score = primary + cross * 2.0f;  // prefer aligned candidates
    if (best >= items_.size() || score < best_score) {
      best = i;
      best_score = score;
    }
  }
  if (best >= items_.size()) return "";  // no candidate: focus unchanged
  focused_ = items_[best].id;
  return focused_;
}

void UiCostMeter::record_frame(double ui_ms, double budget_ms) {
  ++frames;
  total_ms += ui_ms;
  max_ms = std::max(max_ms, ui_ms);
  if (budget_ms > 0 && ui_ms > budget_ms) {
    ++over_limit_frames;
    last_over_limit_name = "ui_frame_ms>budget";
  }
}

}  // namespace wf::framework
