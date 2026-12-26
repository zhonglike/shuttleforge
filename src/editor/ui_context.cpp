#include "weftforge/editor/ui_context.h"

#include "imgui.h"

namespace wf::editor {
namespace {

ImGuiKey map_key(KeyCode key) {
  switch (key) {
    case KeyCode::Escape: return ImGuiKey_Escape;
    case KeyCode::Space: return ImGuiKey_Space;
    case KeyCode::W: return ImGuiKey_W;
    case KeyCode::A: return ImGuiKey_A;
    case KeyCode::S: return ImGuiKey_S;
    case KeyCode::D: return ImGuiKey_D;
    case KeyCode::Q: return ImGuiKey_Q;
    case KeyCode::E: return ImGuiKey_E;
    case KeyCode::R: return ImGuiKey_R;
    case KeyCode::F: return ImGuiKey_F;
    case KeyCode::ArrowUp: return ImGuiKey_UpArrow;
    case KeyCode::ArrowDown: return ImGuiKey_DownArrow;
    case KeyCode::ArrowLeft: return ImGuiKey_LeftArrow;
    case KeyCode::ArrowRight: return ImGuiKey_RightArrow;
    case KeyCode::Digit0: return ImGuiKey_0;
    case KeyCode::Digit1: return ImGuiKey_1;
    case KeyCode::Digit2: return ImGuiKey_2;
    case KeyCode::Digit3: return ImGuiKey_3;
    case KeyCode::Digit4: return ImGuiKey_4;
    case KeyCode::Digit5: return ImGuiKey_5;
    case KeyCode::Digit6: return ImGuiKey_6;
    case KeyCode::Digit7: return ImGuiKey_7;
    case KeyCode::Digit8: return ImGuiKey_8;
    case KeyCode::Digit9: return ImGuiKey_9;
    case KeyCode::Control: return ImGuiKey_LeftCtrl;
    case KeyCode::Shift: return ImGuiKey_LeftShift;
    case KeyCode::Alt: return ImGuiKey_LeftAlt;
    case KeyCode::Z: return ImGuiKey_Z;
    case KeyCode::Y: return ImGuiKey_Y;
    case KeyCode::X: return ImGuiKey_X;
    case KeyCode::C: return ImGuiKey_C;
    case KeyCode::V: return ImGuiKey_V;
    case KeyCode::Delete: return ImGuiKey_Delete;
    case KeyCode::Backspace: return ImGuiKey_Backspace;
    case KeyCode::Enter: return ImGuiKey_Enter;
    case KeyCode::Tab: return ImGuiKey_Tab;
    case KeyCode::I: return ImGuiKey_I;
    case KeyCode::L: return ImGuiKey_L;
    case KeyCode::N: return ImGuiKey_N;
    case KeyCode::O: return ImGuiKey_O;
    case KeyCode::P: return ImGuiKey_P;
    case KeyCode::F2: return ImGuiKey_F2;
    case KeyCode::F4: return ImGuiKey_F4;
    case KeyCode::F7: return ImGuiKey_F7;
    case KeyCode::Super: return ImGuiKey_LeftSuper;
    default: return ImGuiKey_None;
  }
}

int map_button(MouseButton button) {
  switch (button) {
    case MouseButton::Left: return 0;
    case MouseButton::Right: return 1;
    case MouseButton::Middle: return 2;
  }
  return 0;
}

}  // namespace

UiContext::~UiContext() { shutdown(); }

Status UiContext::init() {
  if (context_ != nullptr) {
    return ok_status();
  }
  IMGUI_CHECKVERSION();
  ImGuiContext* context = ImGui::CreateContext();
  if (context == nullptr) {
    return make_error(ErrorCode::Internal, "ImGui::CreateContext failed");
  }
  context_ = context;
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
#ifdef IMGUI_HAS_DOCK
  // Real docking (vendored 1.91.9b-docking): panels drag/dock/
  // tab-merge; EditorApp seeds the initial layout from the
  // editor_shell zone model via DockBuilder.
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif
  // Deterministic by default; the real-window host
  // opts into versioned ini persistence through
  // set_ini_filename() before the first frame
  // (ninety-third cut B group).
  io.IniFilename = nullptr;
  io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
  io.BackendRendererName = "weftforge_rhi";
  ImGui::StyleColorsDark();
  if (!rebuild_font_atlas(1.0f)) {
    shutdown();
    return make_error(ErrorCode::Internal, "ImGui font atlas build failed");
  }
  font_atlas_dirty_ = false;  // initial upload is EditorApp::init's job
  return ok_status();
}

bool UiContext::rebuild_font_atlas(float dpi_scale) {
  ImGuiIO& io = ImGui::GetIO();
  io.Fonts->Clear();
  ImFontConfig config;
  config.SizePixels = kFontBaseSizePx * dpi_scale * kFontRasterScale;
  config.OversampleH = 2;
  config.OversampleV = 1;
  config.PixelSnapH = false;
  if (io.Fonts->AddFontDefault(&config) == nullptr) {
    return false;
  }
  io.FontGlobalScale = 1.0f / kFontRasterScale;
  unsigned char* pixels = nullptr;
  int width = 0;
  int height = 0;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
  if (pixels == nullptr || width <= 0 || height <= 0) {
    return false;
  }
  font_atlas_dirty_ = true;
  return true;
}

void UiContext::set_ini_filename(const std::string& path) {
  ini_filename_ = path;
  if (context_ != nullptr) {
    ImGui::GetIO().IniFilename =
        ini_filename_.empty() ? nullptr : ini_filename_.c_str();
  }
}

void UiContext::shutdown() {
  if (context_ != nullptr) {
    ImGui::DestroyContext(static_cast<ImGuiContext*>(context_));
    context_ = nullptr;
  }
}

const std::uint8_t* UiContext::font_pixels(std::uint32_t& width, std::uint32_t& height) const {
  if (context_ == nullptr) {
    width = 0;
    height = 0;
    return nullptr;
  }
  unsigned char* pixels = nullptr;
  int w = 0;
  int h = 0;
  ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
  width = static_cast<std::uint32_t>(w);
  height = static_cast<std::uint32_t>(h);
  return pixels;
}

void UiContext::set_font_texture_id(std::uint64_t texture_id) {
  if (context_ != nullptr) {
    ImGui::GetIO().Fonts->SetTexID(static_cast<ImTextureID>(texture_id));
  }
}

void UiContext::begin_frame(const std::vector<WindowEvent>& events, std::uint32_t display_width,
                            std::uint32_t display_height, float dpi_scale,
                            float delta_seconds) {
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(display_width), static_cast<float>(display_height));
  io.DeltaTime = delta_seconds > 0.0f ? delta_seconds : (1.0f / 60.0f);
  if (dpi_scale != dpi_scale_ || !style_scaled_) {
    const bool dpi_changed = dpi_scale != dpi_scale_;
    dpi_scale_ = dpi_scale;
    style_scaled_ = true;
    if (dpi_changed) {
      // Re-rasterize at the new DPI (marks atlas dirty for
      // re-upload) instead of bitmap-scaling glyphs, which is
      // what made screenshot text blocky at dpi != 1.
      rebuild_font_atlas(dpi_scale);
    }
    io.FontGlobalScale = 1.0f / kFontRasterScale;
    ImGuiStyle style;
    ImGui::StyleColorsDark(&style);
    style.ScaleAllSizes(dpi_scale);
    ImGui::GetStyle() = style;
  }
  for (const WindowEvent& event : events) {
    switch (event.type) {
      case WindowEventType::MouseMoved:
        io.AddMousePosEvent(event.mouse_x, event.mouse_y);
        break;
      case WindowEventType::MouseButtonPressed:
        io.AddMouseButtonEvent(map_button(event.button), true);
        break;
      case WindowEventType::MouseButtonReleased:
        io.AddMouseButtonEvent(map_button(event.button), false);
        break;
      case WindowEventType::MouseWheel:
        io.AddMouseWheelEvent(0.0f, event.wheel_delta);
        break;
      case WindowEventType::KeyPressed: {
        const ImGuiKey key = map_key(event.key);
        if (key != ImGuiKey_None) {
          io.AddKeyEvent(key, true);
        }
        // Dear ImGui backends must also submit the merged modifier keys;
        // io.KeyMods/KeyCtrl are derived from ImGuiMod_* storage, not from
        // the Left/Right modifier keys alone.
        if (event.key == KeyCode::Control) io.AddKeyEvent(ImGuiMod_Ctrl, true);
        if (event.key == KeyCode::Shift) io.AddKeyEvent(ImGuiMod_Shift, true);
        if (event.key == KeyCode::Alt) io.AddKeyEvent(ImGuiMod_Alt, true);
        if (event.key == KeyCode::Super) io.AddKeyEvent(ImGuiMod_Super, true);
        break;
      }
      case WindowEventType::KeyReleased: {
        const ImGuiKey key = map_key(event.key);
        if (key != ImGuiKey_None) {
          io.AddKeyEvent(key, false);
        }
        if (event.key == KeyCode::Control) io.AddKeyEvent(ImGuiMod_Ctrl, false);
        if (event.key == KeyCode::Shift) io.AddKeyEvent(ImGuiMod_Shift, false);
        if (event.key == KeyCode::Alt) io.AddKeyEvent(ImGuiMod_Alt, false);
        if (event.key == KeyCode::Super) io.AddKeyEvent(ImGuiMod_Super, false);
        break;
      }
      case WindowEventType::TextInput:
        if (event.text_char != 0) {
          io.AddInputCharacter(static_cast<unsigned int>(event.text_char));
        }
        break;
      case WindowEventType::FocusGained:
        io.AddFocusEvent(true);
        break;
      case WindowEventType::FocusLost:
        io.AddFocusEvent(false);
        break;
      default:
        break;
    }
  }
  ImGui::NewFrame();
}

ImDrawData* UiContext::end_frame() {
  ImGui::Render();
  return ImGui::GetDrawData();
}

bool UiContext::wants_mouse() const {
  return context_ != nullptr && ImGui::GetIO().WantCaptureMouse;
}

bool UiContext::wants_keyboard() const {
  return context_ != nullptr && ImGui::GetIO().WantCaptureKeyboard;
}

bool UiContext::wants_text_input() const {
  return context_ != nullptr && ImGui::GetIO().WantTextInput;
}

}  // namespace wf::editor
