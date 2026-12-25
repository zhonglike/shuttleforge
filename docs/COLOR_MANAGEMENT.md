# WEFTFORGE Color Management Specification

Status: normative for M3+ (closes TD-M2-03 specification requirement).
Implementation: `include/weftforge/render/color.h` is the single source of
truth for every rule below; code must call those helpers instead of
re-deriving format decisions. Consistency is enforced by
`tests/test_color.cpp`.

## 1. Working space

- All lighting, material math, and blending of 3D content happen in
  **linear space** (linear sRGB primaries, D65 white point).
- Values outside [0, 1] (HDR radiance) exist only in float targets; 8-bit
  targets are display-referred and clamped by hardware.
- Tone mapping (ACES filmic) happens **once**, after lighting, before the
  output encoding step. Material shaders never tone-map individually.

## 2. sRGB encoding/decoding

- The transfer function is the exact IEC 61966-2-1 piecewise sRGB curve
  (not a gamma-2.2 approximation). Implementations:
  `wf::color::srgb_to_linear` / `linear_to_srgb` on CPU, and the matching
  GLSL functions in `shaders/pbr.frag` and `shaders/ui.frag`.
- Decode happens exactly once per input path:
  - Color textures: decoded by hardware through `*_SRGB` sampled formats.
  - UI colors (authored as sRGB byte values): decoded in the UI fragment
    shader when the target is an SRGB attachment (`srgb_to_linear` push
    flag); on UNORM targets they pass through unchanged.
  - Material factors from glTF (`baseColorFactor`, `emissiveFactor`) are
    **linear** per the glTF specification and are never decoded.
- Encode happens exactly once per output path (Section 4).

## 3. Texture format rules

| Texture content | Format | Reason |
|---|---|---|
| Base color / albedo | `R8G8B8A8_SRGB` | color data, hardware decode |
| Emissive | `R8G8B8A8_SRGB` | color data, hardware decode |
| Metallic-roughness | `R8G8B8A8_UNORM` | linear data (G=roughness, B=metallic) |
| Normal map | `R8G8B8A8_UNORM` | linear data, decoded in shader (`*2-1`) |
| Occlusion | `R8G8B8A8_UNORM` | linear data (R channel) |
| Masks / data textures | `R8G8B8A8_UNORM` | linear data |
| Font atlas (UI) | `R8G8B8A8_UNORM` | alpha coverage, decoded in UI shader |
| Depth | `D32_FLOAT` | depth is never color-encoded |

- `wf::color::texture_format_for_slot` encodes this table; loaders must use
  it. Importing a color texture as UNORM (or data as SRGB) is a defect.
- Mipmaps of SRGB textures are generated in linear space (average after
  decode, re-encode on store) — see ADR-0010.
- HDR textures (future) use float formats and are linear by definition;
  they are never stored in 8-bit SRGB.

## 4. Render targets and output encoding

- **Swapchain**: prefer `B8G8R8A8_SRGB` (or `R8G8B8A8_SRGB`); the hardware
  encodes linear shader output to sRGB on write. The RHI selects the first
  SRGB surface format offered and reports the choice.
- **8-bit UNORM targets** (headless readback, screenshots, thumbnails):
  no hardware encoding exists, so the renderer encodes in the fragment
  shader (`encode_srgb` frame flag, `wf::color::target_needs_srgb_encode`).
  Clear colors are converted with `linear_to_srgb` on CPU for these
  targets. Readback PNGs are therefore display-referred sRGB images and
  must be labeled as such; pixel assertions in tests compare against
  sRGB-encoded expectations.
- **Float targets** (HDR path, future): stay linear end-to-end; a display
  transform pass performs tone mapping + encoding. Material/UI shaders
  must not encode when rendering into float targets
  (`target_needs_srgb_encode` returns false for them).
- Exactly one of {hardware encode, shader encode} may be active per
  target; double encoding is a hard failure (M2 gate HF-10 equivalent).

## 5. Shader output rules

- 3D material shaders output **linear** color after tone mapping; the
  output-encoding step (hardware or `encode_srgb` branch) is the last
  operation and is shared, never per-material.
- UI shaders output authored sRGB values; on SRGB targets they decode to
  linear so hardware re-encode reproduces the authored color; blending is
  performed on the encoded values exactly as authored (standard ImGui
  behavior, accepted for UI).
- Alpha is never transfer-encoded in either pipeline.

## 6. HDR / SDR path

- Current engine: SDR only. Lighting accumulates in linear, ACES tone
  mapping maps to [0, 1], then Section 4 encoding applies.
- HDR displays (future milestone): render to `R16G16B16A16_FLOAT`, apply
  a display transform (PQ/HLG per surface colorspace) in a dedicated
  pass. The format rules above already reserve this path; no code may
  assume 8-bit targets.

## 7. Verification

- `tests/test_color.cpp` asserts: transfer-function round-trip and known
  values; format table per slot; encode-flag rule per target format; and
  an end-to-end pixel test (known linear clear color → UNORM readback
  equals the sRGB-encoded expectation; SRGB target readback matches after
  hardware encode).
- Real-display color verification (physical monitor, measured output) is
  NOT VERIFIED until hardware is available; headless evidence covers the
  encoding math and format plumbing only.
