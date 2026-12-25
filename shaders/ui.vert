#version 450

// WEFTFORGE editor UI vertex shader (Dear ImGui draw data through the RHI).
// Push constants map ImGui display coordinates to Vulkan NDC; the
// srgb_to_linear flag tells the fragment shader to decode authored sRGB
// colors when the render target is an SRGB format (hardware re-encodes).

layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_uv;
layout(location = 2) in vec4 in_color;

layout(push_constant) uniform PushConstants {
  vec2 scale;
  vec2 translate;
  float srgb_to_linear;
  float pad;
} push_constants;

layout(location = 0) out vec2 out_uv;
layout(location = 1) out vec4 out_color;

void main() {
  gl_Position = vec4(in_position * push_constants.scale + push_constants.translate, 0.0, 1.0);
  out_uv = in_uv;
  out_color = in_color;
}
