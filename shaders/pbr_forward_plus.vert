#version 450

// Forward+ PBR vertex stage (WF-M6-012): pbr.vert plus a
// view-space position varying for cluster indexing.
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec4 in_tangent;

layout(set = 0, binding = 0) uniform FrameUniforms {
  mat4 view_proj;
  mat4 light_view_proj;
  mat4 view;
  vec4 camera_position;
  vec4 dir_light_direction;  // xyz: direction TO the light
  vec4 dir_light_color;
  vec4 cluster_grid;   // x: grid_x, y: grid_y, z: depth_slices, w: tile_px
  vec4 cluster_depth;  // x: near, y: far, z: 1/log(far/near), w: max_lights_per_cluster
  vec4 screen_size;    // x: width, y: height
  vec4 light_fx_params;  // x: 1 = HDR output (WF-M6-018)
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
layout(location = 6) out vec3 out_view_pos;

void main() {
  vec4 world = pc.model * vec4(in_position, 1.0);
  out_world_pos = world.xyz;
  out_normal = normalize(mat3(pc.normal_matrix) * in_normal);
  vec3 tangent = normalize(mat3(pc.normal_matrix) * in_tangent.xyz);
  out_tangent = tangent;
  out_bitangent = normalize(cross(out_normal, tangent) * in_tangent.w);
  out_uv = in_uv;
  out_light_space_pos = frame.light_view_proj * world;
  out_view_pos = (frame.view * world).xyz;
  gl_Position = frame.view_proj * world;
}
