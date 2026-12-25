#include "weftforge/render/temporal.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "weftforge/core/sha256.h"

namespace wf::render {
namespace {

bool finite(float v) { return std::isfinite(v); }

// Bilinear sample with clamp-to-edge. uv in [0,1] space.
void sample_bilinear(const TemporalImage& image, float u, float v, float out[4]) {
  const float fx = std::clamp(u * static_cast<float>(image.width) - 0.5f, 0.0f,
                              static_cast<float>(image.width - 1));
  const float fy = std::clamp(v * static_cast<float>(image.height) - 0.5f, 0.0f,
                              static_cast<float>(image.height - 1));
  const std::uint32_t x0 = static_cast<std::uint32_t>(fx);
  const std::uint32_t y0 = static_cast<std::uint32_t>(fy);
  const std::uint32_t x1 = std::min(x0 + 1, image.width - 1);
  const std::uint32_t y1 = std::min(y0 + 1, image.height - 1);
  const float tx = fx - static_cast<float>(x0);
  const float ty = fy - static_cast<float>(y0);
  const float* p00 = image.pixel(x0, y0);
  const float* p10 = image.pixel(x1, y0);
  const float* p01 = image.pixel(x0, y1);
  const float* p11 = image.pixel(x1, y1);
  for (int c = 0; c < 4; ++c) {
    const float top = p00[c] + (p10[c] - p00[c]) * tx;
    const float bottom = p01[c] + (p11[c] - p01[c]) * tx;
    out[c] = top + (bottom - top) * ty;
  }
}

float sample_depth_bilinear(const std::vector<float>& depth, std::uint32_t width,
                            std::uint32_t height, float u, float v) {
  const float fx = std::clamp(u * static_cast<float>(width) - 0.5f, 0.0f,
                              static_cast<float>(width - 1));
  const float fy = std::clamp(v * static_cast<float>(height) - 0.5f, 0.0f,
                              static_cast<float>(height - 1));
  const std::uint32_t x0 = static_cast<std::uint32_t>(fx);
  const std::uint32_t y0 = static_cast<std::uint32_t>(fy);
  const std::uint32_t x1 = std::min(x0 + 1, width - 1);
  const std::uint32_t y1 = std::min(y0 + 1, height - 1);
  const float tx = fx - static_cast<float>(x0);
  const float ty = fy - static_cast<float>(y0);
  auto at = [&](std::uint32_t x, std::uint32_t y) {
    return depth[static_cast<std::size_t>(y) * width + x];
  };
  const float top = at(x0, y0) + (at(x1, y0) - at(x0, y0)) * tx;
  const float bottom = at(x0, y1) + (at(x1, y1) - at(x0, y1)) * tx;
  return top + (bottom - top) * ty;
}

Status require_common(const TemporalInputs& inputs, const char* backend) {
  if (inputs.frame == nullptr) {
    return make_error(ErrorCode::Unavailable,
                       std::string(backend) + ": frame context missing");
  }
  if (inputs.current_color == nullptr) {
    return make_error(ErrorCode::Unavailable,
                       std::string(backend) + ": current color missing");
  }
  const TemporalImage& current = *inputs.current_color;
  if (current.width == 0 || current.height == 0 ||
      current.rgba.size() != static_cast<std::size_t>(current.width) * current.height * 4) {
    return make_error(ErrorCode::InvalidArgument,
                       std::string(backend) + ": current color dimensions inconsistent");
  }
  if (current.width != inputs.frame->render_width ||
      current.height != inputs.frame->render_height) {
    return make_error(ErrorCode::InvalidArgument,
                       std::string(backend) + ": current color size != frame render size");
  }
  return Status{};
}

bool history_usable(const TemporalInputs& inputs) {
  return inputs.reset_reason == HistoryResetReason::None &&
         inputs.history_color != nullptr && inputs.frame->color_history_available;
}

// Depth-disocclusion test shared by TR/RR: the history
// surface reprojected to this pixel must sit at (nearly)
// the same depth as the current surface; a large
// disagreement means the current pixel shows a surface
// the history frame did not (disocclusion) or vice versa.
bool depth_disoccluded(float current_depth, float history_depth, float relative,
                       float absolute) {
  if (!finite(current_depth) || !finite(history_depth)) return true;
  const float tolerance = relative * std::max(current_depth, 0.0f) + absolute;
  return std::fabs(history_depth - current_depth) > tolerance;
}

void hash_image(Sha256Hasher& hasher, const TemporalImage* image) {
  if (image == nullptr) {
    const std::uint8_t absent = 0;
    hasher.update(&absent, 1);
    return;
  }
  const std::uint8_t present = 1;
  hasher.update(&present, 1);
  hasher.update(&image->width, sizeof(image->width));
  hasher.update(&image->height, sizeof(image->height));
  if (!image->rgba.empty()) {
    hasher.update(image->rgba.data(), image->rgba.size() * sizeof(float));
  }
}

}  // namespace

bool project_world_to_uv(const Mat4& view_proj, const Vec3& world, float& out_u, float& out_v) {
  const float x = world.x;
  const float y = world.y;
  const float z = world.z;
  const float clip_x = view_proj.m[0] * x + view_proj.m[4] * y + view_proj.m[8] * z + view_proj.m[12];
  const float clip_y = view_proj.m[1] * x + view_proj.m[5] * y + view_proj.m[9] * z + view_proj.m[13];
  const float clip_w =
      view_proj.m[3] * x + view_proj.m[7] * y + view_proj.m[11] * z + view_proj.m[15];
  if (!finite(clip_x) || !finite(clip_y) || !finite(clip_w) || clip_w <= 0.0f) {
    return false;
  }
  const float ndc_x = clip_x / clip_w;
  const float ndc_y = clip_y / clip_w;
  out_u = ndc_x * 0.5f + 0.5f;
  out_v = ndc_y * 0.5f + 0.5f;  // Vulkan NDC y down
  return finite(out_u) && finite(out_v);
}

Result<MotionField> compute_motion_field_cpu(const MotionProbeInput& input) {
  const std::size_t count = static_cast<std::size_t>(input.width) * input.height;
  if (input.width == 0 || input.height == 0 || input.world_positions.size() != count ||
      input.previous_world_positions.size() != count || input.covered.size() != count) {
    return make_error(ErrorCode::InvalidArgument,
                       "compute_motion_field_cpu: input dimensions inconsistent");
  }
  MotionField field;
  field.width = input.width;
  field.height = input.height;
  field.pixels.resize(count);
  for (std::uint32_t y = 0; y < input.height; ++y) {
    for (std::uint32_t x = 0; x < input.width; ++x) {
      const std::size_t i = static_cast<std::size_t>(y) * input.width + x;
      MotionVector& out = field.pixels[i];
      if (!input.covered[i]) continue;
      float cur_u = 0.0f;
      float cur_v = 0.0f;
      float prev_u = 0.0f;
      float prev_v = 0.0f;
      if (!project_world_to_uv(input.view_proj, input.world_positions[i], cur_u, cur_v)) {
        continue;
      }
      if (!project_world_to_uv(input.previous_view_proj, input.previous_world_positions[i],
                               prev_u, prev_v)) {
        continue;
      }
      cur_u += input.jitter_uv.x;
      cur_v += input.jitter_uv.y;
      prev_u += input.previous_jitter_uv.x;
      prev_v += input.previous_jitter_uv.y;
      // The rasterized pixel center is the authoritative
      // current UV (the surface point projects to it up to
      // rasterization rounding); use the projected value so
      // probes measure the projection itself.
      out.dx_uv = prev_u - cur_u;
      out.dy_uv = prev_v - cur_v;
      out.valid = finite(out.dx_uv) && finite(out.dy_uv);
      if (!out.valid) {
        out.dx_uv = kMotionInvalid;
        out.dy_uv = kMotionInvalid;
      }
    }
  }
  return field;
}

const char* history_reset_reason_name(HistoryResetReason reason) {
  switch (reason) {
    case HistoryResetReason::None: return "none";
    case HistoryResetReason::FirstFrame: return "first-frame";
    case HistoryResetReason::CameraCut: return "camera-cut";
    case HistoryResetReason::ResolutionChange: return "resolution-change";
    case HistoryResetReason::TierChange: return "tier-change";
    case HistoryResetReason::ProjectionChange: return "projection-change";
    case HistoryResetReason::HistoryMissing: return "history-missing";
    case HistoryResetReason::CapabilityMissing: return "capability-missing";
  }
  return "unknown";
}

HistoryResetReason TemporalHistoryState::evaluate(const TemporalFrameContext& frame) const {
  if (!frame.motion_vectors_available || !frame.depth_available) {
    return HistoryResetReason::CapabilityMissing;
  }
  if (frame.camera_cut) return HistoryResetReason::CameraCut;
  if (!has_history_) {
    return frame.frame_index == 0 ? HistoryResetReason::FirstFrame
                                  : HistoryResetReason::HistoryMissing;
  }
  if (!frame.color_history_available) return HistoryResetReason::HistoryMissing;
  if (frame.render_width != render_width_ || frame.render_height != render_height_) {
    return HistoryResetReason::ResolutionChange;
  }
  if (frame.tier != tier_) return HistoryResetReason::TierChange;
  for (int i = 0; i < 16; ++i) {
    if (std::fabs(frame.projection.m[i] - projection_.m[i]) > 1e-6f) {
      return HistoryResetReason::ProjectionChange;
    }
  }
  return HistoryResetReason::None;
}

void TemporalHistoryState::commit(const TemporalFrameContext& frame) {
  has_history_ = true;
  render_width_ = frame.render_width;
  render_height_ = frame.render_height;
  tier_ = frame.tier;
  projection_ = frame.projection;
}

TemporalReplayRecord make_replay_record(const TemporalBackendInfo& info,
                                        const TemporalInputs& inputs,
                                        const TemporalOutput& output) {
  TemporalReplayRecord record;
  record.backend = info.name;
  record.frame_index = inputs.frame != nullptr ? inputs.frame->frame_index : 0;
  record.reset_reason = inputs.reset_reason;
  record.output_width = output.color.width;
  record.output_height = output.color.height;
  record.history_used = output.history_used;
  record.accepted_pixels = output.accepted_pixels;
  record.rejected_pixels = output.rejected_pixels;
  Sha256Hasher input_hasher;
  hash_image(input_hasher, inputs.current_color);
  hash_image(input_hasher, inputs.history_color);
  if (inputs.motion != nullptr) {
    input_hasher.update(&inputs.motion->width, sizeof(inputs.motion->width));
    input_hasher.update(&inputs.motion->height, sizeof(inputs.motion->height));
    for (const MotionVector& m : inputs.motion->pixels) {
      input_hasher.update(&m.dx_uv, sizeof(m.dx_uv));
      input_hasher.update(&m.dy_uv, sizeof(m.dy_uv));
      const std::uint8_t valid = m.valid ? 1 : 0;
      input_hasher.update(&valid, 1);
    }
  }
  const Sha256Digest input_digest = input_hasher.finish();
  std::memcpy(record.input_hash.data(), input_digest.bytes, 32);
  Sha256Hasher output_hasher;
  hash_image(output_hasher, &output.color);
  const Sha256Digest output_digest = output_hasher.finish();
  std::memcpy(record.output_hash.data(), output_digest.bytes, 32);
  return record;
}

// ---------------------------------------------------------------------------
// TemporalReconstruction
// ---------------------------------------------------------------------------

TemporalBackendInfo TemporalReconstructionBackend::info() const {
  TemporalBackendInfo info;
  info.kind = TemporalBackendKind::TemporalReconstruction;
  info.name = "weft-temporal-reconstruction-cpu";
  info.available = true;
  return info;
}

Result<TemporalOutput> TemporalReconstructionBackend::execute(const TemporalInputs& inputs) {
  if (Status status = require_common(inputs, "temporal-reconstruction"); !status) {
    return status.error();
  }
  if (inputs.motion == nullptr || !inputs.frame->motion_vectors_available) {
    return make_error(ErrorCode::Unavailable,
                       "temporal-reconstruction: motion vectors unavailable");
  }
  if (inputs.current_depth == nullptr || !inputs.frame->depth_available) {
    return make_error(ErrorCode::Unavailable,
                       "temporal-reconstruction: current depth unavailable");
  }
  const TemporalImage& current = *inputs.current_color;
  const MotionField& motion = *inputs.motion;
  if (motion.width != current.width || motion.height != current.height ||
      motion.pixels.size() != static_cast<std::size_t>(current.width) * current.height ||
      inputs.current_depth->size() !=
          static_cast<std::size_t>(current.width) * current.height) {
    return make_error(ErrorCode::InvalidArgument,
                       "temporal-reconstruction: motion/depth dimensions inconsistent");
  }
  const bool use_history = history_usable(inputs);
  if (use_history && inputs.history_depth == nullptr) {
    return make_error(ErrorCode::Unavailable,
                       "temporal-reconstruction: history depth unavailable");
  }
  if (use_history &&
      (inputs.history_color->width != current.width ||
       inputs.history_color->height != current.height ||
       inputs.history_depth->size() !=
           static_cast<std::size_t>(current.width) * current.height)) {
    return make_error(ErrorCode::InvalidArgument,
                       "temporal-reconstruction: history dimensions inconsistent");
  }

  TemporalOutput output;
  output.color.width = current.width;
  output.color.height = current.height;
  output.color.rgba = current.rgba;
  output.history_used = use_history;
  if (!use_history) return output;

  const float weight = std::clamp(params_.history_weight_cap, 0.0f, 1.0f);
  for (std::uint32_t y = 0; y < current.height; ++y) {
    for (std::uint32_t x = 0; x < current.width; ++x) {
      const MotionVector& m = motion.at(x, y);
      if (!m.valid) {
        ++output.rejected_pixels;
        continue;
      }
      const float cur_u = (static_cast<float>(x) + 0.5f) / static_cast<float>(current.width);
      const float cur_v = (static_cast<float>(y) + 0.5f) / static_cast<float>(current.height);
      const float prev_u = cur_u + m.dx_uv;
      const float prev_v = cur_v + m.dy_uv;
      if (prev_u < 0.0f || prev_u > 1.0f || prev_v < 0.0f || prev_v > 1.0f) {
        ++output.rejected_pixels;
        continue;
      }
      const float current_depth =
          (*inputs.current_depth)[static_cast<std::size_t>(y) * current.width + x];
      const float history_depth = sample_depth_bilinear(
          *inputs.history_depth, current.width, current.height, prev_u, prev_v);
      if (depth_disoccluded(current_depth, history_depth, params_.depth_reject_relative,
                            params_.depth_reject_absolute)) {
        ++output.rejected_pixels;
        continue;
      }
      float history_sample[4];
      sample_bilinear(*inputs.history_color, prev_u, prev_v, history_sample);
      // 3x3 neighborhood clamp: history may not leave the
      // current frame's local color range (ghosting bound).
      float lo[4] = {1e30f, 1e30f, 1e30f, 1e30f};
      float hi[4] = {-1e30f, -1e30f, -1e30f, -1e30f};
      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          const std::uint32_t nx = static_cast<std::uint32_t>(
              std::clamp(static_cast<int>(x) + dx, 0, static_cast<int>(current.width) - 1));
          const std::uint32_t ny = static_cast<std::uint32_t>(
              std::clamp(static_cast<int>(y) + dy, 0, static_cast<int>(current.height) - 1));
          const float* p = current.pixel(nx, ny);
          for (int c = 0; c < 4; ++c) {
            lo[c] = std::min(lo[c], p[c]);
            hi[c] = std::max(hi[c], p[c]);
          }
        }
      }
      float* out = output.color.pixel(x, y);
      const float* cur = current.pixel(x, y);
      for (int c = 0; c < 4; ++c) {
        const float clamped = std::clamp(history_sample[c], lo[c], hi[c]);
        out[c] = cur[c] + (clamped - cur[c]) * weight;
      }
      ++output.accepted_pixels;
    }
  }
  return output;
}

// ---------------------------------------------------------------------------
// SuperResolution
// ---------------------------------------------------------------------------

TemporalBackendInfo SuperResolutionBackend::info() const {
  TemporalBackendInfo info;
  info.kind = TemporalBackendKind::SuperResolution;
  info.name = "weft-super-resolution-cpu";
  info.available = true;
  return info;
}

namespace {

float catmull_rom_weight(float t) {
  const float at = std::fabs(t);
  if (at < 1.0f) return 1.5f * at * at * at - 2.5f * at * at + 1.0f;
  if (at < 2.0f) return -0.5f * at * at * at + 2.5f * at * at - 4.0f * at + 2.0f;
  return 0.0f;
}

void sample_catmull_rom(const TemporalImage& image, float u, float v, float out[4]) {
  const float fx = u * static_cast<float>(image.width) - 0.5f;
  const float fy = v * static_cast<float>(image.height) - 0.5f;
  const int base_x = static_cast<int>(std::floor(fx));
  const int base_y = static_cast<int>(std::floor(fy));
  float accum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
  float weight_sum = 0.0f;
  for (int j = -1; j <= 2; ++j) {
    const float wy = catmull_rom_weight(fy - static_cast<float>(base_y + j));
    const std::uint32_t sy = static_cast<std::uint32_t>(
        std::clamp(base_y + j, 0, static_cast<int>(image.height) - 1));
    for (int i = -1; i <= 2; ++i) {
      const float wx = catmull_rom_weight(fx - static_cast<float>(base_x + i));
      const std::uint32_t sx = static_cast<std::uint32_t>(
          std::clamp(base_x + i, 0, static_cast<int>(image.width) - 1));
      const float w = wx * wy;
      const float* p = image.pixel(sx, sy);
      for (int c = 0; c < 4; ++c) accum[c] += p[c] * w;
      weight_sum += w;
    }
  }
  const float inv = weight_sum != 0.0f ? 1.0f / weight_sum : 0.0f;
  for (int c = 0; c < 4; ++c) out[c] = accum[c] * inv;
}

}  // namespace

Result<TemporalOutput> SuperResolutionBackend::execute(const TemporalInputs& inputs) {
  if (Status status = require_common(inputs, "super-resolution"); !status) {
    return status.error();
  }
  const TemporalImage& current = *inputs.current_color;
  const std::uint32_t out_w = inputs.frame->output_width;
  const std::uint32_t out_h = inputs.frame->output_height;
  if (out_w == 0 || out_h == 0) {
    return make_error(ErrorCode::InvalidArgument,
                       "super-resolution: frame output size is zero");
  }
  TemporalOutput output;
  output.color.width = out_w;
  output.color.height = out_h;
  output.color.rgba.assign(static_cast<std::size_t>(out_w) * out_h * 4, 0.0f);

  // Spatial reconstruction (always runs).
  for (std::uint32_t y = 0; y < out_h; ++y) {
    for (std::uint32_t x = 0; x < out_w; ++x) {
      const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(out_w);
      const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(out_h);
      sample_catmull_rom(current, u, v, output.color.pixel(x, y));
    }
  }
  if (params_.sharpen > 0.0f) {
    TemporalImage spatial = output.color;
    for (std::uint32_t y = 0; y < out_h; ++y) {
      for (std::uint32_t x = 0; x < out_w; ++x) {
        float* out = output.color.pixel(x, y);
        for (int c = 0; c < 3; ++c) {
          float neighbor_sum = 0.0f;
          int neighbors = 0;
          const int offsets[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
          for (const auto& offset : offsets) {
            const int nx = static_cast<int>(x) + offset[0];
            const int ny = static_cast<int>(y) + offset[1];
            if (nx < 0 || ny < 0 || nx >= static_cast<int>(out_w) ||
                ny >= static_cast<int>(out_h)) {
              continue;
            }
            neighbor_sum += spatial.pixel(static_cast<std::uint32_t>(nx),
                                          static_cast<std::uint32_t>(ny))[c];
            ++neighbors;
          }
          const float blur = neighbors > 0 ? neighbor_sum / static_cast<float>(neighbors)
                                           : spatial.pixel(x, y)[c];
          out[c] = spatial.pixel(x, y)[c] +
                   (spatial.pixel(x, y)[c] - blur) * params_.sharpen;
        }
      }
    }
  }

  // Temporal accumulation: history lives at output
  // resolution; motion is render-resolution but expressed
  // in UV units, so it applies unchanged.
  const bool use_history = history_usable(inputs) && inputs.motion != nullptr &&
                           inputs.frame->motion_vectors_available &&
                           inputs.history_color->width == out_w &&
                           inputs.history_color->height == out_h &&
                           inputs.motion->width == current.width &&
                           inputs.motion->height == current.height;
  output.history_used = use_history;
  if (!use_history) return output;

  const float weight = std::clamp(params_.history_weight_cap, 0.0f, 1.0f);
  for (std::uint32_t y = 0; y < out_h; ++y) {
    for (std::uint32_t x = 0; x < out_w; ++x) {
      const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(out_w);
      const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(out_h);
      const std::uint32_t mx = std::min(
          static_cast<std::uint32_t>(u * static_cast<float>(current.width)), current.width - 1);
      const std::uint32_t my = std::min(
          static_cast<std::uint32_t>(v * static_cast<float>(current.height)), current.height - 1);
      const MotionVector& m = inputs.motion->at(mx, my);
      if (!m.valid) {
        ++output.rejected_pixels;
        continue;
      }
      const float prev_u = u + m.dx_uv;
      const float prev_v = v + m.dy_uv;
      if (prev_u < 0.0f || prev_u > 1.0f || prev_v < 0.0f || prev_v > 1.0f) {
        ++output.rejected_pixels;
        continue;
      }
      float history_sample[4];
      sample_bilinear(*inputs.history_color, prev_u, prev_v, history_sample);
      float* out = output.color.pixel(x, y);
      for (int c = 0; c < 4; ++c) {
        out[c] = out[c] + (history_sample[c] - out[c]) * weight;
      }
      ++output.accepted_pixels;
    }
  }
  return output;
}

// ---------------------------------------------------------------------------
// FrameGeneration
// ---------------------------------------------------------------------------

TemporalBackendInfo FrameGenerationBackend::info() const {
  TemporalBackendInfo info;
  info.kind = TemporalBackendKind::FrameGeneration;
  info.name = "weft-frame-generation-cpu";
  info.available = true;
  return info;
}

Result<TemporalOutput> FrameGenerationBackend::execute(const TemporalInputs& inputs) {
  if (Status status = require_common(inputs, "frame-generation"); !status) {
    return status.error();
  }
  if (inputs.history_color == nullptr || !inputs.frame->color_history_available) {
    return make_error(ErrorCode::Unavailable,
                       "frame-generation: previous frame missing");
  }
  if (inputs.motion == nullptr || !inputs.frame->motion_vectors_available) {
    return make_error(ErrorCode::Unavailable,
                       "frame-generation: motion vectors unavailable");
  }
  const TemporalImage& current = *inputs.current_color;
  const TemporalImage& previous = *inputs.history_color;
  const MotionField& motion = *inputs.motion;
  if (previous.width != current.width || previous.height != current.height ||
      motion.width != current.width || motion.height != current.height ||
      motion.pixels.size() != static_cast<std::size_t>(current.width) * current.height) {
    return make_error(ErrorCode::InvalidArgument,
                       "frame-generation: input dimensions inconsistent");
  }
  if (inputs.reset_reason != HistoryResetReason::None) {
    // A reset (cut/resolution/tier/projection change)
    // means no valid midpoint exists; generating one
    // would fabricate a frame across the discontinuity.
    return make_error(ErrorCode::Unavailable,
                       std::string("frame-generation: history reset (") +
                           history_reset_reason_name(inputs.reset_reason) + ")");
  }
  const bool depth_check = inputs.current_depth != nullptr &&
                           inputs.history_depth != nullptr &&
                           inputs.current_depth->size() ==
                               static_cast<std::size_t>(current.width) * current.height &&
                           inputs.history_depth->size() ==
                               static_cast<std::size_t>(current.width) * current.height;

  TemporalOutput output;
  output.color.width = current.width;
  output.color.height = current.height;
  output.color.rgba.assign(current.rgba.size(), 0.0f);
  output.history_used = true;
  output.temporal_position = 0.5f;
  for (std::uint32_t y = 0; y < current.height; ++y) {
    for (std::uint32_t x = 0; x < current.width; ++x) {
      float* out = output.color.pixel(x, y);
      const float* cur = current.pixel(x, y);
      const MotionVector& m = motion.at(x, y);
      if (!m.valid) {
        for (int c = 0; c < 4; ++c) out[c] = cur[c];
        ++output.rejected_pixels;
        continue;
      }
      const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(current.width);
      const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(current.height);
      // Midpoint: the surface at this pixel sat half a
      // motion step toward its previous position.
      const float prev_u = u + 0.5f * m.dx_uv;
      const float prev_v = v + 0.5f * m.dy_uv;
      const float cur_u = u - 0.5f * m.dx_uv;
      const float cur_v = v - 0.5f * m.dy_uv;
      bool disoccluded = prev_u < 0.0f || prev_u > 1.0f || prev_v < 0.0f || prev_v > 1.0f ||
                         cur_u < 0.0f || cur_u > 1.0f || cur_v < 0.0f || cur_v > 1.0f;
      if (!disoccluded && depth_check) {
        const float current_depth =
            (*inputs.current_depth)[static_cast<std::size_t>(y) * current.width + x];
        const float history_depth = sample_depth_bilinear(
            *inputs.history_depth, current.width, current.height, u + m.dx_uv, v + m.dy_uv);
        disoccluded = depth_disoccluded(current_depth, history_depth, 0.05f, 0.02f);
      }
      if (disoccluded) {
        for (int c = 0; c < 4; ++c) out[c] = cur[c];
        ++output.rejected_pixels;
        continue;
      }
      float from_previous[4];
      float from_current[4];
      sample_bilinear(previous, prev_u, prev_v, from_previous);
      sample_bilinear(current, cur_u, cur_v, from_current);
      for (int c = 0; c < 4; ++c) {
        out[c] = 0.5f * (from_previous[c] + from_current[c]);
      }
      ++output.accepted_pixels;
    }
  }
  return output;
}

// ---------------------------------------------------------------------------
// RayReconstruction
// ---------------------------------------------------------------------------

TemporalBackendInfo RayReconstructionBackend::info() const {
  TemporalBackendInfo info;
  info.kind = TemporalBackendKind::RayReconstruction;
  info.name = "weft-ray-reconstruction-cpu";
  info.available = rt_available_;
  if (!rt_available_) {
    info.unavailable_reason = "ray-traced input path not available (RT probe-only)";
  }
  return info;
}

Result<TemporalOutput> RayReconstructionBackend::execute(const TemporalInputs& inputs) {
  if (!rt_available_) {
    return make_error(ErrorCode::Unavailable,
                       "ray-reconstruction: ray-traced input path not available");
  }
  if (Status status = require_common(inputs, "ray-reconstruction"); !status) {
    return status.error();
  }
  if (inputs.motion == nullptr || !inputs.frame->motion_vectors_available) {
    return make_error(ErrorCode::Unavailable,
                       "ray-reconstruction: motion vectors unavailable");
  }
  if (inputs.current_depth == nullptr || !inputs.frame->depth_available) {
    return make_error(ErrorCode::Unavailable,
                       "ray-reconstruction: current depth unavailable");
  }
  const TemporalImage& current = *inputs.current_color;
  const MotionField& motion = *inputs.motion;
  if (motion.width != current.width || motion.height != current.height ||
      motion.pixels.size() != static_cast<std::size_t>(current.width) * current.height ||
      inputs.current_depth->size() !=
          static_cast<std::size_t>(current.width) * current.height) {
    return make_error(ErrorCode::InvalidArgument,
                       "ray-reconstruction: motion/depth dimensions inconsistent");
  }
  const bool use_history = history_usable(inputs);
  if (use_history && inputs.history_depth == nullptr) {
    return make_error(ErrorCode::Unavailable,
                       "ray-reconstruction: history depth unavailable");
  }

  TemporalOutput output;
  output.color.width = current.width;
  output.color.height = current.height;
  output.color.rgba.assign(current.rgba.size(), 0.0f);
  output.history_used = use_history;
  const float weight = std::clamp(params_.history_weight_cap, 0.0f, 1.0f);
  for (std::uint32_t y = 0; y < current.height; ++y) {
    for (std::uint32_t x = 0; x < current.width; ++x) {
      float* out = output.color.pixel(x, y);
      const float current_depth =
          (*inputs.current_depth)[static_cast<std::size_t>(y) * current.width + x];
      // Depth-guided bilateral filter over the current
      // frame's 3x3 neighborhood (spatial denoise leg).
      float accum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
      float weight_sum = 0.0f;
      for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
          const int nx = static_cast<int>(x) + dx;
          const int ny = static_cast<int>(y) + dy;
          if (nx < 0 || ny < 0 || nx >= static_cast<int>(current.width) ||
              ny >= static_cast<int>(current.height)) {
            continue;
          }
          const float neighbor_depth =
              (*inputs.current_depth)[static_cast<std::size_t>(ny) * current.width + nx];
          const float range = std::fabs(neighbor_depth - current_depth) /
                              (params_.depth_sigma * std::max(current_depth, 1e-3f) + 1e-6f);
          const float spatial = (dx == 0 && dy == 0) ? 1.0f : 0.5f;
          const float w = spatial * std::exp(-range * range);
          const float* p = current.pixel(static_cast<std::uint32_t>(nx),
                                         static_cast<std::uint32_t>(ny));
          for (int c = 0; c < 4; ++c) accum[c] += p[c] * w;
          weight_sum += w;
        }
      }
      float filtered[4];
      const float inv = weight_sum > 0.0f ? 1.0f / weight_sum : 0.0f;
      for (int c = 0; c < 4; ++c) filtered[c] = accum[c] * inv;
      if (!use_history) {
        for (int c = 0; c < 4; ++c) out[c] = filtered[c];
        continue;
      }
      const MotionVector& m = motion.at(x, y);
      if (!m.valid) {
        for (int c = 0; c < 4; ++c) out[c] = filtered[c];
        ++output.rejected_pixels;
        continue;
      }
      const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(current.width);
      const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(current.height);
      const float prev_u = u + m.dx_uv;
      const float prev_v = v + m.dy_uv;
      if (prev_u < 0.0f || prev_u > 1.0f || prev_v < 0.0f || prev_v > 1.0f) {
        for (int c = 0; c < 4; ++c) out[c] = filtered[c];
        ++output.rejected_pixels;
        continue;
      }
      const float history_depth = sample_depth_bilinear(
          *inputs.history_depth, current.width, current.height, prev_u, prev_v);
      if (depth_disoccluded(current_depth, history_depth, 0.05f, 0.02f)) {
        for (int c = 0; c < 4; ++c) out[c] = filtered[c];
        ++output.rejected_pixels;
        continue;
      }
      float history_sample[4];
      sample_bilinear(*inputs.history_color, prev_u, prev_v, history_sample);
      for (int c = 0; c < 4; ++c) {
        out[c] = filtered[c] + (history_sample[c] - filtered[c]) * weight;
      }
      ++output.accepted_pixels;
    }
  }
  return output;
}

}  // namespace wf::render
