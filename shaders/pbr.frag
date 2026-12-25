#version 450

layout(location = 0) in vec3 in_world_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec3 in_tangent;
layout(location = 4) in vec3 in_bitangent;
layout(location = 5) in vec4 in_light_space_pos;

layout(set = 0, binding = 0) uniform FrameUniforms {
  mat4 view_proj;
  mat4 light_view_proj;
  vec4 camera_position;
  vec4 dir_light_direction;
  vec4 dir_light_color;
  vec4 point_light_position;
  vec4 point_light_color;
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

  // Directional light with shadows.
  vec3 dir_l = normalize(frame.dir_light_direction.xyz);
  float shadow = shadow_factor(in_light_space_pos, n, dir_l);
  color += brdf(n, v, dir_l, albedo, metallic, roughness, frame.dir_light_color.rgb) * shadow;

  // Point light with range-windowed inverse-square falloff.
  vec3 to_point = frame.point_light_position.xyz - in_world_pos;
  float distance = length(to_point);
  vec3 point_l = to_point / max(distance, 0.0001);
  float range = max(frame.point_light_position.w, 0.0001);
  float window = clamp(1.0 - pow(distance / range, 4.0), 0.0, 1.0);
  float attenuation = (window * window) / max(distance * distance, 0.0001);
  vec3 point_radiance = frame.point_light_color.rgb * frame.point_light_color.w * attenuation;
  color += brdf(n, v, point_l, albedo, metallic, roughness, point_radiance);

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

  color = aces_tonemap(color * 1.1);
  // camera_position.w is the output-encode flag: UNORM attachments (common
  // for headless surfaces) need shader-side sRGB encoding; SRGB attachments
  // are encoded by hardware.
  if (frame.camera_position.w > 0.5) {
    color = linear_to_srgb(color);
  }
  out_color = vec4(color, alpha);
}
