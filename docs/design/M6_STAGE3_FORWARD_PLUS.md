# M6 Stage 3 — Forward+ Basics (WF-M6-012)

Status: IMPLEMENTED (functional verification on lavapipe;
GPU performance / RT / Windows NOT VERIFIED — see
`docs/evidence/m6_stage3_results.md`).

Stage-3 admission (WF-M6-BATCH3-REVIEW-001): functional and
performance evidence are recorded separately. Nothing in
this document inherits a performance conclusion from stage
2; every performance statement below is a design budget or
a relative count, never a measured GPU result.

## 1. What landed

- **RHI `barrier_buffer`** (`include/weftforge/rhi/rhi.h`):
  `BufferAccess` states (`None`, `ComputeWrite`,
  `ComputeRead`, `FragmentRead`, `VertexRead`,
  `TransferWrite`, `TransferRead`, `IndirectRead`) map to
  Vulkan stage/access masks and a whole-buffer
  `VkBufferMemoryBarrier` in the Vulkan backend.
- **Frame graph buffer barriers**
  (`include/weftforge/render/frame_graph.h`):
  `FrameResourceDesc::initial_access`,
  `FramePassDesc::read_access` / `write_access` (parallel
  to `reads`/`writes`; defaults: reads `FragmentRead`,
  writes `ComputeWrite`), `CompiledPass::buffer_barriers`
  derived by `compile()` from access-state changes, and an
  `execute()` overload taking buffer bindings. The
  image-only `execute()` overload keeps stage-1/2 callers
  working and refuses graphs with buffer barriers by name.
  Image barrier derivation is unchanged (existing
  frame-graph tests stay green).
- **Scene multi-light**: `Scene::point_lights` added; the
  legacy single `point_light` is untouched and still feeds
  the legacy `Renderer`. Forward+ consumes `point_lights`
  when non-empty, else `{point_light}`.
- **Forward+ renderer** (`forward_plus.h/.cpp`): depth
  prepass, compute cluster culling, directional shadow
  pass (existing shadow shaders), main PBR pass with
  `LessOrEqual` depth test and depth write off, all
  orchestrated through the frame graph so the
  compute-write → fragment-read buffer barriers are derived
  rather than hand-issued.
- **Shaders**: `depth_prepass.vert/.frag`,
  `cluster_cull.comp`, `pbr_forward_plus.vert/.frag`.

## 2. Cluster math

View space: x right, y up, camera looks down −z; view
depth `d = −view_z > 0` in front of the camera.

- Grid: `grid_x = ceil(width / tile_px)`,
  `grid_y = ceil(height / tile_px)`, `grid_z =
  depth_slices`. Cluster id `(slice * grid_y + ty) *
  grid_x + tx`.
- Tile `(tx, ty)` covers NDC x in
  `[−1 + 2·tx·tile/W, −1 + 2·min((tx+1)·tile, W)/W]` and
  NDC y likewise with H. NDC y points down, matching
  `gl_FragCoord`, so tile row 0 is the top row.
- Depth slices are exponential:
  `d(s) = near · (far/near)^(s/slices)`; slice `s` covers
  `[d(s), d(s+1))`. The slice of a depth `d` is
  `clamp(floor(log(d/near) / log(far/near) · slices), 0,
  slices−1)`. The fragment shader and the CPU reference
  use this identical formula.
- Cluster AABB: at view depth `d`, NDC `(nx, ny)` maps to
  view `x = nx · d · aspect/f`, `y = −ny · d / f` with
  `f = 1/tan(fov_y/2)`. The AABB is the min/max box over
  the tile frustum corners at `d(s)` and `d(s+1)`, with
  `z ∈ [−d(s+1), −d(s)]`.
- Assignment: a light joins a cluster when its view-space
  sphere (center = CPU-transformed light position, radius
  = light `range`) intersects the cluster AABB
  (closest-point test). Lights are tested and appended in
  index order — deterministic on CPU and GPU.

The GPU cull (`cluster_cull.comp`) runs one invocation
per cluster and writes `ClusterLightCounts` +
`ClusterLightIndices` (std430 storage buffers) plus a
two-word stats buffer (stored assignments, overflow
hits). Light view positions are pre-transformed on the
CPU and uploaded, so culling is a pure function of the
uploaded data.

The fragment stage derives its cluster from
`gl_FragCoord` (tile) and interpolated view-space depth
(slice), then iterates the cluster's light list with the
same range-windowed inverse-square falloff as
`pbr.frag`'s single point light. Directional light,
shadow sampling, BRDF and ambient terms are unchanged
from `pbr.frag`.

Correctness invariants (test-asserted):

- **Superset**: GPU assignment ⊇ CPU reference assignment
  for the same inputs. A missing assignment would drop
  light a fragment needs and is a hard failure; extra
  assignments only cost shading work and are counted.
- **Brute-force equivalence**: a 1×1×1 grid with
  `max_lights_per_cluster ≥ light count` produces the
  same image as a normal grid (lights absent from a
  cluster contribute exactly zero through the range
  window, so agreement is to rounding).

## 3. Tier budgets

`forward_plus_budget(QualityTier)`:

| Tier | tile_px | slices | max/cluster | max total | shadow budget |
|------|---------|--------|-------------|-----------|---------------|
| L0   | 64      | 8      | 16          | 64        | 1             |
| L1   | 32      | 16     | 32          | 256       | 2             |
| L2   | 32      | 24     | 48          | 512       | 4             |
| L3   | 16      | 32     | 64          | 1024      | 6             |
| L4   | 16      | 48     | 96          | 2048      | 8             |

L0 is the minimum; slices, per-cluster and total caps are
non-decreasing across tiers and `tile_px` is
non-increasing (finer tiles cost more culling and
shading work). These are design budgets for the low-spec
envelope (design §4.7), not measured performance.

**Shadow budget registration**: the shadow column mirrors
`TierDefinition::shadow_light_budget` semantics — the cap
on shadow-casting lights. Stage 3 casts exactly one
shadow (the directional light, single 1024² shadow map);
point lights do not cast shadows in this stage. The
budget is registered in `ForwardPlusBudget` as the
reserved cap for later stages and is test-asserted to
track the tier table, so a future point-light shadow
implementation inherits a named limit instead of an
implicit one.

## 4. Overflow and degradation semantics (named, never silent)

- Scene lights beyond `max_lights_total`: dropped in
  index order, counted as `dropped_lights`.
- Cluster hits beyond `max_lights_per_cluster`: truncated
  in index order, counted as `cluster_overflow` (GPU
  stats buffer, surfaced through `ForwardPlusStats`).
- `ForwardPlusStats` also reports cluster count, stored
  assignments, max/avg lights per cluster, kept light
  count, and `culled_lights` (kept lights assigned to zero
  clusters).
- Device without compute or storage buffers:
  `ForwardPlusRenderer::init` returns `Unavailable`. There
  is no silent fallback to the legacy renderer; the caller
  decides by name.
- Zero fields in `ClusterGridConfig` return
  `InvalidArgument` at init.

## 5. Frame-graph and tier consumption

`ForwardPlusRenderer::render` builds a four-pass graph
per frame:

1. `depth-prepass` — writes `depth`
   (`DepthAttachment`), depth write on, `Less`.
2. `cluster-cull` — reads `lights` (`ComputeRead`), writes
   `cluster-counts`, `cluster-indices`, `cull-stats`
   (`ComputeWrite`).
3. `shadow` — writes `shadow` (`DepthAttachment`).
4. `main` — reads `depth` (`DepthAttachment`, consumed as
   the depth attachment), `shadow` (`ShaderReadOnly`),
   `cluster-counts`/`cluster-indices` (`FragmentRead`);
   writes `color` (`ColorAttachment`). Depth test
   `LessOrEqual`, depth write off, no depth clear — the
   prepass depth is the authority.

`compile()` derives the image barriers and the
`ComputeWrite → FragmentRead` buffer barriers; `execute()`
issues them through the RHI. Tier selection stays with
the caller (`forward_plus_budget(effective tier)`); the
renderer itself is tier-agnostic, and tiers continue to
change presentation cost only.

Per-frame-slot state (2 slots): frame/shadow uniforms,
lights buffer, cluster buffers, cull stats, and the
prepass/shadow/cull descriptor sets. Cluster buffers are
sized to the current grid and rebuilt (with material
descriptor sets invalidated) when the grid outgrows them.
Stage-3 cluster buffers are host-visible so tests can
read assignments back; device-local placement is a later
optimization, not a correctness requirement.

## 6. Deferred by name

- **Motion vectors**: not produced in stage 3. The
  temporal interface (stage ④) owns motion-vector
  generation; Forward+ neither writes nor consumes them.
  Registered here so the absence is explicit, not an
  oversight.
- **Point-light shadows**: deferred; see the shadow
  budget registration in §3.
- **Indirect draw for the main pass**: the RHI supports
  it (stage 1), but stage 3 draws directly; GPU-driven
  culling is a later stage.
- **Depth-based cluster refinement** (using prepass depth
  bounds to shrink cluster AABBs): the prepass exists so
  the main pass can early-z; culling currently uses the
  full frustum AABB, which is conservative (superset
  property preserved).

## 7. Evidence boundary

- lavapipe runs are **functional verification** only:
  assignment correctness, pixel equivalence, overflow
  accounting, validation-layer cleanliness.
- **NOT VERIFIED**: GPU performance (frame time, culling
  cost, bandwidth on real hardware), RT anything, Windows
  behavior, real low-spec (Iris Xe class) frame budgets.
  Performance is recorded only as relative counts
  (assignments, per-cluster statistics) until V3-class
  hardware evidence exists.
