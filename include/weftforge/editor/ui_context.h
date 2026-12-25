#pragma once

// WEFTFORGE editor UI: Dear ImGui context adapter (ADR-0008).
//
// Feeds wf::WindowEvent / wf::InputState into ImGui and owns the ImGui
// context. Editor logic never includes ImGui headers; only the editor
// application layer (this adapter, the UI renderer, EditorApp panels)
// does. Works identically with the headless injected-event path used by
// tests and with a real X11 window.

#include <cstdint>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/platform/window.h"

struct ImDrawData;

namespace wf::editor {

class UiContext {
 public:
  UiContext() = default;
  ~UiContext();
  UiContext(const UiContext&) = delete;
  UiContext& operator=(const UiContext&) = delete;

  Status init();
  void shutdown();
  bool initialized() const { return context_ != nullptr; }

  // Font atlas pixels (RGBA32) for the UI renderer to upload. Valid after
  // init(); the renderer calls set_font_texture_id() once uploaded.
  const std::uint8_t* font_pixels(std::uint32_t& width, std::uint32_t& height) const;
  void set_font_texture_id(std::uint64_t texture_id);

  // Starts an ImGui frame: applies display size/DPI and replays the
  // frame's window events (mouse, buttons, wheel, keys, text) into
  // ImGui's IO queue in order.
  void begin_frame(const std::vector<WindowEvent>& events, std::uint32_t display_width,
                   std::uint32_t display_height, float dpi_scale, float delta_seconds);

  // Ends the frame and returns draw data for the UI renderer.
  ImDrawData* end_frame();

  float dpi_scale() const { return dpi_scale_; }
  bool wants_mouse() const;
  bool wants_keyboard() const;
  // True only while a text field is being edited (shortcut gating).
  bool wants_text_input() const;

 private:
  void* context_ = nullptr;  // ImGuiContext*
  float dpi_scale_ = 1.0f;
  bool style_scaled_ = false;
};

}  // namespace wf::editor
