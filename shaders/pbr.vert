#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec4 in_tangent;

layout(set = 0, binding = 0) uniform FrameUniforms {
  mat4 view_proj;
  mat4 light_view_proj;
  vec4 camera_position;
  vec4 dir_light_direction;  // xyz: direction TO the light
  vec4 dir_light_color;      // rgb * intensity in w? rgb premultiplied
  vec4 point_light_position; // xyz, w = range
  vec4 point_light_color;    // rgb, w = intensity
} frame;

layout(push_constant) uniform PushConstants {
  mat4 model;
  mat4 normal_matrix;
} pc;

layout(location = 0) out vec3 out_world_pos;
layout(location = 1) out vec3 out_normal;
layout(location = 2) out vec2 out_uv;
layout(location = 3) out vec3 out_tangent;
layout(location = 4) out vec3 out_bitangent;
layout(location = 5) out vec4 out_light_space_pos;

void main() {
  vec4 world = pc.model * vec4(in_position, 1.0);
  out_world_pos = world.xyz;
  out_normal = normalize(mat3(pc.normal_matrix) * in_normal);
  vec3 tangent = normalize(mat3(pc.normal_matrix) * in_tangent.xyz);
  out_tangent = tangent;
  out_bitangent = normalize(cross(out_normal, tangent) * in_tangent.w);
  out_uv = in_uv;
  out_light_space_pos = frame.light_view_proj * world;
  gl_Position = frame.view_proj * world;
}
