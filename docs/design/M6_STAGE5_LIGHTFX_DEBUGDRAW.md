# M6 Stage 5 — WEFT LIGHT FX Foundation + Complex Debug Draw

Task: WF-M6-018 (WF-WES-001). Admission: WF-M6-BATCH5-REVIEW-001
(stage 5 PASS). Stage-4 carry-over stays NOT VERIFIED and is
ledgered in every batch report: GPU performance, RT path,
Windows, point-light shadows, multi-frame motion correctness,
GPU motion-vector performance and visual quality. LIGHT FX
temporal dependencies (auto-exposure adaptation, volumetric
temporal accumulation if any) are labeled CPU-reference basis;
no production-grade temporal-reconstruction claim is made while
multi-frame motion correctness is NOT VERIFIED.

## 1. LIGHT FX layers (WF-WES-001)

Four layers, one interface (`render/light_fx.h`):

1. **Light Source** — consumes scene lights + the shared
   environment state (`LightFxEnvironment`: sun direction/color,
   time of day, fog density/color). Environment state is owned
   by simulation/persistence; LIGHT FX only reads it. Render
   degradation never writes back (tier-switch world-hash
   invariance is test-asserted).
2. **Volumetric Interaction** — height-fog single scattering
   with Henyey-Greenstein phase; beams follow the source
   (sun) direction by construction. CPU reference raymarch is
   validated against the analytic Beer-Lambert transmittance
   for uniform density; the GPU pass marches the same model
   against prepass depth.
3. **Screen-space Effects** — HDR exposure + ACES tonemap,
   Bloom (threshold soft-knee extract, mip pyramid, tent
   upsample), lens flare ghosts + glare (CPU reference +
   GPU composite term). Bloom never replaces real lighting:
   it adds only above-threshold energy; halos never illuminate
   from nothing (zero HDR input produces exactly zero bloom).
4. **Animation** — deterministic light animation tracks
   (keyframes + seeded flicker), pure function of time;
   same (track, time) always yields the same multiplier.

Exposure couples with WCP semantics: Manual / Auto / AutoLocked
(lock freezes EV; photography controls never mutate environment
state). HDR/SDR mapping: exposure scale 2^EV then ACES filmic,
then sRGB encode when the target needs it (same rule as the
legacy path, `color::target_needs_srgb_encode`).

## 2. Tiering (L0–L4)

Resolved from `TierDefinition.light_fx` + `volumetrics`:

| Tier | Bloom | Volumetrics | Flare | Exposure |
|---|---|---|---|---|
| L0 BloomLow | 2 mips, half-res start | fog-color only (no march) | off | manual/auto |
| L1 BloomMedium | 3 mips | height fog march 16 steps | off | manual/auto |
| L2 BloomHighVolumetric | 4 mips | layered march 24 steps | ghosts 2 | manual/auto |
| L3 Full | 5 mips | local march 32 steps | ghosts 4 + glare | manual/auto |
| L4 FullOffline2x | 6 mips | march 48 steps | ghosts 6 + glare | manual/auto |

Capability absence degrades by name: no compute/storage-image
-> bloom reported `Unavailable` (named in stats), exposure +
tonemap still apply via the composite fragment pass; no
sampled depth -> volumetrics `Unavailable`. Nothing degrades
silently; every degradation is a named stats field.

## 3. GPU path (Forward+ integration)

When LIGHT FX is enabled on `ForwardPlusRenderer`:

- Main PBR pass renders into an RGBA16F HDR intermediate
  (new RHI format `R16G16B16A16_SFLOAT`); the in-shader
  ACES/sRGB tail is bypassed via a frame-uniform flag
  (`light_fx_params.x = hdr_output`). Legacy path (LIGHT FX
  off) is bit-identical to stage 4.
- Bloom: compute threshold+downsample chain into a mip
  pyramid (storage images), compute tent upsample accumulate.
- Volumetrics: fullscreen fragment pass reading prepass
  depth (depth image gains Sampled usage), marching the
  height-fog model, writing in-scatter+transmittance into
  the HDR buffer (additive in-scatter, multiplicative
  transmittance applied in composite).
- Composite: fullscreen fragment pass: HDR * transmittance
  + inscatter + bloom*intensity + flare, exposure, ACES,
  sRGB encode per target rule.
- Debug draw renders after composite (display-referred),
  depth-tested against prepass depth or overlay.

Frame graph ordering is fixed: prepass -> cull -> shadow ->
main(HDR) -> motion -> volumetrics -> bloom -> composite ->
debug draw. Motion vectors are unaffected (stage-4 contract
unchanged; LIGHT FX does not consume motion in this stage —
temporal accumulation for volumetrics is out of scope and
would be labeled CPU-reference basis if added).

## 4. Debug draw

`render/debug_draw.h`: immediate-mode world-space debug
geometry with explicit lifetime.

- Categories: Physics, World, Render, LightFx, Gameplay,
  Custom0..3 (toggleable per category; disabled categories
  produce zero vertices and zero GPU work).
- Primitives: line, box (wire, 12 edges), sphere (wire,
  3 great circles), cross, arrow, text label (camera-facing
  3x5 pixel-font quads, uppercase subset, anchor + world
  height). Depth modes: DepthTested (LessOrEqual vs prepass
  depth, no depth write) and Overlay.
- Batching: CPU builds one vertex buffer per (category,
  depth mode) per frame; hard caps per batch (default
  65,536 vertices) with named overflow counters
  (`dropped_primitives`, `dropped_vertices`) — overflow is
  counted, never silent, never UB.
- Lifetime: per-frame primitives clear on `begin_frame()`;
  persistent primitives carry an expiry time and are removed
  deterministically when expired.
- Shipping zero-cost: under `WF_SHIPPING` the API compiles
  to inline no-ops and `debug_draw.cpp` is excluded from the
  graphics library; proof = shipping build + symbol audit
  (no `wf::render::DebugDraw` symbols in the shipping game
  binary) recorded in batch evidence.

## 5. Acceptance gates (stage 5)

- G1 CPU exposure: ACES(0)=0, monotonic, EV doubling exact;
  auto-metering on synthetic HDR converges to analytic EV
  within 0.05 EV; lock freezes EV bit-exactly.
- G2 CPU bloom: zero input -> zero output exactly; constant
  above-threshold input -> analytic steady value; impulse
  energy conserved within 1% (pyramid weights).
- G3 CPU volumetrics: uniform-density transmittance matches
  exp(-sigma*d) within 1e-3 relative; HG phase integrates
  to 1 within 1e-3 (numeric); in-scatter toward sun >
  away from sun (beam direction).
- G4 Animation: keyframe values exact at keys; flicker
  deterministic (same seed/time -> identical), bounded.
- G5 Tier profiles: mip counts/steps monotone per table;
  tier switch leaves environment/world hash unchanged.
- G6 GPU bloom probe (lavapipe): emissive quad scene ->
  bloom energy concentrated around the quad, zero bloom
  with threshold above scene max; validation errors 0.
- G7 GPU volumetrics probe: uniform fog scene -> center
  pixel matches CPU reference within tolerance (5%).
- G8 Debug draw CPU: box=24 verts, sphere segment counts
  exact, category toggle zeroing, overflow counters exact,
  expiry deterministic, text pixel counts exact.
- G9 Debug draw GPU: depth-tested line occluded by scene
  geometry (pixel probe), overlay line visible; category
  off -> no pixels.
- G10 Shipping: shipping build succeeds; symbol audit shows
  no DebugDraw symbols; LIGHT FX remains functional in
  shipping (it is a runtime feature, not debug).
- G11 HQ screenshots 1920x1080 (lavapipe, "current pipeline
  highest quality"): LIGHT FX scene (bloom+volumetrics) and
  debug-draw overlay scene, automated + visual inspection.

NOT VERIFIED (stage 5): GPU performance, real-GPU visual
quality, Windows, point-light shadows (carry-over), froxel
volumetrics (M8), temporal volumetric accumulation, HDR
display output (TD-M2-03 hardware), flare occlusion raycast
accuracy (CPU factor input only).
