#version 450

// Forward+ depth prepass (WF-M6-012): same transform as
// pbr.vert, depth only. The main Forward+ pass re-tests
// against this depth with LessOrEqual and depth write off.
layout(location = 0) in vec3 in_position;

layout(set = 0, binding = 0) uniform FrameUniforms {
  mat4 view_proj;
  mat4 light_view_proj;
  mat4 view;
  vec4 camera_position;
  vec4 dir_light_direction;
  vec4 dir_light_color;
  vec4 cluster_grid;   // x: grid_x, y: grid_y, z: depth_slices, w: tile_px
  vec4 cluster_depth;  // x: near, y: far, z: 1/log(far/near), w: max_lights_per_cluster
  vec4 screen_size;    // x: width, y: height
} frame;

layout(push_constant) uniform PushConstants {
  mat4 model;
  mat4 normal_matrix;
} pc;

void main() {
  gl_Position = frame.view_proj * pc.model * vec4(in_position, 1.0);
}
