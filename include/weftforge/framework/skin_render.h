#pragma once

// WEFTFORGE framework: skin render integration
// (B13-02, WF-M7-BATCH12-DECISION-001). Implements the
// frozen B12-04 contract (docs/design/
// M7_SKIN_RENDER_CONTRACT.md): wf-skin v1 manifest ->
// validated SkinRenderBinding (sRGB->linear UiColor,
// contrast floor, font existence, token completeness),
// atomic apply at frame boundary, explicit fallback,
// cache-invalidation generation + binding resource
// accounting, and a CPU software HUD preview raster
// path used as integration evidence on the full_3d
// carrier scene state.
// Boundary: software-render scope only. Real GPU
// quality/performance and per-class shipping skin
// assets remain NOT VERIFIED.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/template_infra.h"
#include "weftforge/framework/ui_foundation.h"

namespace wf::framework {

struct SkinRenderBinding {
  DesignTemplate design = DesignTemplate::Modern;
  UiColor background{0, 0, 0, 1};  // linear
  UiColor surface{0, 0, 0, 1};
  UiColor text{1, 1, 1, 1};
  UiColor accent{0, 0, 0, 1};
  std::string font_family;
  float font_size_body_px = 14.0f;
  float corner_radius_px = 0.0f;
  float spacing_px = 8.0f;
  std::string source;  // manifest source or builtin
  // Material projection per contract mapping table.
  UiMaterial surface_material() const;
};

struct SkinBindOptions {
  // Fonts the host can actually resolve; a manifest
  // naming anything else is a named rejection, never a
  // silent substitution (contract section 1).
  std::vector<std::string> known_fonts = {"MiSans"};
  float min_text_contrast = 4.5f;  // WCAG AA floor
};

// Full validation before any binding is produced:
// schema, design template, all 8 tokens present, no
// unknown tokens, #RRGGBB colors, contrast floor,
// font existence, numeric ranges.
Result<SkinRenderBinding> bind_skin_manifest(
    const std::string& manifest_text, const std::string& source,
    const SkinBindOptions& options = {});

SkinRenderBinding builtin_default_skin();

class SkinRenderSession {
 public:
  SkinRenderSession();
  const SkinRenderBinding& binding() const { return binding_; }
  // Atomic switch: bind+validate fully, then commit.
  // Failure is a named rejection; current binding,
  // generation, and resource counts are retained.
  Status apply_manifest(const std::string& manifest_text,
                        const std::string& source,
                        const SkinBindOptions& options = {});
  // Explicit fallback to builtin modern; reason kept
  // for the evidence log. Never silent.
  Status fallback_default_skin(const std::string& reason);
  std::uint64_t generation() const { return generation_; }
  std::uint64_t bindings_released() const { return released_; }
  std::uint64_t fallback_count() const { return fallbacks_; }
  const std::string& last_fallback_reason() const {
    return last_fallback_reason_;
  }
  // Cross-session persistence (owner-approved 2026-12-17,
  // accelerated). Versioned binary state (magic+version+CRC32
  // via core serialization); supported version is exactly 1.
  // Unknown/future/legacy versions, corruption, and invalid
  // fields are named rejections and retain current state.
  // save_state writes a temp file, fsyncs where available,
  // then renames over the target (never a torn target).
  static constexpr std::uint32_t kStateMagic = 0x5746534Bu;  // "WFSK"
  static constexpr std::uint32_t kStateVersion = 1;
  std::vector<std::uint8_t> serialize_state() const;
  Status restore_state(const std::vector<std::uint8_t>& bytes);
  Status save_state(const std::string& path) const;
  Status load_state(const std::string& path);

 private:
  void commit(SkinRenderBinding next);
  SkinRenderBinding binding_;
  std::uint64_t generation_ = 0;
  std::uint64_t released_ = 0;
  std::uint64_t fallbacks_ = 0;
  std::string last_fallback_reason_;
};

// CPU software HUD preview: background canvas, surface
// panel with accent border (corner radius applied),
// text bar, and scene progress pips (collected accent,
// remaining surface) reflecting carrier scene state.
// Deterministic; returns packed RGB bytes + FNV-1a hash.
// This is the software-render evidence path, not a GPU
// frame.
struct SkinHudPreview {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;
  std::uint64_t hash = 0;
};
Result<SkinHudPreview> render_skin_hud_preview(
    const SkinRenderBinding& binding, int width, int height,
    std::int64_t collected, std::int64_t total);

// --- B14-04 skin classes 1-2 (WF-M7-BATCH13-REVIEW-001
// five-class order: base material -> static model ->
// skeletal -> environment -> UI). Evidence grading is
// explicit: everything produced here is CPU software
// evidence; GPU evidence is NOT VERIFIED and never
// inferred from CPU results.
enum class SkinEvidenceGrade : std::uint32_t {
  CpuSoftware = 0,  // deterministic CPU raster/params
  Gpu = 1,          // real GPU frame (not produced here)
};
const char* to_string(SkinEvidenceGrade grade);

// Class 1: base material. Skin tokens project to a
// PBR-style base material parameter set: albedo from
// surface, accent trim color, emissive from accent,
// roughness/metallic from design-template constants
// (frozen mapping, versioned with the contract).
struct SkinBaseMaterial {
  UiColor albedo{0, 0, 0, 1};    // linear
  UiColor accent{0, 0, 0, 1};    // linear trim
  UiColor emissive{0, 0, 0, 1};  // linear, accent-scaled
  float roughness = 0.6f;        // 0..1
  float metallic = 0.0f;         // 0..1
  SkinEvidenceGrade grade = SkinEvidenceGrade::CpuSoftware;
  bool gpu_verified = false;  // always false in this path
};
SkinBaseMaterial skin_base_material(const SkinRenderBinding& binding);

// Class 2: static model. A fixed unit-cube static mesh
// (24 verts / 12 tris, per-face normals) shaded on CPU
// with the class-1 material under a fixed directional
// light; deterministic software raster with depth test.
// Proves material application to static geometry in
// software scope only.
struct SkinStaticModelPreview {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;
  std::uint64_t hash = 0;
  std::int64_t triangles_drawn = 0;
  std::int64_t pixels_covered = 0;
  SkinEvidenceGrade grade = SkinEvidenceGrade::CpuSoftware;
  bool gpu_verified = false;
};
Result<SkinStaticModelPreview> render_skin_static_model_preview(
    const SkinRenderBinding& binding, int width, int height,
    double yaw_radians);

// Class 3: skeletal model (B15-06). Fixed 13-joint
// hierarchy (root/spine/head, upper+fore arms,
// thigh+shin legs) posed by forward kinematics from
// a walk-cycle phase; bones rasterized on CPU as
// shaded capsules (thick segments) with joint discs,
// class-1 material colors. CPU reference only:
// skinning weights / GPU skeletal animation remain
// NOT VERIFIED (gpu_verified=false).
struct SkinSkeletalPreview {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;
  std::uint64_t hash = 0;
  std::int64_t joints = 0;
  std::int64_t bones_drawn = 0;
  std::int64_t pixels_covered = 0;
  SkinEvidenceGrade grade = SkinEvidenceGrade::CpuSoftware;
  bool gpu_verified = false;
};
// phase_radians: walk-cycle phase; joint angles are
// deterministic sinusoids of it (opposite arm/leg
// swing, knee/elbow bend). Same phase -> same frame.
Result<SkinSkeletalPreview> render_skin_skeletal_preview(
    const SkinRenderBinding& binding, int width, int height,
    double phase_radians);

}  // namespace wf::framework
