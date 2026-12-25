#version 450

// Motion-vector production (WF-M6-015, M6 stage 4).
// Convention (docs/design/M6_STAGE4_TEMPORAL.md):
// previous_uv = current_uv + motion, UV origin top-left,
// Vulkan NDC y down (uv = ndc*0.5 + 0.5). Rasterization
// uses the jittered view-projection (matching the depth
// prepass); UVs are computed per fragment from the
// unjittered matrices plus each frame's jitter offset, so
// the stored motion reprojects between the jittered
// frames actually rendered.
layout(location = 0) in vec3 in_position;

layout(set = 0, binding = 0) uniform MotionUniforms {
  mat4 view_proj_jittered;
  mat4 view_proj;
  mat4 previous_view_proj;
  vec4 jitter_uv;           // xy: current jitter offset in UV units
  vec4 previous_jitter_uv;  // xy: previous jitter offset in UV units
  vec4 screen_size;         // x: width, y: height
} mu;

struct PrevModel {
  mat4 model;
  vec4 valid;  // x > 0.5: previous model exists for this node
};

layout(set = 0, binding = 1) readonly buffer PrevModels {
  PrevModel models[];
} prev;

layout(push_constant) uniform PushConstants {
  mat4 model;
  uint node_index;
} pc;

layout(location = 0) out vec3 out_world_pos;
layout(location = 1) out vec3 out_prev_world_pos;
layout(location = 2) out float out_prev_valid;

void main() {
  vec4 world = pc.model * vec4(in_position, 1.0);
  out_world_pos = world.xyz;
  PrevModel previous = prev.models[pc.node_index];
  out_prev_world_pos = (previous.model * vec4(in_position, 1.0)).xyz;
  out_prev_valid = previous.valid.x;
  gl_Position = mu.view_proj_jittered * world;
}
