#pragma once

// WEFTFORGE framework: M7 UI foundation slice (WF-M7-009
// runtime core; text layout WF-M7-003 and the visual editor
// WF-M7-010 build on this).
//
// Calibers adjudicated WF-M7-BATCH1-REVIEW-001:
//  Q3 UI has its own small material system (glass / metal /
//     paper dedicated shading parameters), sharing only
//     color management and compositing caliber with the
//     world renderer. This header is that material model:
//     parameters + validation, renderer-agnostic.
//  Q4 accessibility in M7: focus visible, UI scaling,
//     contrast, full keyboard/mouse/gamepad navigation.
//     Screen-reader interface is reserved/registered only —
//     NOT supported in M7 and never claimed.
//  Q5 UI cost is metered separately with named over-limit
//     accounting (mechanism here; numeric budget pending
//     benchmark adjudication).
// UI quality never degrades with L0-L4 world tiers: layout
// and material parameters here take no quality-tier input.
//
// Win32 visible-window dependent acceptance (real window
// input/DPI/swapchain) is NOT VERIFIED until M6 stage 6
// closes; everything here is headless-verifiable logic.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct UiColor {
  float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;  // linear-space, 0..1
};

// WCAG relative luminance + contrast ratio (1..21).
float ui_relative_luminance(UiColor color);
float ui_contrast_ratio(UiColor fg, UiColor bg);

enum class UiMaterialKind : std::uint32_t {
  Glass = 0,  // translucent, backdrop blur, fresnel edge
  Metal = 1,  // anisotropic-ish sheen, low roughness band
  Paper = 2,  // matte, slight grain, soft shadow
  Flat = 3,   // unlit solid (accessibility fallback surface)
};
const char* to_string(UiMaterialKind kind);

struct UiMaterial {
  UiMaterialKind kind = UiMaterialKind::Flat;
  UiColor tint{1, 1, 1, 1};
  float opacity = 1.0f;       // 0..1 (glass typically < 1)
  float blur_radius_px = 0;   // glass backdrop blur, >= 0
  float roughness = 0.5f;     // metal/paper shading, 0..1
  float corner_radius_px = 0; // >= 0
  float border_width_px = 0;  // >= 0
  UiColor border_color{0, 0, 0, 1};
};

// Named rejection on out-of-range parameters; glass with
// opacity 1 and blur 0 is legal but reported via warning
// string (empty = no warning).
Status validate_ui_material(const UiMaterial& material, std::string* warning);

struct AccessibilitySettings {
  float ui_scale = 1.0f;        // clamped 0.75..2.0 on apply
  bool high_contrast = false;   // enforce >= 7:1 text contrast
  bool focus_visible = true;    // Q4: focus indicator always drawn
  float min_text_contrast = 4.5f;  // WCAG AA normal text
};

AccessibilitySettings clamp_accessibility(AccessibilitySettings settings);

// Returns a foreground color meeting the contrast floor
// against bg (adjusted toward black/white as needed), or a
// named failure if even black/white cannot reach the floor
// (only possible for floors above ~4.58 against mid-gray;
// high-contrast 7:1 then requires changing bg too).
Result<UiColor> enforce_text_contrast(UiColor fg, UiColor bg, float floor_ratio);

struct UiRect {
  float x = 0, y = 0, w = 0, h = 0;
  bool contains(float px, float py) const {
    return px >= x && py >= y && px < x + w && py < y + h;
  }
  float center_x() const { return x + w * 0.5f; }
  float center_y() const { return y + h * 0.5f; }
};

// Anchor layout: child rect derived from parent rect by
// anchor fractions (0..1 per edge) plus pixel offsets,
// scaled by ui_scale. Deterministic, tier-independent.
struct UiAnchorLayout {
  float anchor_min_x = 0, anchor_min_y = 0;
  float anchor_max_x = 0, anchor_max_y = 0;
  float offset_min_x = 0, offset_min_y = 0;  // px at scale 1
  float offset_max_x = 0, offset_max_y = 0;
  float min_w = 0, min_h = 0;
};
Result<UiRect> resolve_anchor_layout(UiRect parent, const UiAnchorLayout& layout,
                                     float ui_scale);

enum class UiNavDirection : std::uint32_t { Up = 0, Down, Left, Right, Next, Previous };

// Focus navigation shared by keyboard (arrows/tab) and
// gamepad (d-pad/stick + shoulders): one model, both input
// families. Disabled/hidden items are skipped; directional
// move picks the nearest candidate center in that direction
// (primary-axis distance weighted over cross-axis).
class UiFocusNavigator {
 public:
  struct Item {
    std::string id;
    UiRect rect;
    bool enabled = true;
  };
  Status add_item(Item item);           // duplicate id: named rejection
  Status set_enabled(const std::string& id, bool enabled);
  std::size_t size() const { return items_.size(); }
  const std::string& focused_id() const { return focused_; }
  Status set_focus(const std::string& id);  // disabled/unknown: named rejection
  // Returns newly focused id, or empty string if no move
  // possible (focus unchanged; never wraps silently for
  // directional moves; Next/Previous wrap by design).
  std::string move(UiNavDirection direction);

 private:
  std::vector<Item> items_;
  std::string focused_;
};

// Q5 mechanism: separate UI cost metering with named
// over-limit accounting. Numeric budget is NOT set here
// (pending benchmark adjudication); callers supply the
// limit, over-limit frames are counted and named.
struct UiCostMeter {
  std::uint64_t frames = 0;
  std::uint64_t over_limit_frames = 0;
  double total_ms = 0;
  double max_ms = 0;
  std::string last_over_limit_name;  // e.g. "ui_frame_ms>budget"
  void record_frame(double ui_ms, double budget_ms);
  double mean_ms() const { return frames ? total_ms / frames : 0; }
};

}  // namespace wf::framework
