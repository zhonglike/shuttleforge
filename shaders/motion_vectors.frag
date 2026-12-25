#version 450

// Motion-vector fragment stage (WF-M6-015): per-fragment
// reprojection. Invalid motion (no previous model, or the
// surface point behind the previous camera) writes the
// finite sentinel (1e30, 1e30); consumers treat it as
// "no history", never as zero motion.
layout(location = 0) in vec3 in_world_pos;
layout(location = 1) in vec3 in_prev_world_pos;
layout(location = 2) in float in_prev_valid;

layout(set = 0, binding = 0) uniform MotionUniforms {
  mat4 view_proj_jittered;
  mat4 view_proj;
  mat4 previous_view_proj;
  vec4 jitter_uv;
  vec4 previous_jitter_uv;
  vec4 screen_size;
} mu;

layout(location = 0) out vec2 out_motion;

const float kMotionInvalid = 1.0e30;

vec2 project_uv(mat4 view_proj, vec3 world, out bool ok) {
  vec4 clip = view_proj * vec4(world, 1.0);
  ok = clip.w > 0.0;
  if (!ok) return vec2(0.0);
  return clip.xy / clip.w * 0.5 + 0.5;
}

void main() {
  if (in_prev_valid < 0.5) {
    out_motion = vec2(kMotionInvalid);
    return;
  }
  bool cur_ok;
  bool prev_ok;
  vec2 cur_uv = project_uv(mu.view_proj, in_world_pos, cur_ok) + mu.jitter_uv.xy;
  vec2 prev_uv =
      project_uv(mu.previous_view_proj, in_prev_world_pos, prev_ok) + mu.previous_jitter_uv.xy;
  if (!cur_ok || !prev_ok) {
    out_motion = vec2(kMotionInvalid);
    return;
  }
  out_motion = prev_uv - cur_uv;
}
