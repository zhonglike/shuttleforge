#pragma once

// Shuttleforge editor step 3 (fifty-third cut, 2026-12-26):
// viewport real-scene rendering wiring, data layer. The
// viewport panel stops being a placeholder state and gets
// a frame contract: every presented scene frame is a
// descriptor (frame index, size, texture path, scene
// identity, backend label) that is validated before the
// UI samples it -- monotonic frame indices (duplicate /
// regression / gap named), sane dimensions, project-
// relative texture path, and honest backend labelling.
// The only backend exercised on this VM is software
// Vulkan (llvmpipe); claiming a real GPU frame is a
// named refusal. Real GPU remains NOT_VERIFIED.
// Header-only, no Vulkan/ImGui dependency.

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"

namespace wf::editor::viewport53 {

inline constexpr bool kRealGpuVerified = false;
inline constexpr std::uint32_t kViewportMaxDimension = 8192;

enum class ViewportBackend {
  SoftwareVulkan,  // llvmpipe on this VM, labelled as such
  RealGpu,         // NOT_VERIFIED; claims refused below
};
inline const char* viewport_backend_label(ViewportBackend b) {
  switch (b) {
    case ViewportBackend::SoftwareVulkan:
      return "software_vulkan_llvmpipe";
    case ViewportBackend::RealGpu:
      return "real_gpu_NOT_VERIFIED";
  }
  return "?";
}

struct ViewportFrameDesc {
  std::uint64_t frame_index = 0;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  ViewportBackend backend = ViewportBackend::SoftwareVulkan;
  // Project-relative texture the UI samples (e.g.
  // "viewport/frame_000123.png"); never absolute, never
  // escaping the project with "..".
  std::string texture_path;
  std::string scene_name;
  std::uint64_t scene_object_count = 0;
  bool has_camera = false;
  bool has_light = false;
  shell::PlayMode play = shell::PlayMode::Edit;
  bool real_gpu_claimed = false;  // must stay false
};

// "" when the descriptor may be presented, else named.
inline std::string validate_frame_desc(
    const ViewportFrameDesc& d) {
  if (d.real_gpu_claimed ||
      d.backend == ViewportBackend::RealGpu)
    return "ViewportRealGpuNotVerified:backend=" +
           std::string(viewport_backend_label(d.backend)) +
           ":real_gpu=NOT_VERIFIED"
           ":software_vulkan_llvmpipe_only";
  if (d.width == 0 || d.height == 0 ||
      d.width > kViewportMaxDimension ||
      d.height > kViewportMaxDimension)
    return "ViewportBadDimensions:size=" +
           std::to_string(d.width) + "x" +
           std::to_string(d.height) + ":max=" +
           std::to_string(kViewportMaxDimension);
  if (d.scene_name.empty())
    return "ViewportNoScene:frame=" +
           std::to_string(d.frame_index);
  if (!d.has_camera)
    return "ViewportNoCamera:scene=" + d.scene_name +
           ":frame=" + std::to_string(d.frame_index);
  const std::string& p = d.texture_path;
  if (p.empty())
    return "ViewportNoTexturePath:frame=" +
           std::to_string(d.frame_index);
  if (p.front() == '/' || p.find('\\') != std::string::npos ||
      p.find("..") != std::string::npos ||
      (p.size() > 1 && p[1] == ':'))
    return "ViewportTexturePathNotRelative:path=" + p;
  auto ends = [&](const char* suffix) {
    const std::string s = suffix;
    return p.size() > s.size() &&
           p.compare(p.size() - s.size(), s.size(), s) == 0;
  };
  if (!ends(".png") && !ends(".rgba"))
    return "ViewportTexturePathBadExtension:path=" + p +
           ":expected=.png|.rgba";
  return "";
}

// Monotonic frame sequence: first frame sets the base,
// every next frame must be exactly prev+1. A rejected
// frame does not advance the sequence, so the caller can
// resync explicitly instead of silently skipping.
class FrameSequenceValidator {
 public:
  std::string accept(const ViewportFrameDesc& d) {
    const std::string bad = validate_frame_desc(d);
    if (!bad.empty()) return bad;
    if (started_) {
      if (d.frame_index == last_)
        return "ViewportFrameDuplicate:frame=" +
               std::to_string(d.frame_index);
      if (d.frame_index < last_)
        return "ViewportFrameRegression:frame=" +
               std::to_string(d.frame_index) + ":last=" +
               std::to_string(last_);
      if (d.frame_index > last_ + 1)
        return "ViewportFrameGap:frame=" +
               std::to_string(d.frame_index) + ":expected=" +
               std::to_string(last_ + 1);
    }
    started_ = true;
    last_ = d.frame_index;
    ++accepted_;
    return "";
  }
  void reset() {
    started_ = false;
    last_ = 0;
    accepted_ = 0;
  }
  bool started() const { return started_; }
  std::uint64_t last_frame() const { return last_; }
  std::uint64_t accepted_count() const { return accepted_; }

 private:
  bool started_ = false;
  std::uint64_t last_ = 0;
  std::uint64_t accepted_ = 0;
};

// Wiring plan: which scene feeds the viewport and at what
// rect (from the shell layout solver). Built once per
// scene open / resize; frames then carry the descriptor.
struct ViewportSceneWiring {
  std::string scene_name;
  std::uint64_t scene_object_count = 0;
  bool has_camera = false;
  bool has_light = false;
  shell::Rect viewport_rect;
  float dpi = 1.0f;
};

inline std::string validate_wiring(
    const ViewportSceneWiring& w) {
  if (w.scene_name.empty()) return "ViewportWiringNoScene";
  if (!w.has_camera)
    return "ViewportWiringNoCamera:scene=" + w.scene_name;
  if (!(w.viewport_rect.w > 0.0f) ||
      !(w.viewport_rect.h > 0.0f) ||
      !std::isfinite(w.viewport_rect.w) ||
      !std::isfinite(w.viewport_rect.h))
    return "ViewportWiringBadRect";
  if (!(w.dpi > 0.0f) || !std::isfinite(w.dpi))
    return "ViewportWiringBadDpi";
  return "";
}

// Frame descriptor for one presented frame of a wired
// scene. Pixel size is rect x dpi, rounded, clamped to
// the descriptor dimension cap by validation afterwards.
inline ViewportFrameDesc make_frame_desc(
    const ViewportSceneWiring& w, std::uint64_t frame_index,
    const std::string& texture_path,
    shell::PlayMode play = shell::PlayMode::Edit) {
  ViewportFrameDesc d;
  d.frame_index = frame_index;
  d.width = static_cast<std::uint32_t>(
      std::lround(w.viewport_rect.w * w.dpi));
  d.height = static_cast<std::uint32_t>(
      std::lround(w.viewport_rect.h * w.dpi));
  d.backend = ViewportBackend::SoftwareVulkan;
  d.texture_path = texture_path;
  d.scene_name = w.scene_name;
  d.scene_object_count = w.scene_object_count;
  d.has_camera = w.has_camera;
  d.has_light = w.has_light;
  d.play = play;
  d.real_gpu_claimed = false;
  return d;
}

// Deterministic descriptor hash (FNV-1a over the fields
// that define the frame), for change detection / logs.
inline std::uint64_t frame_desc_hash(
    const ViewportFrameDesc& d) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xffu;
      h *= 1099511628211ull;
    }
  };
  auto mix_str = [&h](const std::string& s) {
    for (unsigned char c : s) {
      h ^= c;
      h *= 1099511628211ull;
    }
  };
  mix(d.frame_index);
  mix(d.width);
  mix(d.height);
  mix(static_cast<std::uint64_t>(d.backend));
  mix(d.scene_object_count);
  mix(d.has_camera ? 1 : 0);
  mix(d.has_light ? 1 : 0);
  mix(static_cast<std::uint64_t>(d.play));
  mix_str(d.texture_path);
  mix_str(d.scene_name);
  return h;
}

inline std::string describe_frame(const ViewportFrameDesc& d) {
  return "ViewportFrame frame=" + std::to_string(d.frame_index) +
         " size=" + std::to_string(d.width) + "x" +
         std::to_string(d.height) + " backend=" +
         viewport_backend_label(d.backend) +
         " scene=" + d.scene_name + " objects=" +
         std::to_string(d.scene_object_count) + " play=" +
         shell::play_mode_name(d.play) + " texture=" +
         d.texture_path + " real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::viewport53
