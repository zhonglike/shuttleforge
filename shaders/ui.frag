#version 450

layout(binding = 0) uniform sampler2D ui_texture;

layout(push_constant) uniform PushConstants {
  vec2 scale;
  vec2 translate;
  float srgb_to_linear;
  float pad;
} push_constants;

layout(location = 0) in vec2 in_uv;
layout(location = 1) in vec4 in_color;

layout(location = 0) out vec4 out_color;

vec3 srgb_to_linear(vec3 c) {
  vec3 lo = c / 12.92;
  vec3 hi = pow((c + 0.055) / 1.055, vec3(2.4));
  return mix(lo, hi, step(vec3(0.04045), c));
}

void main() {
  vec4 color = in_color * texture(ui_texture, in_uv);
  if (push_constants.srgb_to_linear > 0.5) {
    color.rgb = srgb_to_linear(color.rgb);
  }
  out_color = color;
}
