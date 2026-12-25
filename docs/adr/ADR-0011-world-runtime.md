# ADR-0011: World Runtime Architecture and Coordinate System

Status: ACCEPTED (M4, WF-M4-001)
Date: 2026-12-08

## Context

M3 delivered an editor that authors scene documents and projects them
into runtime scenes. M4 must turn "can edit and render a scene" into
"can run a persistent world": continuous time, spatial partitioning,
streaming, far-field rendering, world-state persistence, and a shipping
game entry. This ADR fixes the runtime's core vocabulary and coordinate
policy before any of those systems are built (verdict #4, WF-M4-001).

Constraints inherited from the master directive and verdict #4:

- Standard world chunk: **500 m × 500 m**; loading ranges are straight-
  line distances, candidate units `N = ceil(R / 500 m)`.
- Default game time 12× (5 real minutes = 1 game hour), multi-clock.
- The runtime must not use editor documents as its internal structure;
  games load cooked runtime data (ADR-0009).
- M4 leaves M5 physics interfaces but implements no fake physics.
- Future city-scale worlds (New York / Dalian class projects) must not
  be blocked: multi-world support, world-generation interfaces,
  time-driven state, far-field simulation tiers, reproducible seeds.

## Decision

### Vocabulary

- **World** — a persistent simulated space definition: identity, seed,
  chunk grid, generation parameters, and the static data sources
  (cooked scene data, procedural generators) that materialize chunks.
  A World is data, not a running simulation.
- **WorldInstance** — one live running instance of a World: object
  registry, chunk residency, time system, world state, streaming
  state. Multiple instances of the same or different Worlds may run
  concurrently (editor preview + game, server + client, replay).
  Instances are fully isolated: no shared mutable state.
- **WorldPartition** — the spatial index and streaming authority of an
  instance: which 500 m chunks exist, their residency state
  (Unloaded/Loading/Loaded/Unloading/Failed), load scheduling,
  budgets, hysteresis, and content manifests.
- **WorldChunk** — the unit of residency, persistence, and budgeting:
  a 500 m × 500 m column of the world (X/Z footprint; Y is unbounded
  height within the column). A chunk owns its materialized content
  (objects, terrain data, resource references) while loaded.
- **WorldState** — the mutable runtime state that must survive unload
  and save/load: object runtime state, world time, per-chunk dirty
  state. Static authored data (meshes, materials, cooked scenes) is
  not WorldState; it is referenced by content-addressed asset IDs.

### Coordinates

Three coordinate spaces, with exact conversions:

1. **World coordinates** — `double` meters, Y-up, right-handed
   (X east, Z south on the ground plane, matching the M2 scene
   convention of X right / Y up / Z toward viewer at identity).
   Object positions, chunk math, persistence, and gameplay logic live
   here. `double` gives sub-millimeter precision at 100 km scale
   (ulp ≈ 1.4e-11 m at 1e5 m), far beyond gameplay needs.
2. **Chunk coordinates** — `int32` pair `(cx, cz)`:
   `cx = floor(x / 500)`, `cz = floor(z / 500)` (floor, not
   truncation, so negative coordinates map correctly: x = -1 m is
   chunk -1, local offset 499 m). Chunk `(cx, cz)` covers
   `[cx*500, (cx+1)*500) × [cz*500, (cz+1)*500)`. Chunk-local
   coordinates are `double` in `[0, 500)`.
3. **Render coordinates** — `float` meters relative to the instance's
   **floating origin**. Rendering, GPU buffers, and (later) physics
   broad-phase work in render space where `float` precision is ample
   near the origin.

**Floating origin**: each WorldInstance keeps an origin (a world
position, snapped to chunk boundaries). When the focus point (camera /
primary load center) moves farther than the rebase threshold
(default 1000 m = 2 chunks) from the origin, the origin rebases to
the focus chunk's origin and listeners are notified (rendering rebuilds
view-relative transforms; physics in M5 rebases its regions). Object
world positions never change during a rebase — only the render-space
projection does. This keeps `float` render error bounded (~6e-5 m at
1000 m) at any world scale, instead of degrading with distance from
the world origin (at 100 km a raw `float` world position has ~7.8 mm
ulp and visible jitter).

Distance for loading decisions is always the **straight-line distance
from the load center to the chunk rectangle** (0 when the center is
inside the chunk), computed in world coordinates. Candidate scan range
is the bounding box of the load circle; `N = ceil(R / 500)` is the
candidate radius in chunk units, never a square-ring loading rule.

### Identity

- World objects carry 128-bit IDs (`salt || counter`, rendered as 32
  lowercase hex), generated per instance from the world seed and a
  monotonic counter; IDs are never reused within a world save lineage
  (the counter persists in the save). Same scheme as ADR-0009 object
  IDs, independent implementation in the world library (the runtime
  must not depend on editor code).
- Chunks are identified by `(world_id, cx, cz)`; chunk IDs in saves
  and manifests use the coordinate pair, which is stable across
  sessions by construction.
- Assets keep ADR-0009 content-addressed IDs (SHA-256); world saves
  reference assets by ID, never by path alone.

### Instance lifecycle

`WorldInstance::create(world, seed)` → running instance with its own
time system, object registry, partition, and floating origin.
`unload()` releases all chunk residency and objects; operations after
unload fail with `ShutDown` instead of touching freed state. Instances
never share registries; the multi-instance isolation property is
unit-tested.

### Editor boundary

The editor authors documents (ADR-0009). A cooking/projection step
turns documents into runtime world data (chunk content manifests +
asset references). The runtime never reads `.wfscene` files and never
holds editor document objects. Editor preview uses its own
WorldInstance fed by the same projection path as the game, so preview
and game cannot diverge in runtime semantics.

### M5 physics interface reservations

M4 defines (but does not implement physics behind) these seams:

| Seam | M4 provision |
|---|---|
| World Clock → Physics Fixed Step | Simulation clock fixed-step accumulator with step callback registration |
| World Partition → Physics Region | Chunk residency events (loaded/unloaded) with region = chunk column |
| World Chunk → Collision Resource | Chunk content manifest carries collision-resource references (empty in M4 test worlds) |
| World Persistence → Physics State | Per-object state key/value store versioned for extension |
| World Streaming → Physics Resource Lifecycle | Chunk load/unload callbacks fire before content release |
| World Origin → Physics Coordinate Rebase | Floating-origin rebase callback with old/new origin |

Spatial queries in M4 (radius query, chunk query, ray-vs-chunk-grid
traversal) are index queries, explicitly not collision detection.

### World generation interface reservation

Chunk content comes from `IChunkContentSource`. M4 ships a
deterministic procedural source (seeded terrain heights + object
scatter) for tests and the M4 acceptance world. Future terrain, city,
road, building, forest, and ecology generators implement the same
interface; generation must be reproducible from `(world seed, chunk
coordinate)` so unloaded chunks regenerate identically and only
*state deltas* need persistence.

## Consequences

- `weftforge_world` is a new runtime library depending only on
  `weftforge_core` (plus vendored nlohmann/json for save files, same
  adapter discipline as M2/M3). It must never link editor libraries;
  the editor symbol audit continues to guard the game libraries.
- All M4 systems (time, persistence, partition, streaming, far
  horizon, observatory) build on these types; coordinate conversions
  exist exactly once, in `world_coord`.
- Rendering integration (M4 phase 2) consumes render-space positions
  via the floating origin; the M2/M3 renderer keeps working in
  instance-local space for editor scenes.
