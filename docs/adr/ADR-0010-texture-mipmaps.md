# ADR-0010: Texture Mipmaps

Status: Accepted (M3, WF-M3-010). Closes the TD-M2-01 planning requirement;
implementation lands in M3 (earlier than the M4 deadline set by verdict #3).

## Context

M2 shipped single-level textures: minified sampling aliases badly (the
DamagedHelmet at distance shimmers), and TD-M2-01 required a mip plan in
M3 with implementation before M4. The RHI already creates images with
`ImageDesc::mip_levels`, sampled views span all levels, and the sampler
uses linear mipmap filtering with no LOD clamp.

## Decision

- **Generation: CPU box filter at upload time.** `wf::generate_mip_chain`
  (include/weftforge/render/mipmaps.h) builds the full chain down to 1x1
  (level count = floor(log2(max(w,h))) + 1; dimensions halve with a floor
  of 1; odd sizes clamp edge texels). GPU generation via blit passes is
  deferred: CPU generation is deterministic, works on every backend, and
  matches the import-time (not per-frame) cost profile of asset loading.
- **Color handling:** SRGB formats are averaged in linear space (decode,
  average, re-encode) per docs/COLOR_MANAGEMENT.md; UNORM data textures
  (normals, metallic-roughness, occlusion) average raw values; alpha is
  always averaged linearly. Normal-map mip renormalization is not
  performed (the PBR shader renormalizes after unpacking).
- **Upload:** `upload_image` generates mips by default
  (`generate_mips = true`); all levels are staged in one buffer and copied
  with `CommandBuffer::copy_buffer_to_image_mip`. 1x1 placeholder
  textures naturally produce a single level. Callers may opt out for
  exact-texel data (none currently do).
- **Level selection:** hardware trilinear filtering with
  `VK_LOD_CLAMP_NONE`; no per-texture LOD bias in M3. Anisotropic
  filtering is deferred to the material/quality work in M4+.
- **Memory:** a full chain costs +33% texture memory, accounted by the
  GPU suballocator statistics (WF-M3-003) since image allocations include
  all levels.

## Verification

- `tests/test_mipmaps.cpp`: level-count/dimension rules, exact box
  averages for UNORM, linear-space averages for SRGB (black+white →
  sRGB 188, not 128), and a sampling integration test: a 64x64 texture
  (3/4 white, 1/4 black) minified to one pixel samples the chain average
  (~225) with mips and the center texel (255) without.
- Existing render/gltf/editor suites run with mipmapped uploads and must
  stay green with zero validation errors.

## Consequences / deferred

- Compressed formats (BC/ASTC) and GPU mip generation belong to the M4
  asset pipeline; the chain-generation API is format-agnostic RGBA8 and
  will be reused for pre-compression filtering.
- Streaming mip residency (partial chains) is out of scope until the M4
  world-streaming budgets exist.
