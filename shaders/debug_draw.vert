#version 450

// Debug draw vertex stage (WF-M6-018): world-space
// position + RGBA color, view-projection via push
// constants. Used with LineList and TriangleList pipelines.

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec4 in_color;
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform Push {
  mat4 view_proj;
} push;

void main() {
  out_color = in_color;
  gl_Position = push.view_proj * vec4(in_position, 1.0);
}
