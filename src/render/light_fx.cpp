// WEFTFORGE WEFT LIGHT FX CPU reference (WF-M6-018).
// Formulas mirror the GPU passes in forward_plus.cpp and
// shaders/light_fx_*.comp/.frag; gates G1-G5 in
// docs/design/M6_STAGE5_LIGHTFX_DEBUGDRAW.md.

#include "weftforge/render/light_fx.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace wf::render {
namespace {

float luminance(Vec3 c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }

std::uint32_t hash_u32(std::uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

float hash01(std::uint32_t seed, std::uint32_t index) {
  return static_cast<float>(hash_u32(seed ^ (index * 0x9e3779b9u)) >> 8) *
         (1.0f / 16777216.0f);
}

HdrImage downsample_box(const HdrImage& src) {
  HdrImage dst;
  dst.width = std::max(1u, src.width / 2);
  dst.height = std::max(1u, src.height / 2);
  dst.pixels.resize(static_cast<std::size_t>(dst.width) * dst.height);
  for (std::uint32_t y = 0; y < dst.height; ++y) {
    for (std::uint32_t x = 0; x < dst.width; ++x) {
      Vec3 sum{0.0f, 0.0f, 0.0f};
      std::uint32_t count = 0;
      for (std::uint32_t dy = 0; dy < 2; ++dy) {
        for (std::uint32_t dx = 0; dx < 2; ++dx) {
          const std::uint32_t sx = std::min(src.width - 1, x * 2 + dx);
          const std::uint32_t sy = std::min(src.height - 1, y * 2 + dy);
          sum = sum + src.pixels[static_cast<std::size_t>(sy) * src.width + sx];
          ++count;
        }
      }
      dst.pixels[static_cast<std::size_t>(y) * dst.width + x] = sum * (1.0f / count);
    }
  }
  return dst;
}

Vec3 sample_bilinear(const HdrImage& img, float u, float v) {
  const float fx = std::clamp(u * static_cast<float>(img.width) - 0.5f, 0.0f,
                              static_cast<float>(img.width - 1));
  const float fy = std::clamp(v * static_cast<float>(img.height) - 0.5f, 0.0f,
                              static_cast<float>(img.height - 1));
  const std::uint32_t x0 = static_cast<std::uint32_t>(fx);
  const std::uint32_t y0 = static_cast<std::uint32_t>(fy);
  const std::uint32_t x1 = std::min(x0 + 1, img.width - 1);
  const std::uint32_t y1 = std::min(y0 + 1, img.height - 1);
  const float tx = fx - static_cast<float>(x0);
  const float ty = fy - static_cast<float>(y0);
  const Vec3 a = img.pixels[static_cast<std::size_t>(y0) * img.width + x0];
  const Vec3 b = img.pixels[static_cast<std::size_t>(y0) * img.width + x1];
  const Vec3 c = img.pixels[static_cast<std::size_t>(y1) * img.width + x0];
  const Vec3 d = img.pixels[static_cast<std::size_t>(y1) * img.width + x1];
  return (a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty;
}

}  // namespace

LightFxTierProfile light_fx_tier_profile(QualityTier tier) {
  const TierDefinition def = tier_definition(tier);
  LightFxTierProfile profile;
  profile.level = def.light_fx;
  switch (def.light_fx) {
    case LightFxLevel::BloomLow:
      profile.bloom_mips = 2;
      profile.volumetric_steps = 0;  // fog-color only (named)
      break;
    case LightFxLevel::BloomMedium:
      profile.bloom_mips = 3;
      profile.volumetric_steps = 16;
      break;
    case LightFxLevel::BloomHighVolumetric:
      profile.bloom_mips = 4;
      profile.volumetric_steps = 24;
      profile.flare_enabled = true;
      profile.flare_ghosts = 2;
      break;
    case LightFxLevel::Full:
      profile.bloom_mips = 5;
      profile.volumetric_steps = 32;
      profile.flare_enabled = true;
      profile.flare_ghosts = 4;
      break;
    case LightFxLevel::FullOffline2x:
      profile.bloom_mips = 6;
      profile.volumetric_steps = 48;
      profile.flare_enabled = true;
      profile.flare_ghosts = 6;
      profile.supersample_factor = 2.0f;
      break;
  }
  return profile;
}

LightFxSettings light_fx_apply_tier(LightFxSettings settings, QualityTier tier) {
  const LightFxTierProfile profile = light_fx_tier_profile(tier);
  settings.bloom.max_mips = profile.bloom_mips;
  settings.volumetrics.steps = profile.volumetric_steps;
  if (profile.volumetric_steps == 0) settings.volumetrics.enabled = false;
  settings.flare.enabled = profile.flare_enabled;
  settings.flare.ghost_count = profile.flare_ghosts;
  return settings;
}

VolumetricSettings light_fx_apply_environment(VolumetricSettings settings,
                                              const LightFxEnvironment& env) {
  settings.density = env.fog_density;
  settings.fog_color = env.fog_color;
  settings.sun_intensity = env.sun_intensity;
  return settings;
}

std::uint64_t light_fx_environment_hash(const LightFxEnvironment& env) {
  std::uint64_t hash = 1469598103934665603ull;
  auto mix = [&hash](const void* data, std::size_t size) {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < size; ++i) {
      hash ^= bytes[i];
      hash *= 1099511628211ull;
    }
  };
  mix(&env.sun_direction_to_light, sizeof(env.sun_direction_to_light));
  mix(&env.sun_color, sizeof(env.sun_color));
  mix(&env.sun_intensity, sizeof(env.sun_intensity));
  mix(&env.time_of_day_hours, sizeof(env.time_of_day_hours));
  mix(&env.fog_density, sizeof(env.fog_density));
  mix(&env.fog_color, sizeof(env.fog_color));
  return hash;
}

float aces_tonemap(float x) {
  const float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
  return std::clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0f, 1.0f);
}

Vec3 aces_tonemap(Vec3 color) {
  return {aces_tonemap(color.x), aces_tonemap(color.y), aces_tonemap(color.z)};
}

Vec3 apply_exposure_tonemap(Vec3 hdr, float ev) {
  return aces_tonemap(hdr * std::exp2(ev));
}

float meter_exposure_ev(const std::vector<float>& luminances, float key, float ev_min,
                        float ev_max) {
  if (luminances.empty()) return ev_max;
  double log_sum = 0.0;
  for (float lum : luminances) {
    log_sum += std::log2(std::max(lum, 1e-6f));
  }
  const double avg = std::exp2(log_sum / static_cast<double>(luminances.size()));
  if (avg <= 0.0) return ev_max;
  const float ev = std::log2(key / static_cast<float>(avg));
  return std::clamp(ev, ev_min, ev_max);
}

float AutoExposureState::update(float target_ev, float dt_seconds, float rate_ev_per_second) {
  if (locked) return current_ev;
  const float max_step = std::max(0.0f, rate_ev_per_second * dt_seconds);
  const float delta = std::clamp(target_ev - current_ev, -max_step, max_step);
  current_ev += delta;
  return current_ev;
}

Vec3 bloom_threshold_extract(Vec3 color, float threshold, float soft_knee) {
  const float lum = luminance(color);
  const float knee = std::max(soft_knee * threshold, 1e-6f);
  float scale;
  if (lum <= threshold - knee) {
    scale = 0.0f;
  } else if (lum >= threshold + knee) {
    scale = 1.0f;
  } else {
    const float t = (lum - (threshold - knee)) / (2.0f * knee);
    scale = t * t * (3.0f - 2.0f * t);  // smoothstep
  }
  return color * scale;
}

HdrImage bloom_cpu(const HdrImage& hdr, const BloomSettings& settings) {
  HdrImage result;
  result.width = hdr.width;
  result.height = hdr.height;
  result.pixels.assign(hdr.pixels.size(), Vec3{0.0f, 0.0f, 0.0f});
  if (!settings.enabled || hdr.width == 0 || hdr.height == 0) return result;

  // Threshold extract at half resolution (level 0).
  HdrImage level0;
  level0.width = std::max(1u, hdr.width / 2);
  level0.height = std::max(1u, hdr.height / 2);
  level0.pixels.resize(static_cast<std::size_t>(level0.width) * level0.height);
  for (std::uint32_t y = 0; y < level0.height; ++y) {
    for (std::uint32_t x = 0; x < level0.width; ++x) {
      Vec3 sum{0.0f, 0.0f, 0.0f};
      std::uint32_t count = 0;
      for (std::uint32_t dy = 0; dy < 2; ++dy) {
        for (std::uint32_t dx = 0; dx < 2; ++dx) {
          const std::uint32_t sx = std::min(hdr.width - 1, x * 2 + dx);
          const std::uint32_t sy = std::min(hdr.height - 1, y * 2 + dy);
          sum = sum + bloom_threshold_extract(
                          hdr.pixels[static_cast<std::size_t>(sy) * hdr.width + sx],
                          settings.threshold, settings.soft_knee);
          ++count;
        }
      }
      level0.pixels[static_cast<std::size_t>(y) * level0.width + x] =
          sum * (1.0f / count);
    }
  }

  std::vector<HdrImage> pyramid;
  pyramid.push_back(std::move(level0));
  const std::uint32_t levels = std::max(1u, settings.max_mips);
  while (pyramid.size() < levels) {
    const HdrImage& last = pyramid.back();
    if (last.width == 1 && last.height == 1) break;
    pyramid.push_back(downsample_box(last));
  }

  // Tent upsample accumulate from coarsest to finest, then
  // to full resolution. Equal level weights (1/levels) keep
  // constant-field bloom at the extracted value (gate G2).
  HdrImage accum = pyramid.back();
  for (std::size_t i = pyramid.size() - 1; i-- > 0;) {
    const HdrImage& target = pyramid[i];
    HdrImage next;
    next.width = target.width;
    next.height = target.height;
    next.pixels.resize(target.pixels.size());
    for (std::uint32_t y = 0; y < target.height; ++y) {
      for (std::uint32_t x = 0; x < target.width; ++x) {
        const float u = (static_cast<float>(x) + 0.5f) / target.width;
        const float v = (static_cast<float>(y) + 0.5f) / target.height;
        next.pixels[static_cast<std::size_t>(y) * target.width + x] =
            target.pixels[static_cast<std::size_t>(y) * target.width + x] +
            sample_bilinear(accum, u, v);
      }
    }
    accum = std::move(next);
  }
  const float weight = settings.intensity / static_cast<float>(pyramid.size());
  for (std::uint32_t y = 0; y < result.height; ++y) {
    for (std::uint32_t x = 0; x < result.width; ++x) {
      const float u = (static_cast<float>(x) + 0.5f) / result.width;
      const float v = (static_cast<float>(y) + 0.5f) / result.height;
      result.pixels[static_cast<std::size_t>(y) * result.width + x] =
          sample_bilinear(accum, u, v) * weight;
    }
  }
  return result;
}

float henyey_greenstein(float cos_theta, float g) {
  const float g2 = g * g;
  const float denom = std::pow(1.0f + g2 - 2.0f * g * cos_theta, 1.5f);
  return (1.0f - g2) / (4.0f * 3.14159265358979f * std::max(denom, 1e-6f));
}

float fog_density_at(const VolumetricSettings& settings, float world_y) {
  return settings.density *
         std::exp(-settings.height_falloff * (world_y - settings.base_height));
}

VolumetricResult volumetric_march_cpu(const VolumetricSettings& settings, Vec3 ray_origin,
                                      Vec3 ray_direction, float ray_length,
                                      Vec3 sun_direction_to_light) {
  VolumetricResult result;
  if (!settings.enabled || settings.steps == 0 || ray_length <= 0.0f) return result;
  const float length = std::min(ray_length, settings.max_distance);
  const Vec3 dir = ray_direction.normalized();
  const Vec3 sun = sun_direction_to_light.normalized();
  const float cos_theta = dir.dot(sun);
  const float phase = henyey_greenstein(cos_theta, settings.anisotropy_g);
  const float step = length / static_cast<float>(settings.steps);
  float transmittance = 1.0f;
  Vec3 inscatter{0.0f, 0.0f, 0.0f};
  for (std::uint32_t i = 0; i < settings.steps; ++i) {
    const Vec3 pos = ray_origin + dir * (step * (static_cast<float>(i) + 0.5f));
    const float sigma = fog_density_at(settings, pos.y);
    const float step_transmittance = std::exp(-sigma * step);
    // Single scattering: sun light scattered toward camera.
    // Phase is normalized over the sphere; the 4*pi factor
    // converts to directional radiance gain.
    const Vec3 source = settings.fog_color *
                        (settings.sun_intensity * phase * 4.0f * 3.14159265358979f);
    inscatter = inscatter + source * (transmittance * (1.0f - step_transmittance));
    transmittance *= step_transmittance;
  }
  result.inscatter = inscatter;
  result.transmittance = transmittance;
  return result;
}

std::vector<FlareGhost> flare_ghosts_cpu(Vec2 light_uv, const FlareSettings& settings,
                                         float occlusion) {
  std::vector<FlareGhost> ghosts;
  if (!settings.enabled) return ghosts;
  const Vec2 center{0.5f, 0.5f};
  const Vec2 axis{center.x - light_uv.x, center.y - light_uv.y};
  const float occ = std::clamp(occlusion, 0.0f, 1.0f);
  for (std::uint32_t i = 1; i <= settings.ghost_count; ++i) {
    FlareGhost ghost;
    const float k = settings.ghost_spacing * static_cast<float>(i);
    ghost.position = {center.x + axis.x * k, center.y + axis.y * k};
    ghost.scale = 0.5f + 0.25f * static_cast<float>(i);
    ghost.intensity = settings.intensity * occ *
                      std::pow(0.7f, static_cast<float>(i - 1));
    ghosts.push_back(ghost);
  }
  return ghosts;
}

float light_flicker_multiplier(std::uint32_t seed, float time, float hz, float amplitude) {
  if (amplitude <= 0.0f || hz <= 0.0f) return 1.0f;
  const float phase = time * hz;
  const auto index = static_cast<std::uint32_t>(std::floor(phase));
  const float frac = phase - std::floor(phase);
  const float a = hash01(seed, index);
  const float b = hash01(seed, index + 1);
  const float noise = a + (b - a) * (frac * frac * (3.0f - 2.0f * frac));
  return 1.0f + amplitude * (2.0f * noise - 1.0f);
}

LightAnimationSample sample_light_animation(const LightAnimationTrack& track, float time) {
  LightAnimationSample sample;
  if (track.keyframes.empty()) return sample;
  float t = time;
  if (track.loop && track.duration > 0.0f) {
    t = std::fmod(t, track.duration);
    if (t < 0.0f) t += track.duration;
  }
  const auto& keys = track.keyframes;
  if (t <= keys.front().time) {
    sample.intensity = keys.front().intensity;
    sample.color = keys.front().color;
  } else if (t >= keys.back().time) {
    sample.intensity = keys.back().intensity;
    sample.color = keys.back().color;
  } else {
    for (std::size_t i = 1; i < keys.size(); ++i) {
      if (t <= keys[i].time) {
        const LightKeyframe& a = keys[i - 1];
        const LightKeyframe& b = keys[i];
        const float span = std::max(b.time - a.time, 1e-6f);
        const float f = (t - a.time) / span;
        sample.intensity = a.intensity + (b.intensity - a.intensity) * f;
        sample.color = a.color + (b.color - a.color) * f;
        break;
      }
    }
  }
  sample.intensity *= light_flicker_multiplier(track.flicker_seed, time, track.flicker_hz,
                                               track.flicker_amplitude);
  return sample;
}

}  // namespace wf::render
