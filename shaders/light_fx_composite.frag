#version 450

// LIGHT FX composite (WF-M6-018): HDR * transmittance +
// inscatter + bloom + flare ghosts, exposure, ACES filmic
// (same fit as pbr_forward_plus.frag), sRGB encode when the
// target needs it. Ghost positions/intensities are computed
// by the CPU reference (flare_ghosts_cpu) and passed as
// push constants (max 6 ghosts).

layout(location = 0) in vec2 in_uv;
layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0) uniform sampler2D hdr_tex;
layout(set = 0, binding = 1) uniform sampler2D bloom_tex;
layout(set = 0, binding = 2) uniform sampler2D vol_tex;

layout(push_constant) uniform Push {
  vec4 params;      // x: exposure scale 2^EV, y: bloom weight,
                    // z: encode_srgb flag, w: glare strength
  vec4 sun_color;   // rgb, w: ghost count
  vec4 ghosts[6];   // xy: uv position, z: scale, w: intensity
} push;

vec3 aces_tonemap(vec3 x) {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

vec3 linear_to_srgb(vec3 x) {
  return mix(x * 12.92, 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055,
             step(vec3(0.0031308), x));
}

void main() {
  vec3 hdr = texture(hdr_tex, in_uv).rgb;
  vec4 vol = texture(vol_tex, in_uv);
  vec3 color = hdr * vol.a + vol.rgb;
  color += texture(bloom_tex, in_uv).rgb * push.params.y;

  int ghost_count = int(push.sun_color.w + 0.5);
  for (int i = 0; i < 6; ++i) {
    if (i >= ghost_count) break;
    vec4 g = push.ghosts[i];
    float d = length(in_uv - g.xy);
    float falloff = exp(-d * d * 40.0 / max(g.z, 0.05));
    color += push.sun_color.rgb * (g.w * falloff);
  }
  // Glare: broad halo around the first ghost axis point
  // (screen center side), scaled by glare strength.
  if (ghost_count > 0) {
    float d = length(in_uv - push.ghosts[0].xy);
    color += push.sun_color.rgb * (push.params.w * exp(-d * d * 6.0));
  }

  color = aces_tonemap(color * push.params.x);
  if (push.params.z > 0.5) color = linear_to_srgb(color);
  out_color = vec4(color, 1.0);
}
