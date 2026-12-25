#pragma once

// WEFTFORGE framework: gal_vn node rendering /
// interaction presentation (B14-05,
// WF-M7-BATCH13-REVIEW-001). CPU software presentation
// of the current narrative node: scene backdrop,
// dialogue panel, speaker name plate, text bars sized
// by line length, choice buttons with available /
// locked / selected states, ending banner. Deterministic
// software raster; glyph shaping is text_layout's
// evidence, not claimed here. Boundary: software-render
// scope only; real GPU quality, voice, and localization
// assets remain NOT VERIFIED. Logic capability was
// VERIFIED in batch13; this adds presentation evidence,
// it does not promote the whole template.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/skin_render.h"

namespace wf::framework {

struct GalVnPresentation {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;
  std::uint64_t hash = 0;
  std::string node_id;
  GalVnNodeKind node_kind = GalVnNodeKind::Line;
  std::int64_t choices_shown = 0;
  std::int64_t choices_available = 0;
  std::int64_t selected = -1;  // -1 = none
  SkinEvidenceGrade grade = SkinEvidenceGrade::CpuSoftware;
  bool gpu_verified = false;
};

// Render current node. selected_index highlights one
// choice button (interaction presentation state);
// out-of-range selection is a named rejection.
Result<GalVnPresentation> render_galvn_presentation(
    const GalVnSession& session, const SkinRenderBinding& binding,
    int width, int height, std::int64_t selected_index = -1);

}  // namespace wf::framework
