#version 450

// LIGHT FX volumetric height-fog single scattering
// (WF-M6-018). Marches the same model as the CPU
// reference volumetric_march_cpu: exponential height
// density, Henyey-Greenstein phase, sun single scattering.
// Output: rgb = inscatter, a = transmittance. Depth comes
// from the prepass depth texture; sky pixels (depth 1)
// march to max_distance.

layout(location = 0) in vec2 in_uv;
layout(location = 0) out vec4 out_vol;

layout(set = 0, binding = 0) uniform sampler2D depth_tex;

layout(set = 0, binding = 1) uniform VolUniforms {
  mat4 inv_view_proj;
  vec4 camera_pos;   // xyz
  vec4 sun_dir;      // xyz: direction to light
  vec4 fog;          // x: density, y: height falloff, z: base height, w: g
  vec4 march;        // x: max distance, y: steps, z: sun intensity
  vec4 fog_color;    // rgb
} vol;

float henyey_greenstein(float cos_theta, float g) {
  float g2 = g * g;
  float denom = pow(1.0 + g2 - 2.0 * g * cos_theta, 1.5);
  return (1.0 - g2) / (4.0 * 3.14159265358979 * max(denom, 1e-6));
}

float fog_density_at(float world_y) {
  return vol.fog.x * exp(-vol.fog.y * (world_y - vol.fog.z));
}

void main() {
  float depth = texture(depth_tex, in_uv).r;
  vec4 clip = vec4(in_uv * 2.0 - 1.0, depth, 1.0);
  vec4 world = vol.inv_view_proj * clip;
  world /= world.w;
  vec3 to_surface = world.xyz - vol.camera_pos.xyz;
  float ray_length = min(length(to_surface), vol.march.x);
  vec3 dir = normalize(to_surface);
  vec3 sun = normalize(vol.sun_dir.xyz);
  float phase = henyey_greenstein(dot(dir, sun), vol.fog.w);
  int steps = int(vol.march.y + 0.5);
  float step_len = ray_length / float(max(steps, 1));
  float transmittance = 1.0;
  vec3 inscatter = vec3(0.0);
  vec3 source = vol.fog_color.rgb * (vol.march.z * phase * 4.0 * 3.14159265358979);
  for (int i = 0; i < 64; ++i) {
    if (i >= steps) break;
    vec3 pos = vol.camera_pos.xyz + dir * (step_len * (float(i) + 0.5));
    float sigma = fog_density_at(pos.y);
    float step_t = exp(-sigma * step_len);
    inscatter += source * (transmittance * (1.0 - step_t));
    transmittance *= step_t;
  }
  out_vol = vec4(inscatter, transmittance);
}
