#pragma once

// WEFTFORGE editor UI: Dear ImGui context adapter (ADR-0008).
//
// Feeds wf::WindowEvent / wf::InputState into ImGui and owns the ImGui
// context. Editor logic never includes ImGui headers; only the editor
// application layer (this adapter, the UI renderer, EditorApp panels)
// does. Works identically with the headless injected-event path used by
// tests and with a real X11 window.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/platform/window.h"

struct ImDrawData;

namespace wf::editor {

namespace cjk113 {
struct RoutedFont113;
}  // namespace cjk113

// Font atlas governance (fifty-second cut): the embedded
// ProggyClean default at 13px rasterized 1:1 renders hard-edged
// blocky text in screenshots. The atlas is rasterized at
// kFontRasterScale x the logical size and drawn downscaled
// (FontGlobalScale = 1/kFontRasterScale), giving anti-aliased
// glyphs at identical layout metrics. DPI changes rebuild the
// atlas at 13 * dpi * kFontRasterScale px; the caller re-uploads
// the texture when font_atlas_dirty() is set.
//
// CJK glyphs (one-hundred-twelfth cut B group): every
// non-ASCII codepoint of the shipped zh copy (the
// 112-entry app i18n table) is merged into this same
// atlas as real ImFont glyphs on every (re)build, so
// zh menu/panel text renders through the normal text
// path in a real window. The system CJK font is read
// read-only in place (never copied or bundled); only
// rasterised alpha enters the atlas. Since the
// 113th cut the face is routed by its real outline
// tables (editor_cjk113.h): CFF faces (Linux Noto
// CJK) via cut 104, glyf faces (Windows YaHei /
// macOS PingFang) via cut 103, both into the same
// merge core. When no usable system CJK face
// exists, the atlas keeps the default font and
// cjk_atlas_status() names the gap -- missing
// glyphs are never silent. Real window / GPU
// upload remain NOT_VERIFIED by the headless
// evidence.
inline constexpr float kFontBaseSizePx = 13.0f;
inline constexpr float kFontRasterScale = 2.0f;

// One merged CJK glyph in the current atlas (plain
// data; UVs into font_pixels()). Rebuilt with the
// atlas on DPI change.
struct CjkGlyphEntry {
  std::uint32_t codepoint = 0;
  float uv_min_x = 0, uv_min_y = 0;
  float uv_max_x = 0, uv_max_y = 0;
  float advance_px = 0;
};

class UiContext {
 public:
  // Defined in ui_context.cpp: the CJK font cache
  // is a unique_ptr to a forward-declared type, so
  // construction/destruction need the complete type
  // only there; includers of this header stay
  // ImGui- and CJK-header-free.
  UiContext();
  ~UiContext();
  UiContext(const UiContext&) = delete;
  UiContext& operator=(const UiContext&) = delete;

  Status init();
  void shutdown();
  // Ninety-third cut B group: ini layout persistence
  // wiring. Empty path keeps io.IniFilename=nullptr
  // (deterministic headless layout); a non-empty
  // versioned path is owned here so io.IniFilename
  // stays valid for the context lifetime. Must be
  // set before the first frame to take effect on
  // load; ImGui saves to it on DestroyContext.
  // The version gate itself lives in
  // editor_dispatch93.h (decide_ini_startup): on a
  // named refusal EditorApp never calls this with a
  // path, so neither ini file is overwritten.
  void set_ini_filename(const std::string& path);
  const std::string& ini_filename() const { return ini_filename_; }
  bool initialized() const { return context_ != nullptr; }

  // Theme wiring (one-hundred-ninth cut B group):
  // the current editor theme ("dark" default /
  // "light" / "high_contrast", editor_theme108.h
  // token layer) lives here so every style rebuild
  // -- init and the DPI reset in begin_frame --
  // applies the CURRENT theme instead of resetting
  // to a hard-coded default. This header stays
  // ImGui-free; the name + switch count are the
  // state, ui_context.cpp maps them through
  // editor_theme109.h. set_theme() switches live
  // (same theme is a no-op, the counter only counts
  // real switches); an illegal name is refused by
  // name with state and live style untouched.
  // restore_theme() installs a persisted name +
  // counter without counting a switch (startup
  // load). Both work before init() (init applies
  // the restored theme) and after (re-applied at
  // the current DPI). Returns "" or a named
  // refusal.
  std::string set_theme(const std::string& name);
  std::string restore_theme(const std::string& name,
                            std::uint64_t switch_count);
  const std::string& theme_name() const { return theme_name_; }
  std::uint64_t theme_switch_count() const {
    return theme_switch_count_;
  }

  // Font atlas pixels (RGBA32) for the UI renderer to upload. Valid after
  // init(); the renderer calls set_font_texture_id() once uploaded.
  const std::uint8_t* font_pixels(std::uint32_t& width, std::uint32_t& height) const;
  void set_font_texture_id(std::uint64_t texture_id);
  // True after a DPI-driven atlas rebuild until the caller has
  // re-uploaded font_pixels() and called clear_font_atlas_dirty().
  bool font_atlas_dirty() const { return font_atlas_dirty_; }
  void clear_font_atlas_dirty() { font_atlas_dirty_ = false; }

  // CJK atlas state (112th cut B group), updated on
  // every atlas (re)build. cjk_merged() is true only
  // when every non-ASCII codepoint of the app zh
  // copy resolved as a real glyph in the current
  // atlas; otherwise cjk_atlas_status() names why
  // not. The status always carries the honest
  // real_window/gpu_upload NOT_VERIFIED markers.
  bool cjk_merged() const { return cjk_merged_; }
  std::size_t cjk_glyph_count() const {
    return cjk_glyph_entries_.size();
  }
  std::size_t cjk_codepoint_total() const {
    return cjk_codepoint_total_;
  }
  const std::string& cjk_atlas_status() const {
    return cjk_atlas_status_;
  }
  // Outline route the cached system face took
  // (113th cut): "glyf", "cff" or "none".
  const std::string& cjk_route() const {
    return cjk_route_;
  }
  const std::vector<CjkGlyphEntry>& cjk_glyph_entries()
      const {
    return cjk_glyph_entries_;
  }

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
  bool rebuild_font_atlas(float dpi_scale);
  // Rebuild the live ImGui style from the current
  // theme at dpi_scale_ (109th cut B group). The
  // DPI reset calls this instead of
  // ImGui::StyleColorsDark, so changing DPI never
  // stomps the theme back to the default.
  std::string apply_current_theme_style();
  void* context_ = nullptr;  // ImGuiContext*
  std::string ini_filename_;  // owned io.IniFilename storage
  std::string theme_name_ = "dark";
  std::uint64_t theme_switch_count_ = 0;
  float dpi_scale_ = 1.0f;
  bool style_scaled_ = false;
  bool font_atlas_dirty_ = false;
  // Parsed system CJK font, cached across atlas
  // rebuilds (DPI changes re-rasterise from it
  // instead of re-reading the system file). The
  // file itself stays read-only in place.
  std::unique_ptr<cjk113::RoutedFont113> cjk_font_;
  bool cjk_font_tried_ = false;
  bool cjk_merged_ = false;
  std::size_t cjk_codepoint_total_ = 0;
  std::string cjk_route_ = "none";
  std::string cjk_atlas_status_ =
      "Cjk113Merge not_built_yet"
      " real_window=NOT_VERIFIED"
      " gpu_upload=NOT_VERIFIED font_copied=false";
  std::vector<CjkGlyphEntry> cjk_glyph_entries_;
};

}  // namespace wf::editor
