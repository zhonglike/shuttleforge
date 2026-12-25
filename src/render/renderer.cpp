#include "weftforge/render/renderer.h"

#include <cmath>
#include <cstring>

#include "weftforge/build_info.h"
#include "weftforge/render/color.h"
#include "weftforge/render/mipmaps.h"
#include "weftforge/shaders_embedded.h"

namespace wf {
namespace {

struct FrameUniforms {
  Mat4 view_proj;
  Mat4 light_view_proj;
  Vec4 camera_position;
  Vec4 dir_light_direction;
  Vec4 dir_light_color;
  Vec4 point_light_position;
  Vec4 point_light_color;
};
static_assert(sizeof(FrameUniforms) == 208, "FrameUniforms must match GLSL std140 layout");

struct MaterialUniforms {
  Vec4 base_color_factor;
  Vec4 emissive_factor;
  float metallic_factor;
  float roughness_factor;
  std::uint32_t flags;
  float pad;
};
static_assert(sizeof(MaterialUniforms) == 48, "MaterialUniforms must match GLSL std140 layout");

struct PushConstants {
  Mat4 model;
  Mat4 normal_matrix;
};
static_assert(sizeof(PushConstants) == 128, "PushConstants must be 128 bytes");

bool is_bgra_format(rhi::Format format) {
  return format == rhi::Format::B8G8R8A8_UNORM || format == rhi::Format::B8G8R8A8_SRGB;
}

Mat4 light_view_proj(const Scene& scene) {
  const Vec3 center{(scene.bounds_min.x + scene.bounds_max.x) * 0.5f,
                    (scene.bounds_min.y + scene.bounds_max.y) * 0.5f,
                    (scene.bounds_min.z + scene.bounds_max.z) * 0.5f};
  const float radius = std::max((scene.bounds_max - scene.bounds_min).length() * 0.5f, 0.5f);
  const Vec3 dir = scene.directional_light.direction_to_light.normalized();
  const Vec3 eye = center + dir * (radius * 2.5f);
  const Mat4 view = Mat4::look_at(eye, center, {0.0f, 1.0f, 0.0f});
  const Mat4 proj = Mat4::orthographic(-radius, radius, -radius, radius, 0.1f, radius * 6.0f);
  return proj * view;
}

}  // namespace

Result<rhi::ImageHandle> upload_image(rhi::Device& device, const std::uint8_t* rgba,
                                      std::uint32_t width, std::uint32_t height,
                                      rhi::Format format, bool generate_mips, bool normal_map) {
  const std::vector<MipLevel> chain =
      !generate_mips ? std::vector<MipLevel>{}
                     : normal_map ? generate_normal_mip_chain(rgba, width, height)
                                  : generate_mip_chain(rgba, width, height, format);
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = format;
  desc.usage = rhi::ImageUsage::Sampled | rhi::ImageUsage::TransferDst;
  desc.mip_levels = generate_mips ? static_cast<std::uint32_t>(chain.size()) : 1;
  auto image = device.create_image(desc);
  if (!image.ok()) {
    return image.error();
  }
  std::uint64_t size = static_cast<std::uint64_t>(width) * height * 4;
  if (generate_mips) {
    size = 0;
    for (const MipLevel& level : chain) {
      size += level.rgba.size();
    }
  }
  rhi::BufferDesc staging_desc;
  staging_desc.size = size;
  staging_desc.usage = rhi::BufferUsage::TransferSrc;
  staging_desc.host_visible = true;
  auto staging = device.create_buffer(staging_desc, generate_mips ? nullptr : rgba);
  if (!staging.ok()) {
    device.destroy_image(image.value());
    return staging.error();
  }
  if (generate_mips) {
    std::uint64_t offset = 0;
    for (const MipLevel& level : chain) {
      const Status written =
          device.write_buffer(staging.value(), offset, level.rgba.data(), level.rgba.size());
      if (!written.ok()) {
        device.destroy_buffer(staging.value());
        device.destroy_image(image.value());
        return written.error();
      }
      offset += level.rgba.size();
    }
  }
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) {
    device.destroy_buffer(staging.value());
    device.destroy_image(image.value());
    return cmd.error();
  }
  cmd.value()->begin();
  cmd.value()->barrier_image(image.value(), rhi::ImageLayout::Undefined, rhi::ImageLayout::TransferDst);
  if (generate_mips) {
    std::uint64_t offset = 0;
    for (std::uint32_t level = 0; level < chain.size(); ++level) {
      cmd.value()->copy_buffer_to_image_mip(staging.value(), offset, image.value(), level,
                                            chain[level].width, chain[level].height);
      offset += chain[level].rgba.size();
    }
  } else {
    cmd.value()->copy_buffer_to_image(staging.value(), image.value(), width, height);
  }
  cmd.value()->barrier_image(image.value(), rhi::ImageLayout::TransferDst,
                             rhi::ImageLayout::ShaderReadOnly);
  cmd.value()->end();
  const Status submitted = device.submit_and_wait(*cmd.value());
  device.destroy_buffer(staging.value());
  if (!submitted.ok()) {
    device.destroy_image(image.value());
    return submitted.error();
  }
  return image.value();
}

Status Renderer::upload_texture(rhi::Device& device, const std::uint8_t pixel[4],
                                rhi::Format format, rhi::ImageHandle& out) {
  auto image = upload_image(device, pixel, 1, 1, format);
  if (!image.ok()) {
    return image.error();
  }
  out = image.value();
  return ok_status();
}

Status Renderer::init(rhi::Device& device, rhi::Format color_format) {
  color_format_ = color_format;

  auto make_shader = [&device](const shaders::ShaderBlob& blob) {
    return device.create_shader_module(blob.words, blob.word_count);
  };
  auto pbr_vs = make_shader(shaders::kShader_pbr_vert);
  if (!pbr_vs.ok()) return pbr_vs.error();
  pbr_vs_ = pbr_vs.value();
  auto pbr_fs = make_shader(shaders::kShader_pbr_frag);
  if (!pbr_fs.ok()) return pbr_fs.error();
  pbr_fs_ = pbr_fs.value();
  auto shadow_vs = make_shader(shaders::kShader_shadow_vert);
  if (!shadow_vs.ok()) return shadow_vs.error();
  shadow_vs_ = shadow_vs.value();
  auto shadow_fs = make_shader(shaders::kShader_shadow_frag);
  if (!shadow_fs.ok()) return shadow_fs.error();
  shadow_fs_ = shadow_fs.value();

  const std::vector<rhi::VertexBinding> vertex_bindings = {
      {48,
       {{0, rhi::Format::R32G32B32_SFLOAT, 0},
        {1, rhi::Format::R32G32B32_SFLOAT, 12},
        {2, rhi::Format::R32G32_SFLOAT, 24},
        {3, rhi::Format::R32G32B32A32_SFLOAT, 32}}}};
  const std::vector<rhi::DescriptorBinding> descriptors = {
      {0, rhi::DescriptorType::UniformBuffer, rhi::kStageVertex | rhi::kStageFragment},
      {1, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {2, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {3, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {4, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {5, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {6, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {7, rhi::DescriptorType::UniformBuffer, rhi::kStageFragment},
  };

  rhi::PipelineDesc pbr_desc;
  pbr_desc.vertex_shader = pbr_vs_;
  pbr_desc.fragment_shader = pbr_fs_;
  pbr_desc.vertex_bindings = vertex_bindings;
  pbr_desc.descriptors = descriptors;
  pbr_desc.color_format = color_format_;
  pbr_desc.depth_format = rhi::Format::D32_SFLOAT;
  pbr_desc.push_constant_size = sizeof(PushConstants);
  pbr_desc.push_constant_stages = rhi::kStageVertex;
  auto pbr_pipeline = device.create_pipeline(pbr_desc);
  if (!pbr_pipeline.ok()) return pbr_pipeline.error();
  pbr_pipeline_ = pbr_pipeline.value();

  rhi::PipelineDesc shadow_desc;
  shadow_desc.vertex_shader = shadow_vs_;
  shadow_desc.fragment_shader = shadow_fs_;
  shadow_desc.vertex_bindings = vertex_bindings;
  shadow_desc.descriptors = {{0, rhi::DescriptorType::UniformBuffer, rhi::kStageVertex}};
  shadow_desc.color_format = rhi::Format::Undefined;
  shadow_desc.depth_format = rhi::Format::D32_SFLOAT;
  shadow_desc.depth_compare = rhi::CompareOp::Less;
  shadow_desc.cull_mode = rhi::CullMode::None;
  shadow_desc.push_constant_size = sizeof(PushConstants);
  shadow_desc.push_constant_stages = rhi::kStageVertex;
  auto shadow_pipeline = device.create_pipeline(shadow_desc);
  if (!shadow_pipeline.ok()) return shadow_pipeline.error();
  shadow_pipeline_ = shadow_pipeline.value();

  rhi::SamplerDesc sampler_desc;
  sampler_desc.anisotropy = true;
  auto sampler = device.create_sampler(sampler_desc);
  if (!sampler.ok()) return sampler.error();
  sampler_ = sampler.value();

  rhi::SamplerDesc shadow_sampler_desc;
  shadow_sampler_desc.address_u = rhi::AddressMode::ClampToEdge;
  shadow_sampler_desc.address_v = rhi::AddressMode::ClampToEdge;
  auto shadow_sampler = device.create_sampler(shadow_sampler_desc);
  if (!shadow_sampler.ok()) return shadow_sampler.error();
  shadow_sampler_ = shadow_sampler.value();

  rhi::ImageDesc shadow_map_desc;
  shadow_map_desc.width = kShadowMapSize;
  shadow_map_desc.height = kShadowMapSize;
  shadow_map_desc.format = rhi::Format::D32_SFLOAT;
  shadow_map_desc.usage = rhi::ImageUsage::DepthAttachment | rhi::ImageUsage::Sampled;
  auto shadow_map = device.create_image(shadow_map_desc);
  if (!shadow_map.ok()) return shadow_map.error();
  shadow_map_ = shadow_map.value();

  for (std::uint32_t slot = 0; slot < kFrameSlots; ++slot) {
    rhi::BufferDesc uniform_desc;
    uniform_desc.size = sizeof(FrameUniforms);
    uniform_desc.usage = rhi::BufferUsage::Uniform;
    uniform_desc.host_visible = true;
    auto uniform = device.create_buffer(uniform_desc);
    if (!uniform.ok()) return uniform.error();
    frame_uniforms_[slot] = uniform.value();
  }

  for (std::uint32_t slot = 0; slot < kFrameSlots; ++slot) {
    auto set = device.create_descriptor_set(shadow_pipeline_);
    if (!set.ok()) return set.error();
    const Status updated = device.update_descriptor_set(
        set.value(), {{0, frame_uniforms_[slot], 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle}});
    if (!updated.ok()) return updated.error();
    shadow_sets_[slot] = set.value();
  }

  const std::uint8_t white[4] = {255, 255, 255, 255};
  const std::uint8_t flat_normal[4] = {128, 128, 255, 255};
  const std::uint8_t black[4] = {0, 0, 0, 255};
  Status status = upload_texture(device, white, rhi::Format::R8G8B8A8_SRGB, white_texture_);
  if (!status.ok()) return status.error();
  status = upload_texture(device, flat_normal, rhi::Format::R8G8B8A8_UNORM, flat_normal_texture_);
  if (!status.ok()) return status.error();
  status = upload_texture(device, black, rhi::Format::R8G8B8A8_SRGB, black_texture_);
  if (!status.ok()) return status.error();

  return ok_status();
}

void Renderer::shutdown(rhi::Device& device) {
  device.wait_idle();
  device.destroy_image(depth_image_);
  device.destroy_image(offscreen_color_);
  device.destroy_buffer(readback_buffer_);
  device.destroy_image(shadow_map_);
  device.destroy_image(white_texture_);
  device.destroy_image(flat_normal_texture_);
  device.destroy_image(black_texture_);
  for (auto& uniform : frame_uniforms_) {
    device.destroy_buffer(uniform);
    uniform = rhi::kInvalidHandle;
  }
  for (auto& set : shadow_sets_) {
    device.destroy_descriptor_set(set);
    set = rhi::kInvalidHandle;
  }
  device.destroy_pipeline(pbr_pipeline_);
  device.destroy_pipeline(shadow_pipeline_);
  device.destroy_sampler(sampler_);
  device.destroy_sampler(shadow_sampler_);
  device.destroy_shader_module(pbr_vs_);
  device.destroy_shader_module(pbr_fs_);
  device.destroy_shader_module(shadow_vs_);
  device.destroy_shader_module(shadow_fs_);
  depth_image_ = offscreen_color_ = shadow_map_ = rhi::kInvalidHandle;
  readback_buffer_ = rhi::kInvalidHandle;
  pbr_pipeline_ = shadow_pipeline_ = rhi::kInvalidHandle;
  shadow_layout_ready_ = false;
}

Status Renderer::ensure_depth(rhi::Device& device, std::uint32_t width, std::uint32_t height) {
  if (depth_image_ != rhi::kInvalidHandle && depth_width_ == width && depth_height_ == height) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_image(depth_image_);
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = rhi::Format::D32_SFLOAT;
  desc.usage = rhi::ImageUsage::DepthAttachment;
  auto image = device.create_image(desc);
  if (!image.ok()) {
    return image.error();
  }
  depth_image_ = image.value();
  depth_width_ = width;
  depth_height_ = height;
  return ok_status();
}

Status Renderer::ensure_offscreen(rhi::Device& device, std::uint32_t width, std::uint32_t height) {
  if (offscreen_color_ != rhi::kInvalidHandle && offscreen_width_ == width &&
      offscreen_height_ == height) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_image(offscreen_color_);
  device.destroy_buffer(readback_buffer_);
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = color_format_;
  desc.usage = rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::TransferSrc;
  auto image = device.create_image(desc);
  if (!image.ok()) {
    return image.error();
  }
  offscreen_color_ = image.value();
  rhi::BufferDesc buffer_desc;
  buffer_desc.size = static_cast<std::uint64_t>(width) * height * 4;
  buffer_desc.usage = rhi::BufferUsage::TransferDst;
  buffer_desc.host_visible = true;
  auto buffer = device.create_buffer(buffer_desc);
  if (!buffer.ok()) {
    return buffer.error();
  }
  readback_buffer_ = buffer.value();
  offscreen_width_ = width;
  offscreen_height_ = height;
  return ok_status();
}

Status Renderer::prepare_material(rhi::Device& device, Material& material, std::uint32_t frame_slot) {
  if (material.uniform_buffer == rhi::kInvalidHandle) {
    rhi::BufferDesc desc;
    desc.size = sizeof(MaterialUniforms);
    desc.usage = rhi::BufferUsage::Uniform;
    desc.host_visible = true;
    auto buffer = device.create_buffer(desc);
    if (!buffer.ok()) {
      return buffer.error();
    }
    material.uniform_buffer = buffer.value();
  }
  MaterialUniforms uniforms{};
  uniforms.base_color_factor = material.base_color_factor;
  uniforms.emissive_factor = {material.emissive_factor.x, material.emissive_factor.y,
                              material.emissive_factor.z, 0.0f};
  uniforms.metallic_factor = material.metallic_factor;
  uniforms.roughness_factor = material.roughness_factor;
  uniforms.flags = 0;
  if (material.base_color_texture != rhi::kInvalidHandle) uniforms.flags |= 1u;
  if (material.metallic_roughness_texture != rhi::kInvalidHandle) uniforms.flags |= 2u;
  if (material.normal_texture != rhi::kInvalidHandle) uniforms.flags |= 4u;
  if (material.emissive_texture != rhi::kInvalidHandle) uniforms.flags |= 8u;
  if (material.occlusion_texture != rhi::kInvalidHandle) uniforms.flags |= 16u;
  Status status = device.write_buffer(material.uniform_buffer, 0, &uniforms, sizeof(uniforms));
  if (!status.ok()) {
    return status;
  }
  if (material.gpu_ready[frame_slot]) {
    return ok_status();
  }
  auto set = device.create_descriptor_set(pbr_pipeline_);
  if (!set.ok()) {
    return set.error();
  }
  const auto pick = [](rhi::ImageHandle texture, rhi::ImageHandle fallback) {
    return texture != rhi::kInvalidHandle ? texture : fallback;
  };
  std::vector<rhi::DescriptorWrite> writes;
  writes.push_back({0, frame_uniforms_[frame_slot], 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle});
  writes.push_back({1, rhi::kInvalidHandle, 0, 0, pick(material.base_color_texture, white_texture_), sampler_});
  writes.push_back({2, rhi::kInvalidHandle, 0, 0, pick(material.metallic_roughness_texture, white_texture_), sampler_});
  writes.push_back({3, rhi::kInvalidHandle, 0, 0, pick(material.normal_texture, flat_normal_texture_), sampler_});
  writes.push_back({4, rhi::kInvalidHandle, 0, 0, pick(material.emissive_texture, black_texture_), sampler_});
  writes.push_back({5, rhi::kInvalidHandle, 0, 0, pick(material.occlusion_texture, white_texture_), sampler_});
  writes.push_back({6, rhi::kInvalidHandle, 0, 0, shadow_map_, shadow_sampler_});
  writes.push_back({7, material.uniform_buffer, 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle});
  status = device.update_descriptor_set(set.value(), writes);
  if (!status.ok()) {
    device.destroy_descriptor_set(set.value());
    return status;
  }
  material.descriptor_sets[frame_slot] = set.value();
  material.gpu_ready[frame_slot] = true;
  return ok_status();
}

Status Renderer::render(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene,
                        const Camera& camera, rhi::ImageHandle color_image, std::uint32_t width,
                        std::uint32_t height, std::uint32_t frame_slot,
                        const float clear_color[4]) {
  if (frame_slot >= kFrameSlots) {
    return make_error(ErrorCode::InvalidArgument, "frame slot out of range");
  }
  const rhi::Format target_format = device.image_format(color_image);
  if (target_format != color_format_) {
    return make_error(ErrorCode::InvalidArgument,
                      "render target format does not match renderer pipeline format");
  }
  const bool encode_srgb = color::target_needs_srgb_encode(target_format);
  Status status = ensure_depth(device, width, height);
  if (!status.ok()) {
    return status;
  }
  scene.compute_world_matrices();
  const std::vector<DrawItem> draws = scene.collect_draws();

  FrameUniforms uniforms{};
  const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
  uniforms.view_proj = camera.projection_matrix(aspect) * camera.view_matrix();
  uniforms.light_view_proj = light_view_proj(scene);
  const Vec3 camera_pos = camera.position();
  uniforms.camera_position = {camera_pos.x, camera_pos.y, camera_pos.z, encode_srgb ? 1.0f : 0.0f};
  const Vec3 dir = scene.directional_light.direction_to_light.normalized();
  uniforms.dir_light_direction = {dir.x, dir.y, dir.z, 0.0f};
  uniforms.dir_light_color = {scene.directional_light.color.x, scene.directional_light.color.y,
                              scene.directional_light.color.z, 1.0f};
  uniforms.point_light_position = {scene.point_light.position.x, scene.point_light.position.y,
                                   scene.point_light.position.z, scene.point_light.range};
  uniforms.point_light_color = {scene.point_light.color.x, scene.point_light.color.y,
                                scene.point_light.color.z, scene.point_light.intensity};
  status = device.write_buffer(frame_uniforms_[frame_slot], 0, &uniforms, sizeof(uniforms));
  if (!status.ok()) {
    return status;
  }

  // Shadow pass.
  cmd.barrier_image(shadow_map_,
                    shadow_layout_ready_ ? rhi::ImageLayout::ShaderReadOnly : rhi::ImageLayout::Undefined,
                    rhi::ImageLayout::DepthAttachment);
  const float unused_clear[4] = {0, 0, 0, 0};
  cmd.begin_rendering(rhi::kInvalidHandle, shadow_map_, unused_clear, 1.0f, false, true);
  cmd.set_viewport(0.0f, 0.0f, static_cast<float>(kShadowMapSize), static_cast<float>(kShadowMapSize));
  cmd.set_scissor(0, 0, kShadowMapSize, kShadowMapSize);
  cmd.bind_pipeline(shadow_pipeline_);
  cmd.bind_descriptor_set(shadow_sets_[frame_slot]);
  for (const DrawItem& draw : draws) {
    PushConstants push;
    push.model = draw.model;
    push.normal_matrix = draw.model.normal_matrix();
    cmd.push_constants(&push, sizeof(push));
    cmd.bind_vertex_buffer(draw.mesh->vertex_buffer);
    cmd.bind_index_buffer(draw.mesh->index_buffer, draw.mesh->index32);
    cmd.draw_indexed(draw.mesh->index_count);
  }
  cmd.end_rendering();
  cmd.barrier_image(shadow_map_, rhi::ImageLayout::DepthAttachment, rhi::ImageLayout::ShaderReadOnly);
  shadow_layout_ready_ = true;

  // Main pass.
  cmd.barrier_image(color_image, rhi::ImageLayout::Undefined, rhi::ImageLayout::ColorAttachment);
  cmd.barrier_image(depth_image_, rhi::ImageLayout::Undefined, rhi::ImageLayout::DepthAttachment);
  float effective_clear[4] = {clear_color[0], clear_color[1], clear_color[2], clear_color[3]};
  if (encode_srgb) {
    effective_clear[0] = color::linear_to_srgb(effective_clear[0]);
    effective_clear[1] = color::linear_to_srgb(effective_clear[1]);
    effective_clear[2] = color::linear_to_srgb(effective_clear[2]);
  }
  cmd.begin_rendering(color_image, depth_image_, effective_clear, 1.0f, true, true);
  cmd.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
  cmd.set_scissor(0, 0, width, height);
  cmd.bind_pipeline(pbr_pipeline_);
  Material default_material;
  for (const DrawItem& draw : draws) {
    Material* material = draw.material != nullptr
                             ? const_cast<Material*>(draw.material)
                             : &default_material;
    status = prepare_material(device, *material, frame_slot);
    if (!status.ok()) {
      cmd.end_rendering();
      return status;
    }
    cmd.bind_descriptor_set(material->descriptor_sets[frame_slot]);
    PushConstants push;
    push.model = draw.model;
    push.normal_matrix = draw.model.normal_matrix();
    cmd.push_constants(&push, sizeof(push));
    cmd.bind_vertex_buffer(draw.mesh->vertex_buffer);
    cmd.bind_index_buffer(draw.mesh->index_buffer, draw.mesh->index32);
    cmd.draw_indexed(draw.mesh->index_count);
  }
  cmd.end_rendering();
  return ok_status();
}

Result<RenderedImage> Renderer::render_offscreen(rhi::Device& device, Scene& scene,
                                                 const Camera& camera, std::uint32_t width,
                                                 std::uint32_t height) {
  Status status = ensure_offscreen(device, width, height);
  if (!status.ok()) {
    return status.error();
  }
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) {
    return cmd.error();
  }
  const float clear_color[4] = {0.08f, 0.09f, 0.11f, 1.0f};
  cmd.value()->begin();
  status = render(device, *cmd.value(), scene, camera, offscreen_color_, width, height, 0,
                  clear_color);
  if (!status.ok()) {
    return status.error();
  }
  cmd.value()->barrier_image(offscreen_color_, rhi::ImageLayout::ColorAttachment,
                             rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(offscreen_color_, readback_buffer_, width, height);
  cmd.value()->end();
  status = device.submit_and_wait(*cmd.value());
  if (!status.ok()) {
    return status.error();
  }
  RenderedImage image;
  image.width = width;
  image.height = height;
  image.rgba.resize(static_cast<std::size_t>(width) * height * 4);
  status = device.read_buffer(readback_buffer_, 0, image.rgba.data(), image.rgba.size());
  if (!status.ok()) {
    return status.error();
  }
  if (is_bgra_format(color_format_)) {
    for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4) {
      std::swap(image.rgba[i], image.rgba[i + 2]);
    }
  }
  return image;
}

}  // namespace wf
