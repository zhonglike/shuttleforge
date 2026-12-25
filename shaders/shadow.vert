#version 450

layout(location = 0) in vec3 in_position;

layout(set = 0, binding = 0) uniform FrameUniforms {
  mat4 view_proj;
  mat4 light_view_proj;
  vec4 camera_position;
  vec4 dir_light_direction;
  vec4 dir_light_color;
  vec4 point_light_position;
  vec4 point_light_color;
} frame;

layout(push_constant) uniform PushConstants {
  mat4 model;
  mat4 normal_matrix;
} pc;

void main() {
  gl_Position = frame.light_view_proj * pc.model * vec4(in_position, 1.0);
}
