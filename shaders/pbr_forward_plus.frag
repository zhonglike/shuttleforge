#version 450

// Forward+ PBR fragment stage (WF-M6-012): same BRDF,
// directional shadow and ambient terms as pbr.frag; point
// lights come from the cluster assignment written by
// cluster_cull.comp. The cluster index is derived from
// gl_FragCoord (tile) and view-space depth (exponential
// slice); the slice formula is identical to the CPU
// reference in forward_plus.cpp:
//   slice = clamp(floor(log(d/near) * inv_log_ratio * slices),
//                 0, slices-1),  d = -view_z,
//   inv_log_ratio = 1 / log(far/near).

layout(location = 0) in vec3 in_world_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec3 in_tangent;
layout(location = 4) in vec3 in_bitangent;
layout(location = 5) in vec4 in_light_space_pos;
layout(location = 6) in vec3 in_view_pos;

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
  vec4 light_fx_params;  // x: 1 = HDR output (tonemap bypassed, WF-M6-018)
} frame;

layout(set = 0, binding = 1) uniform sampler2D base_color_tex;
layout(set = 0, binding = 2) uniform sampler2D metallic_roughness_tex;
layout(set = 0, binding = 3) uniform sampler2D normal_tex;
layout(set = 0, binding = 4) uniform sampler2D emissive_tex;
layout(set = 0, binding = 5) uniform sampler2D occlusion_tex;
layout(set = 0, binding = 6) uniform sampler2D shadow_map;

layout(set = 0, binding = 7) uniform MaterialUniforms {
  vec4 base_color_factor;
  vec4 emissive_factor;  // rgb, w unused
  float metallic_factor;
  float roughness_factor;
  uint flags;  // bit0 base tex, bit1 mr tex, bit2 normal tex, bit3 emissive tex, bit4 occlusion tex
  float pad;
} material;

struct GpuLight {
  vec4 view_pos_range;   // xyz: view-space position, w: range
  vec4 world_pos_range;  // xyz: world position, w: range
  vec4 color_intensity;  // rgb: color, w: intensity
};

layout(set = 0, binding = 8) readonly buffer Lights {
  GpuLight lights[];
} lights_buf;

layout(set = 0, binding = 9) readonly buffer ClusterCounts {
  uint counts[];
} counts_buf;

layout(set = 0, binding = 10) readonly buffer ClusterIndices {
  uint indices[];
} indices_buf;

layout(location = 0) out vec4 out_color;

const float PI = 3.14159265359;

float distribution_ggx(vec3 n, vec3 h, float roughness) {
  float a = roughness * roughness;
  float a2 = a * a;
  float ndoth = max(dot(n, h), 0.0);
  float denom = ndoth * ndoth * (a2 - 1.0) + 1.0;
  return a2 / (PI * denom * denom);
}

float geometry_schlick_ggx(float ndotv, float roughness) {
  float r = roughness + 1.0;
  float k = (r * r) / 8.0;
  return ndotv / (ndotv * (1.0 - k) + k);
}

float geometry_smith(vec3 n, vec3 v, vec3 l, float roughness) {
  return geometry_schlick_ggx(max(dot(n, v), 0.0), roughness) *
         geometry_schlick_ggx(max(dot(n, l), 0.0), roughness);
}

vec3 fresnel_schlick(float cos_theta, vec3 f0) {
  return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}

vec3 brdf(vec3 n, vec3 v, vec3 l, vec3 albedo, float metallic, float roughness, vec3 radiance) {
  vec3 h = normalize(v + l);
  vec3 f0 = mix(vec3(0.04), albedo, metallic);
  float ndf = distribution_ggx(n, h, roughness);
  float g = geometry_smith(n, v, l, roughness);
  vec3 f = fresnel_schlick(max(dot(h, v), 0.0), f0);
  vec3 specular = (ndf * g * f) / max(4.0 * max(dot(n, v), 0.0) * max(dot(n, l), 0.0), 0.0001);
  vec3 kd = (1.0 - f) * (1.0 - metallic);
  vec3 diffuse = kd * albedo / PI;
  float ndotl = max(dot(n, l), 0.0);
  return (diffuse + specular) * radiance * ndotl;
}

float shadow_factor(vec4 light_space_pos, vec3 n, vec3 l) {
  vec3 proj = light_space_pos.xyz / light_space_pos.w;
  vec2 uv = proj.xy * 0.5 + 0.5;
  if (proj.z < 0.0 || proj.z > 1.0 || uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
    return 1.0;
  }
  float bias = max(0.002 * (1.0 - dot(n, l)), 0.0005);
  float current = proj.z - bias;
  vec2 texel = 1.0 / vec2(textureSize(shadow_map, 0));
  float shadow = 0.0;
  for (int x = -1; x <= 1; ++x) {
    for (int y = -1; y <= 1; ++y) {
      float depth = texture(shadow_map, uv + vec2(x, y) * texel).r;
      shadow += current > depth ? 1.0 : 0.0;
    }
  }
  return 1.0 - shadow / 9.0;
}

vec3 aces_tonemap(vec3 x) {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

vec3 linear_to_srgb(vec3 x) {
  vec3 low = x * 12.92;
  vec3 high = 1.055 * pow(max(x, vec3(0.0)), vec3(1.0 / 2.4)) - 0.055;
  return mix(low, high, step(vec3(0.0031308), x));
}

uint cluster_index() {
  uint grid_x = uint(frame.cluster_grid.x);
  uint grid_y = uint(frame.cluster_grid.y);
  uint slices = uint(frame.cluster_grid.z);
  float tile = frame.cluster_grid.w;
  uint tx = min(uint(gl_FragCoord.x / tile), grid_x - 1u);
  uint ty = min(uint(gl_FragCoord.y / tile), grid_y - 1u);
  float d = max(-in_view_pos.z, frame.cluster_depth.x);
  float s = log(d / frame.cluster_depth.x) * frame.cluster_depth.z * float(slices);
  uint slice = uint(clamp(floor(s), 0.0, float(slices - 1u)));
  return (slice * grid_y + ty) * grid_x + tx;
}

void main() {
  vec3 albedo = material.base_color_factor.rgb;
  float alpha = material.base_color_factor.a;
  if ((material.flags & 1u) != 0u) {
    vec4 tex = texture(base_color_tex, in_uv);
    albedo *= tex.rgb;
    alpha *= tex.a;
  }
  float metallic = material.metallic_factor;
  float roughness = material.roughness_factor;
  if ((material.flags & 2u) != 0u) {
    vec4 mr = texture(metallic_roughness_tex, in_uv);
    roughness *= mr.g;
    metallic *= mr.b;
  }
  roughness = clamp(roughness, 0.05, 1.0);

  vec3 n = normalize(in_normal);
  if ((material.flags & 4u) != 0u) {
    vec3 tangent_normal = texture(normal_tex, in_uv).rgb * 2.0 - 1.0;
    mat3 tbn = mat3(normalize(in_tangent), normalize(in_bitangent), n);
    n = normalize(tbn * tangent_normal);
  }

  vec3 v = normalize(frame.camera_position.xyz - in_world_pos);
  vec3 color = vec3(0.0);

  // Directional light with shadows (unchanged from pbr.frag).
  vec3 dir_l = normalize(frame.dir_light_direction.xyz);
  float shadow = shadow_factor(in_light_space_pos, n, dir_l);
  color += brdf(n, v, dir_l, albedo, metallic, roughness, frame.dir_light_color.rgb) * shadow;

  // Clustered point lights: iterate this fragment's cluster
  // list. Same range-windowed inverse-square falloff as
  // pbr.frag's single point light.
  uint cluster = cluster_index();
  uint count = counts_buf.counts[cluster];
  uint max_per = uint(frame.cluster_depth.w);
  uint base = cluster * max_per;
  for (uint i = 0u; i < count; ++i) {
    GpuLight light = lights_buf.lights[indices_buf.indices[base + i]];
    vec3 to_point = light.world_pos_range.xyz - in_world_pos;
    float distance = length(to_point);
    vec3 point_l = to_point / max(distance, 0.0001);
    float range = max(light.world_pos_range.w, 0.0001);
    float window = clamp(1.0 - pow(distance / range, 4.0), 0.0, 1.0);
    float attenuation = (window * window) / max(distance * distance, 0.0001);
    vec3 point_radiance = light.color_intensity.rgb * light.color_intensity.w * attenuation;
    color += brdf(n, v, point_l, albedo, metallic, roughness, point_radiance);
  }

  // Hemisphere ambient approximation modulated by occlusion.
  float ao = 1.0;
  if ((material.flags & 16u) != 0u) {
    ao = texture(occlusion_tex, in_uv).r;
  }
  vec3 ambient = mix(vec3(0.03, 0.03, 0.035), vec3(0.10, 0.11, 0.13), n.y * 0.5 + 0.5);
  color += ambient * albedo * ao;

  vec3 emissive = material.emissive_factor.rgb;
  if ((material.flags & 8u) != 0u) {
    emissive *= texture(emissive_tex, in_uv).rgb;
  }
  color += emissive;

  if (frame.light_fx_params.x > 0.5) {
    // HDR intermediate (WF-M6-018): linear HDR out; the
    // LIGHT FX composite applies exposure + ACES + sRGB.
    out_color = vec4(color, alpha);
    return;
  }
  color = aces_tonemap(color * 1.1);
  if (frame.camera_position.w > 0.5) {
    color = linear_to_srgb(color);
  }
  out_color = vec4(color, alpha);
}
