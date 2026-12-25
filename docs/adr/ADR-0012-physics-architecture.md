# ADR-0012: WEFT WORLD PHYSICS Architecture

Status: ACCEPTED (M5, WF-M5-001 VERIFIED 2026-12-08) — v2 revised
per GPT ADR review (APPROVED WITH CHANGES,
`docs/reviews/M5_ADR_REVIEW.md`); closing re-review PASS
(`docs/reviews/M5_001_CLOSING_REVIEW.md`). WF-M5-002 implementation
record appended below (pending its own closing review).
Date: 2026-12-08 (v1); revised 2026-12-08 (v2)

## Revision changelog (v1 → v2)

Each GPT closure condition and where it lands in this revision:

| # | Closure condition | Landed in |
|---|---|---|
| 1 | Six open-question rulings folded into the ADR | §3 (step), §5 (8 m band), §10 (β/slop), §4 (determinism), §11 (contact cache), §9 (BODY policy) |
| 2 | Simulation Clock step-size ownership + multi-PhysicsWorld conflict handling | §3 ownership + safe-switch flow; implemented in `FixedStepDriver` binding registry |
| 3 | Large-object multi-region registration + unique-integration rules | §5 large-object rules with numeric limits; implemented in `physics_region` + `PhysicsWorld` |
| 4 | Solver parameters as configurable settings | §10 `SolverSettings`; implemented (`solver_settings.h`) |
| 5 | Same-build determinism boundary + future networking boundary | §4 |
| 6 | Static-stack save/restore acceptance requirement | §11 recovery acceptance with numeric error bounds + regression-test specification |
| 7 | Character↔dynamic interaction as configurable policy | §9 policy model; implemented (types + resolution + storage) |
| 8 | Self-build risk + third-party evaluation in the ADR | §8 evaluation table, literature list, risk register R-M5-01..05 |
| 9 | Revised ADR + changelog + tests + new Build ID | This document; seam tests in `tests/test_physics_skeleton.cpp`; Build ID recorded in `docs/STATE.md` |

Also folded in: parallel-safety acceptance (§7, 1/2/4/8 workers),
the review's 14 physics hard failures and acceptance gates (Context),
and the skeleton-honesty statement (skeleton scope section).

## Context

M4 closed with a persistent, streaming world runtime: 500 m chunks,
floating origin, an 8-domain time system with a fixed-step Simulation
clock, per-chunk persistence, and a Shipping game entry. M5 must add
the physics foundation that characters, vehicles, objects, and future
game types share (verdict #5): collision shapes and resources,
broadphase and queries, narrowphase contacts, rigid-body dynamics,
WEFT BODY character control, region integration with the M4 partition,
physics persistence, observatory metrics, and integrated acceptance.

The acceptance frame is verdict #5 as supplemented by the ADR review
(`docs/reviews/M5_ADR_REVIEW.md`):

- Acceptance gates: numerical base (SI, float/double conversion,
  precision error); 100 km coordinates/region switch/rebase state;
  fixed step, pause, resume, spiral clamp, varied frame rates;
  collision resources (create/cook/cache/refcount/cancel/release);
  broad+narrow phase, contacts, filtering, queries; rigid bodies
  (gravity/mass/inertia/friction/restitution/constraints/sleep);
  WEFT BODY (slope/step/jump/fall/wall/ceiling); cross-region
  (multi-region registration, unique integration, constraint
  retention); persistence (save/unload/reload/restore/migration);
  parallel 1/2/4/8 worker consistency, race-free under stress;
  Observatory metrics; Shipping standalone, no Editor dependency, no
  dev-content leak. Stress scenes: 10-box tower, 5×5 pyramid,
  character movement course, 500 m cross-region course, plus
  high-speed bodies, extreme mass ratios, mass sleep, frequent
  chunk load/unload, resource-load cancellation.
- 14 hard failures (any one blocks PASS): (1) results affected by
  render frame rate; (2) rebase corrupts position/velocity/rotation/
  contacts; (3) a body integrated twice or a pair solved twice;
  (4) obvious penetration, numerical explosion, or persistent
  jitter; (5) sleeping bodies consuming resources without cause;
  (6) character stuck/penetrating on ordinary ground/steps/slopes;
  (7) chunk unload loses physics state/constraints/resources;
  (8) post-restore static stacks collapse or drift unacceptably;
  (9) multithreading races/double-frees/crashes; (10) wrong shape
  silently substituted; (11) physics anomalies silently ignored;
  (12) Shipping depends on Editor or leaks dev content; (13)
  lavapipe data claimed as GPU physics performance; (14) features
  marked VERIFIED without real test evidence. Performance shortfalls
  without stability failures may be PARTIAL with an optimization
  plan; correctness is never traded for benchmark numbers.
- The M5/M6 boundary: M5 owns how the world moves and collides; M6
  owns how results are presented. Rendering interpolation must never
  write back into physics state. Physics materials and surface (PBR)
  materials keep separate semantics with optional asset association.
- Task gating: WF-M5-002 implementation is gated on WF-M5-001
  VERIFIED; later tasks gate on their predecessors per the review's
  table. Research/test preparation may overlap; nothing dependent
  may be marked VERIFIED early.

Constraints inherited from ADR-0011 and the master directive:

- World coordinates are `double` meters, Y-up; chunks are 500 m ×
  500 m columns; render coordinates are `float` relative to a floating
  origin snapped to chunk boundaries (rebase threshold 1000 m).
- Physics binds to the M4 Simulation clock fixed-step accumulator
  (step callback seam already exists in `TimeSystem`).
- World objects carry 128-bit never-reused IDs; saves reference
  content-addressed assets (ADR-0009/ADR-0011).
- No fake physics: every M5 feature lands with verifiable tests; the
  WF-M5-001 skeleton implements seams only and labels them as such.
- Dependency policy (ADR-0004): own core preferred; any third-party
  adoption needs source/version/SHA-256/license records and an adapter
  layer.

This ADR decides, in order: units and numeric types; coordinates and
the rebase protocol; fixed-step binding and step-size ownership; the
determinism contract and networking boundary; the physics region
model including large-object rules; collision-resource lifecycle;
threading and parallel-safety acceptance; solver selection
(including the build-vs-adopt decision and its risk register); body,
contact, constraint, and WEFT BODY responsibilities including the
configurable character-interaction policy; numerical stability
policy as configurable settings; persistence hooks and recovery
acceptance; M5/M6 interface contracts; and error handling. Each
decision states rejected alternatives.

## Decision

### 1. Units and numeric types

**Decision.** SI units throughout: meters, kilograms, seconds,
radians. Gravity default −9.81 m/s² on Y (configurable per physics
world). Simulation arithmetic is `float` (IEEE-754 binary32) in
region-local coordinates (see §2). All world-boundary transforms —
body world positions, snapshot publication, persistence, gameplay
queries returning positions — are `double` (the M4 `WorldPosition`).
Orientation is a normalized `float` quaternion (orientation is
origin-independent, so `float` precision is uniform everywhere).
Mass properties (mass, inertia tensor) are `float`; accumulated
quantities that must not drift (step index, simulated time) are
integers/`double` owned by the M4 time system, never by physics.

**Rationale.** Region-local `float` keeps the solver fast (SIMD-
friendly, half the memory bandwidth of `double`) while bounding
positional error: within ±1000 m of a region origin, `float` ulp is
≤ 6.1e-5 m, two orders below the 5 mm contact slop (§10). `double`
at the boundary preserves M4's 100 km precision guarantees exactly
where they are observable (saves, gameplay, rendering projection).

**Rejected.** (a) All-`double` simulation: ~2× solver cost and memory
traffic for precision the contact model cannot use; also diverges
from every mainstream engine's tuned constants. (b) All-`float` world
positions: at 100 km, ulp ≈ 7.8 mm exceeds contact slop and causes
visible jitter — hard failure #2 territory. (c) Fixed-point
arithmetic: cross-platform bit-determinism, but solver math (sqrt,
division, trig in narrowphase) becomes slow and error-prone; the
determinism contract (§4) does not require it.

### 2. Coordinates and the rebase protocol

**Decision.** Physics has its own coordinate layer, independent of
the render floating origin:

- **Physics region origin** — one per physics region (§5): a `double`
  world position snapped to the 500 m grid on X/Z (the chunk origin)
  and to the 500 m grid on Y at activation time. Region-local
  coordinates are `float` offsets from this origin.
- **Body state** is stored region-locally (`float` position relative
  to the home region origin, `float` quaternion, `float` velocities).
  The authoritative world transform is derived, never stored twice:
  `world = region_origin + local` in `double`.
- **Rebase** is a region operation, not a world operation. It occurs
  when (a) a body migrates to a neighboring region (re-home: local
  position recomputed against the new origin in `double`, then cast
  to `float`; velocity, angular velocity, orientation, and sleep
  state are translation-invariant and copied unchanged), or (b) a
  region's Y anchor must shift because active bodies moved more than
  1000 m vertically from it (all local Y values shift by the exact
  `double` delta; velocities unchanged).
- **Contacts and constraints survive rebase by construction**: contact
  manifolds store body-local anchor points and world-space normals
  (normals are translation-invariant); warm-start impulses are
  scalars/vectors in world orientation, unaffected by translation.
  Constraint anchors are body-local. Nothing in contact or constraint
  state stores an absolute position, so no rebase fix-up pass exists
  to get wrong.
- **Render origin independence**: the M4 render `FloatingOrigin`
  rebase never touches physics. Rendering consumes physics snapshots
  in world `double` and projects through its own origin. The two
  systems cannot corrupt each other (hard failure #2 is designed out
  at the seam, then still tested end-to-end in WF-M5-007/010).

**Rationale.** Coupling physics precision to the render origin would
make simulation results depend on camera movement — unacceptable for
determinism and for headless/server use. Per-region origins bound
`float` error by construction (a body is simulated only in its home
region or the immediate border margin, §5) and make rebase a local,
exactly-representable translation (multiples of 500 m are exact in
both `double` and, after subtraction, small in `float`).

**Rejected.** (a) Single physics floating origin following the
camera: distant regions (multiplayer, AI load centers) would lose
precision; camera-dependent physics breaks replay determinism.
(b) Storing body positions in world `float`: §1. (c) Recomputing
contacts from scratch after rebase: loses warm starting, causes
one-step pops in resting stacks; unnecessary given body-local
anchors.

### 3. Fixed-step binding, step-size ownership, and safe switching

**Decision (step size).** Physics advances only in fixed steps of
`dt = 1/60 s` by default, configurable within [1/240, 1/30] s
(validated; out-of-range is `InvalidArgument`). 1/120 s is a named
high-precision profile (`kStepSecondsHighPrecision`) for
character-heavy scenes; it is not the universal default (review
ruling 1: doubling step frequency doubles physics cost without
automatically improving feel).

**Decision (ownership).** A `TimeSystem`'s simulation step has
exactly one owner: the first `FixedStepDriver` to attach sets the
step. Additional PhysicsWorlds may attach to the same clock only
with the identical step size; a mismatch fails attach with a named
`AlreadyExists` error stating both step sizes — never a silent
override. All worlds on one clock are stepped by one shared
callback in attach order. Detaching the last world releases
ownership (callback cleared).

**Decision (safe switching).** Runtime step changes use an explicit
flow, never a bare assignment:

1. `FixedStepDriver::request_step_change(dt)` (attached) or
   `PhysicsWorld::request_step_change(dt)` (unattached) validates
   the range, then stages the change. While a driver coordinates a
   world, world-direct requests are rejected (`Unavailable`) so
   every world on the clock changes together or not at all;
   coordinated staging is all-or-nothing across bound worlds.
2. Each world applies the staged change at the **end** of its next
   executed step: the completed step keeps the old dt, the new dt
   governs from the following step, and a `StepSizeChanged` event
   records the boundary. No step ever executes with mixed dt.
3. The driver then syncs the `TimeSystem` step before any further
   step is accounted. The M4 accumulator loop re-reads the step
   size every iteration (long-double accumulator), so a switch
   mid-`advance()` takes effect from the next step within the same
   advance with exact accounting (1.0 s at 1/60 yields exactly 60
   steps; a 1/64→1/32 switch inside a 1 s advance yields exactly
   32 steps: 1 at the old dt, 31 at the new).
4. The accumulator remainder is preserved in seconds across the
   switch; interpolation alpha recomputes against the new step;
   the previous/current snapshot pair stays valid (both are world
   transforms; alpha is derived, never stored in physics state).
   Pause/resume/fast-forward/spiral-clamp each have independent
   tests (M4 accumulator semantics + long-double clock integration).

**Time semantics, pinned (review ruling 1).** Physics time is the
**Simulation** domain. The Game clock's 12× rate drives
calendar/world time (day/night, schedules), not physics integration:
rigid bodies, characters, and vehicles do **not** accelerate 12×
because a day is sped up. Physics speed changes only via the
explicit Simulation rate (0.25× slow motion, 2× fast-forward),
which changes how many fixed steps run per real second, never the
step size; pausing Simulation pauses physics, pausing Game does
not (ESC-menu pause policy composes both explicitly, WF-M4-008).
Step count for a given sequence of real deltas and rate changes is
exactly reproducible and unit-tested at rate changes and pauses.

**Render interpolation** uses the double-buffered transform
snapshots (§12): the renderer interpolates between the previous and
current step snapshots with alpha = accumulator/step, read-only.
Interpolation results are never written back (verdict #5 boundary).
Sub-stepping for CCD (§10) subdivides a fixed step internally; the
externally visible step count and snapshot cadence never change.

**Rejected.** (a) Variable dt with clamping: results depend on frame
rate; hard failure #1. (b) Physics on the Game clock (12×): a
character would fall 12× too fast relative to real-time input;
calendar time and dynamics time are different quantities. (c)
Semi-fixed (accumulator with remainder step): the remainder step
breaks step-count reproducibility. (d) Per-world independent steps
on one clock: the clock has one accumulator; pretending otherwise
reintroduces mixed-dt accounting.

### 4. Determinism contract and networking boundary

**Decision.** WEFTFORGE physics guarantees **same-build
determinism**: identical binary, identical initial state, identical
input/step sequence ⇒ bit-identical results, including under
multithreading. Mechanisms:

- All iteration that affects results is in `BodyId` order (128-bit
  IDs sort deterministically across sessions and save/load, §8).
  Hash containers are used for lookup only, never iterated in the
  step path without sorting.
- Broadphase pair lists are sorted by (min BodyId, max BodyId)
  before narrowphase; islands are formed and solved in a fixed
  order (lowest BodyId first); parallel work merges in sorted order
  (§7).
- No wall-clock, RNG, pointer-value, or thread-completion-order
  input reaches the step. JobSystem parallelism changes scheduling,
  never arithmetic order.
- Compiler contract: no fast-math; FP contraction disabled for the
  physics library (`-ffp-contract=off` on GNU/Clang) so FMA
  availability cannot change results between build machines of the
  same target.

**Explicitly not claimed (review ruling 4).** Same-build determinism
is **not** cross-platform determinism, **not** cross-CPU-architecture
determinism, and **not** cross-compiler-version determinism:
different CPUs/compilers/SIMD widths may produce different last-bit
results that can amplify in chaotic stacks. Cross-platform behavior
is "equivalent within tolerance", verified by tolerance-based tests,
not hash equality. The implementation must not be labeled
lockstep-networking capable. Future networking research order:
server-authoritative simulation, state replication,
prediction/rollback. If lockstep is ever required, it is a separate
project with its own determinism re-evaluation (fixed-point or
snapshot-sync ADR). Tests assert same-build hash equality across
worker counts (1/2/4/8, §7) and across save/load; they never assert
cross-platform hashes.

**Rejected.** (a) Claiming cross-platform determinism without
fixed-point: dishonest, would fail in production. (b) No determinism
guarantee: breaks replay, save-consistency tests, and the M4
reproducibility standard. (c) Binding M5 to a networking sync model
before any networking requirement exists.

### 5. Physics region model and large-object rules

**Decision.** One **physics region** per resident 500 m chunk column
(`RegionId = ChunkCoord`). The region owns: static collision built
from the chunk's collision resources, the dynamic/kinematic bodies
homed in the chunk, its broadphase structure, and its contact
manifolds. Region activation is bound to partition residency with
**step-boundary reconciliation**:

- At each fixed step, before integration, the physics world diffs
  the partition's resident set against active regions. Newly resident
  chunks activate regions (static collision built from chunk
  collision-resource references; persisted dynamic state restored,
  §11). Chunks that left residency deactivate: dynamic state is
  captured to the chunk's physics persistence section first, then
  the region and its bodies are destroyed. Activation/deactivation
  never happens mid-step, so asynchronous load-completion timing
  cannot perturb step contents beyond step-boundary quantization
  (determinism, §4). Partition callbacks (`on_loaded`/`on_unloaded`)
  may be wired as notifications in WF-M5-007, but reconciliation is
  authoritative.
- **Home region** of a body = chunk containing its **body origin**
  (the `BodyDesc::position` world point). *Amended by WF-M5-007
  (GPT design ruling Q1, 2026-12-09).* The previous wording —
  "chunk containing its center of mass" — is replaced because the
  implementation has always homed by origin (`world::chunk_of(
  position)` in capture, migration, and `body_home`), and center
  of mass is shape- and density-dependent: two bodies with the
  same origin and motion would home differently, and a body's
  home could change without its origin crossing a chunk border.
  **Home is an attribution identifier only**: it decides capture
  ownership, pair-generation preference, and unload disposition.
  It is not the center of mass, not the bounding-box center, and
  not a shape center. **Compound and offset shapes do not change
  the determination**: sub-shape offsets, mass distribution, and
  declared extents never enter the home computation; a body's home
  changes only when its origin crosses a chunk boundary, and
  migration re-homes it at the next step boundary (§2) — home
  attribution is a step-boundary fact, never a mid-step one.
  *Migration impact*: none on saved data (captured states record
  origins, and homes are re-derived from them); none on behavior
  (the code already implements origin-based home; this amendment
  makes the contract match the implementation and forbids a
  future "fix" toward center-of-mass homing). *Compatibility*:
  states captured under any state version restore with origin
  homes, so mixed-version worlds attribute identically.
- **Cross-region interaction**: each region's broadphase covers its
  chunk plus a border margin (default 8 m, a residency/interaction
  parameter, not a completeness mechanism). Pair generation
  ownership is deterministic and follows the shared-registration
  rule (large-object rule 3 below; WF-M5-003 design amendment):
  the smaller BodyId's home region when the other body is
  registered there, otherwise the smallest shared registered
  region; the partner region receives the pair as a read-only
  "border pair" for narrowphase. A body pair is therefore
  generated exactly once whenever the tight AABBs overlap, and
  cross-region contacts are indistinguishable from intra-region
  ones in the solver.
- **Constraints** may span regions (e.g., a bridge across a chunk
  border). Constraint islands are global (built over the pair/
  constraint graph), not per-region; a constraint whose far body
  deactivates (chunk unload) is persisted with the chunk state and
  suspended — never silently dropped (§11, hard failure #7).
- Region Y anchor (§2) initializes to the 500 m grid cell containing
  the chunk's terrain median height, or 0 for empty chunks.

**Large-object rules (review ruling 2).** The 8 m border margin is
approved for ordinary bodies (characters, props, typical scene
objects); it is not a universal guarantee. The general mechanism:

1. **Declared bounds.** Every body declares its world-space collider
   AABB (`BodyDesc::collider_half_extents`). WF-M5-002 derives bounds
   from cooked geometry and cross-checks the declaration; until
   then the declaration is authoritative for registration.
2. **Multi-region registration, unique identity.** A body registers
   in every region its AABB overlaps (`regions_overlapped_by`), but
   it has exactly one physical identity and is **integrated only by
   its home region**. Overlap regions hold broadphase presence
   (WF-M5-003), never a second integration (hard failure #3).
   Persistence captures a body only from its home chunk, so
   multi-region bodies cannot duplicate across chunk states.
3. **Unique pair generation** follows the shared-registration
   ownership rule (WF-M5-003 design amendment below, confirmed by
   the WF-M5-003 design review): the smaller BodyId's home region
   if the other body is registered there, otherwise the smallest
   shared registered region. The home-region-only rule is
   insufficient (overlaps can lie entirely outside the smaller
   body's home region) and is retained only as the preference
   inside the shared rule, with a permanent regression test.
4. **Cross-region constraints** survive remote-region unload via
   suspension (§11); unloading an overlap (non-home) region never
   unregisters or captures the body.
5. **Size limits** (numeric, enforced at registration and restore
   with named `InvalidArgument` errors; nothing is clamped or
   substituted):
   - Dynamic/Kinematic collider extent ≤ **250 m per axis**
     (`kMaxDynamicColliderExtentMeters`, half a chunk). A larger
     moving body would permanently span 2+ regions per axis,
     multiplying pair generation and defeating region-local float
     precision; vehicles and buildings compose from multiple bodies
     and constraints instead. At most 2×2 = 4 registered regions.
   - Static collider extent ≤ **2000 m per axis**
     (`kMaxStaticColliderExtentMeters`) — the dedicated large-object
     path for terrain-scale statics, which never integrate. At most
     5×5 = 25 registered regions (`kMaxRegisteredRegionsPerBody`).
   - Cross-region interaction range ≤ **500 m**
     (`kMaxCrossRegionInteractionMeters`): pairs form only from
     AABB overlap, and constraint endpoints farther apart than one
     chunk are rejected at creation (WF-M5-005), because residency
     cannot guarantee both endpoints' regions.
6. Vehicle dynamics remain a later module; M5 builds this general
   mechanism (a vehicle chassis is an ordinary dynamic body well
   inside the limits; its speed is handled by CCD substeps, §10,
   not by widening the margin).

**Rejected.** (a) One global physics world with a single broadphase:
500 m streaming worlds would pay O(world) broadphase cost and lose
the residency lifecycle. (b) Regions larger than chunks (e.g., 2×2
chunks): misaligns with persistence and streaming units; every
boundary case doubles. (c) Callback-driven activation mid-step:
async completion order would leak into simulation results. (d)
Unbounded collider sizes with margin-only pair generation: pairs
would be missed silently (hard failure #3/#4 territory).

### 6. Collision-resource lifecycle

**Decision.** Collision shapes are **assets**, identified by
ADR-0009 content-addressed asset IDs (SHA-256) plus a cooked-format
version. `ShapeHandle` = {content hash, version}; the physics world
holds a refcounted shape registry:

- `acquire_shape(asset_id)` returns a handle and increments the
  refcount; `release_shape` decrements; zero-refcount shapes are
  freed at the next step boundary (never mid-step, so in-flight
  narrowphase cannot dangle).
- Cooking (triangle-mesh BVH build, convex hull computation,
  mass-property derivation) happens asynchronously on the JobSystem
  with cancellation; a body may be created only with a ready shape.
  Requesting a body with an uncooked/failed shape returns a named
  error (`Unavailable`/`NotFound` with the asset ID) — never a
  silent substitute shape (hard failures #4, #10).
- Shape kinds (WF-M5-002): sphere, box, capsule, plane (half-space),
  convex hull, triangle mesh (static/kinematic only), heightfield
  (from M4 chunk height grids), and compounds (shape instances with
  local transforms). Dynamic triangle meshes are rejected with a
  named error (standard practice; dynamic concave needs convex
  decomposition, a later tool).
- Cooked data is versioned (`kCollisionCookVersion`); a version
  mismatch on load triggers recook from source asset data, or a
  named `ParseError` if source data is absent.
- Static chunk collision is built from the chunk content manifest's
  collision-resource references (ADR-0011 seam): terrain heightfield
  + static shape instances. Build is async; a region activates in
  "static-pending" state and becomes collidable when cooking
  completes (step-boundary transition); bodies are not integrated
  against a pending region's statics, and the state is observable in
  Observatory metrics — never silently treated as empty space
  without record.

**Rejected.** (a) Shapes owned per-body (no sharing): memory blow-up
at city scale (10⁵ repeated props). (b) Synchronous cooking on the
step thread: load hitches and step-time spikes. (c) Path-based
shape identity: breaks content addressing and save stability.

### 7. Threading model and parallel-safety acceptance

**Decision.** Physics runs on the M1 JobSystem with strict phase
barriers per step:

1. **Reconcile** (serial): region activation/deactivation, body
   migration, deferred shape frees, pending-body creation.
2. **Broadphase** (parallel per region): each region updates its
   dynamic AABB tree and emits candidate pairs; pair lists merge in
   sorted order (deterministic, §4).
3. **Narrowphase** (parallel over the sorted pair list): contact
   manifolds computed into per-pair slots; no shared writes.
4. **Island formation** (serial union-find over sorted pairs and
   constraints — cheap, deterministic by construction).
5. **Solve** (parallel over islands): each island's sequential-
   impulse solve is serial internally; islands are independent by
   definition, so no cross-island writes exist.
6. **Integrate** (parallel per body, owner-region writes only).
7. **Publish** (serial): snapshot swap, event queue finalization,
   statistics reduction in fixed order.

No phase reads data another phase is writing; all cross-phase data
flows through completed buffers. Worker count never changes results
(§4). The step runs on a dedicated physics job chain; the main
thread only submits steps and reads published snapshots.

**Parallel-safety acceptance (review supplement B).** M5 must prove,
not assume: no body is integrated by two threads; no contact pair
is solved twice; islands run parallel with deterministic internal
order; merge order is stable; worker count does not change
same-build results; task cancellation and world unload cannot
dangle resource references. The acceptance suite runs the same
scenes at **1, 2, 4, and 8 workers** and asserts identical results
(state hashes), plus a multithreaded pressure test (hard failure
#9). Passing only at the default worker count is not acceptance.

**Rejected.** (a) Single-threaded physics: city-scale scenes
(10⁴–10⁵ bodies) would miss the step budget; M1 built the job system
for this. (b) Fully parallel solver with atomic accumulation:
nondeterministic ordering, violates §4. (c) Lock-free shared
broadphase: complexity without determinism benefit over per-region
trees.

### 8. Solver selection; build vs. adopt; risk register

**Decision (solver).** Sequential impulse (projected Gauss-Seidel
over contact/constraint Jacobians) with:

- Warm starting from persisted per-manifold impulses (within a
  session; not persisted across save/load, §11).
- **Split impulse** position correction (pseudo-velocity pass), so
  penetration recovery does not inject kinetic energy.
- Restitution as a velocity bias applied only above an impact-speed
  threshold (default 1.0 m/s) to keep resting contacts stable.
- Coulomb friction: two tangent directions per contact, static/
  dynamic combined by the standard max/average rule (material pair
  rule fixed in WF-M5-005 and unit-tested).
- Iteration budget: 8 velocity + 3 position iterations by default
  (configurable, §10); island sleeping (§10) bounds cost.
- Speculative contacts (margin-based) as the primary tunneling
  defense, plus conservative-advancement TOI substeps for bodies
  flagged fast (speed × dt > smallest shape dimension), capped at 4
  substeps by default (WF-M5-005).

**Decision (build vs. adopt).** WEFTFORGE builds its own physics
core. Third-party engines were evaluated as references; the
evaluation record is retained per review supplement A:

| Candidate | License | Relevant strengths | Why not adopted (feature/contract gaps) | Performance expectation | Maintenance cost if adopted |
|---|---|---|---|---|---|
| Jolt Physics | MIT | Mature solver, CCD, sleeping, broadphase layers, active development | Single-world model: one broadphase, `float` world (optional double-precision mode), own job system. No per-region origins with step-boundary residency reconciliation, no BodyId-ordered deterministic solving contract, no persistence-shaped state. Adapting = forking its core assumptions. | Best-in-class; our solver must be benchmarked against it (R-M5-02) | Tracking upstream while carrying a fork of core assumptions |
| Bullet | zlib | Very mature, soft bodies, wide shape support | Legacy architecture, weaker determinism story, large surface for the subset needed; same world-model mismatch as Jolt | Good, generally behind Jolt | Large legacy codebase to audit |
| PhysX 5 | BSD-3-Clause | GPU rigid bodies, vehicle SDK, authoring tools | GPU-oriented, heavyweight, platform support matrix mismatched with Ubuntu-first native goals; world model mismatch | Excellent on NVIDIA GPUs; CPU path less relevant | Heavyweight dependency, platform matrix burden |
| ReactPhysics3D | zlib | Clean, small, readable | No region/streaming model, limited CCD/sleeping maturity; adopting saves less than it constrains | Adequate for small scenes | Small, but core gaps remain ours to fill |

The decisive factors are architectural, not NIH: per-region origins
with `double` world boundaries, step-boundary residency
reconciliation, BodyId-ordered deterministic solving, and
persistence-shaped state are WEFTFORGE-specific contracts no
off-the-shelf engine exposes. ADR-0004's own-core preference and
license cleanliness point the same way. If a future module (e.g.,
soft bodies, M10+) favors adoption, it enters through an adapter
layer with a full dependency-ledger entry, per ADR-0004.

**Primary literature** (algorithms implemented from these, not from
third-party source code):

- Catto, "Iterative Dynamics with Temporal Coherence" (GDC 2005) —
  sequential impulse, warm starting.
- Catto, "Understanding Constraints" (GDC 2014) — constraint
  formulation, split impulse practice.
- Baraff, "An Introduction to Physically Based Modeling" (SIGGRAPH
  1997) — rigid-body dynamics foundations.
- Mirtich, "Impulse-based Dynamic Simulation of Rigid Body Systems"
  (1996) — impulse methods.
- van den Bergen, "Efficient Collision Detection of Complex
  Deformable Models" / GJK lineage (2001) — GJK/EPA narrowphase.
- Ericson, *Real-Time Collision Detection* (2005) — broadphase
  structures, swept tests, capsule queries.
- Guendelman, Bridson & Fedkiw, "Nonconvex Rigid Bodies with
  Stacking" (2003) — stack stability (shock propagation context).
- Macklin, Müller & Chentanez, "XPBD" (2016) — recorded as the
  leading candidate if soft-body work arrives.

Every solver feature lands with an independent numeric test; basic
tests passing never licenses a claim of commercial-engine maturity.

**Risk register (self-build ownership).** Building our own core
means WEFTFORGE owns physics maintenance permanently. Risks are
tracked with mitigations and re-evaluation triggers:

| ID | Risk | Mitigation | Re-evaluation trigger |
|---|---|---|---|
| R-M5-01 | Solver stability (stacks, jitter) below Jolt-class quality | Numeric gates before tuning (§10 stack drift, §11 restore bounds); warm starting + split impulse + sleeping from primary literature | WF-M5-004/005 stack gates fail after settings tuning → evaluate XPBD hybrid for positional solve |
| R-M5-02 | Step-time performance below adopted-engine baseline | Observatory benchmarks with scene scale/body/pair counts (verdict #5 reporting); island sleeping; per-region broadphase | 10⁴-body benchmark misses 60 Hz budget on target hardware → profile-driven optimization milestone before M7 templates depend on it |
| R-M5-03 | CCD robustness gaps (fast bodies tunneling) | Speculative contacts + TOI substeps (§10); high-speed acceptance scenes | Any tunneling in acceptance scenes → raise substep cap / add swept narrowphase for flagged pairs |
| R-M5-04 | Convex-hull / mesh cooking robustness (degenerate geometry) | Cook validation with named errors (§6); degenerate-input test corpus in WF-M5-002 | Cook failures on valid assets → hull algorithm review |
| R-M5-05 | Maintenance burden concentrates in one subsystem | ADR-gated changes; per-feature numeric tests; literature citations kept with code | Any solver change without a failing-then-passing test is rejected in review |

**Rejected solver alternatives.** (a) XPBD/PBD: superb stability and
unified constraints, but restitution/friction are positional
approximations; contact impulse events (needed for audio/VFX/
gameplay, §12) become derived quantities. Recorded as the leading
candidate if soft-body work arrives. (b) Global PGS/LCP solve:
better stack quality, O(n³)-adjacent cost without island
decomposition benefits at our scale. (c) Penalty/spring contacts:
tuning-fragile, energy gain, hard failure #4 risk.

### 9. Bodies, contacts, constraints, and WEFT BODY

**Responsibilities.**

- **Rigid body**: identity (BodyId = the world object's
  `WorldObjectId`; one identity system engine-wide — transient
  bodies are non-persistent world objects), type
  (Static/Dynamic/Kinematic), shape instance(s), mass properties,
  velocities, damping, material reference, sleep state, collision
  filter (layer + mask), declared collider bounds (§5), home
  region. Bodies are created/destroyed at step boundaries only.
- **Contact**: manifold (up to 4 points) with body-local anchors,
  world normal, penetration, friction/restitution from the material
  pair, warm-start impulses, and begin/persist/end lifecycle events.
  Contacts are solver-internal state plus an event stream (§12);
  gameplay never reads manifolds directly.
- **Constraint**: joint types in M5 scope — fixed, hinge (with
  limits/motor), distance, ball-socket; breakable by impulse
  threshold (emits an event). Constraints join islands; cross-region
  constraints follow §5 suspension rules and the 500 m span limit.
- **Queries** (WF-M5-003): raycast, shape cast (sweep), overlap —
  filtered by layer/mask, results sorted deterministically (distance,
  then BodyId), executed against region broadphases with cross-region
  traversal. Queries are read-only and callable between steps
  against the last published state.

**WEFT BODY decision: kinematic capsule character controller.**
The character is a kinematic capsule moved by swept collide-and-
slide (sweep → advance to contact → slide along plane → repeat, max
4 iterations), with:

- Ground detection (sweep + contact normal vs. slope limit, default
  50°), step offset (default 0.35 m, validated), ceiling detection,
  slope sliding (gravity-projected slide when above slope limit),
  ground snapping (downward sweep within snap distance when
  grounded), jump/fall via character-owned vertical velocity,
  depenetration by minimum-translation push-out (bounded iterations;
  failure = named event, never silent teleport).
- Character state (position, velocity, grounded, ground body) is
  part of physics persistence (§11) and of the snapshot stream
  (Animation/Camera consume it, §12).

**Character interaction policy (review ruling 6).** The character is
infinite-mass to the solver and is never pushed off its path by
ordinary dynamics, and it gains no uncontrolled physics
acceleration. But "dynamics never affect the character" is not a
global immutable rule. Interaction with dynamic bodies is a
**configurable policy** (`CharacterInteractionPolicy`: mode
Push/Block/GameplayEvent/Ignore, bounded push impulse cap in N·s,
contact-event flag), settable per body with a world default:

- Ordinary props: **Push** — the character pushes them with a
  bounded impulse (cap enforced per contact-step).
- Heavy objects: **Block** — they obstruct the character; no push.
- High-speed projectiles: **GameplayEvent** — physics reports the
  contact (with impact data); gameplay decides damage/knockback.
- Explosions/impacts: gameplay applies impulses to character
  velocity through the explicit external-impulse channel; physics
  never writes character velocity on its own.
- Vehicles (later module): collision/push/impact rules are policy
  configuration, not controller rewrites.
- Character vs character: Block + slide resolution, no solver
  involvement. Static/kinematic bodies always Block.

Physics provides collision, bounded-impulse, and event interfaces;
gameplay decides response policy. The policy surface is
**genre-neutral**: FPS, horror, racing, GAL-adjacent walking, and
city simulators configure the same base differently. No M5 physics
API may hard-code one genre's behavior (review long-term
requirement).

**Rejected:** dynamic-body character (capsule rigid body + forces):
tunneling at speed, solver jitter on slopes/steps, fragile tuning —
the classic failure mode behind hard failure #6. Kinematic sweep is
the industry-standard answer (Unreal CMC, Unity CharacterController)
and is deterministic by construction.

### 10. Numerical stability policy (configurable settings)

All tuning values live in **`SolverSettings`** — configuration, not
hardcoded constants (review ruling 3). A world owns an active
settings value; `set_solver_settings` validates (named
`InvalidArgument` per field) and stages the change; it takes effect
at the next step boundary, emits `SolverSettingsChanged`, and
records the step from which it applies, so benchmarks and replays
state exact values. Named profiles: default, high-precision,
performance. The defaults below are starting values; they become
stable defaults only after the WF-M5-004 acceptance scenes pass.

- **Slop**: contacts tolerate `contact_slop_m` (default 0.005 m)
  penetration before correction; split-impulse correction removes
  `position_correction_beta` (default 0.2) of excess penetration per
  step, capped to avoid pops.
- **Iterations**: `velocity_iterations` (default 8) and
  `position_iterations` (default 3).
- **Sleeping**: a body sleeps when linear speed <
  `sleep_linear_speed_mps` (default 0.05 m/s) and angular speed <
  `sleep_angular_speed_radps` (default 0.05 rad/s) sustained for
  `sleep_delay_seconds` (default 0.5 s); islands sleep and wake as
  units. Sleeping bodies skip integration and narrowphase against
  sleeping partners (hard failure #5: sleep must actually save
  work). Wake triggers: new contact with an awake body, applied
  impulse, region reactivation, constraint partner wake, explicit
  API call. Sleep state persists (§11).
- **Restitution threshold**: `restitution_threshold_mps` (default
  1.0 m/s); below it, restitution is 0.
- **Velocity clamps (explosion guards)**: `max_linear_speed_mps`
  (default 200 m/s), `max_angular_speed_radps` (default 100 rad/s);
  clamping emits a statistics counter increment and, in Development
  builds, a named diagnostic event — clamped state is never silent.
- **CCD budget**: `max_ccd_substeps` (default 4).
- **Finite-state guard**: after integration, body state is validated
  finite; a non-finite body is quarantined (velocity zeroed, flagged
  in Observatory, named event emitted) instead of propagating NaNs
  through islands (hard failure #4 containment).
- **Mass/inertia sanity**: non-positive mass, non-finite inertia, or
  zero-volume dynamic shapes are rejected at creation with named
  errors. Inertia is computed from shape geometry × density unless
  explicitly overridden.
- **Stack stability**: warm starting + split impulse + sleeping is
  the stack strategy. WF-M5-004 must pass: static ground contact,
  slope contact, multi-body stacks, 10-box tower, 5×5 pyramid,
  varied mass ratios, high-speed impacts, long sleep/wake cycles.
  Numeric gate: 10-box tower and 5×5 pyramid resting drift < 1 cm
  over 10 s simulated.

### 11. Persistence hooks and recovery acceptance

**Decision.** The ADR-0006 chunk file gains a versioned **physics
section** (`kPhysicsStateVersion = 3` as of WF-M5-007 P1; v2
before it), written and read by WF-M5-008 through hooks defined
now:

- `capture_chunk_state(coord)` → per-body records {BodyId, shape
  asset ID + cook version, world transform (`double` position +
  quaternion), linear/angular velocity, sleep state + sleep timer,
  material ID, filter, declared collider bounds, character flag and
  interaction policy}, constraint records {type, body IDs, local
  anchors, limits, break threshold}, character records {BodyId,
  velocity, grounded state}. Capture is home-region only (§5), so
  multi-region bodies never duplicate across chunk states.
- `restore_chunk_state(coord, state)` recreates bodies with their
  original BodyIds (IDs are never reused, so no collision with live
  bodies), restores sleep state (sleeping bodies restore asleep),
  and rebuilds constraints. Contacts and warm-start impulses are
  not persisted; the first step after restore re-derives contacts.
  Sleep origin is distinguished (WF-M5-007 ruling Q2): a body
  restored from captured state keeps its captured sleep state
  exactly, while a dormant-registered body (registered before its
  region existed, never simulated) wakes on activation. The two
  are different facts and must not be conflated.
- Unloaded chunks keep their physics section in the save
  indefinitely (hard failure #7: unloaded state is never dropped).
  Region deactivation captures state before destroying bodies (§5);
  a capture failure blocks deactivation with a named error (mirrors
  M4 dirty-unload protection).
- Versioning: version 1 records (pre-velocity/sleep/bounds) migrate
  explicitly (zero velocity, awake, point bounds, not a character);
  version 2 records (pre-controller-capture, WF-M5-007 P1) migrate
  with character bodies restoring **unattached** — no controller
  state is fabricated for data that was never captured; unknown
  versions fail with `ParseError` naming the version; older
  supported versions migrate through explicit migrators, never
  silent reinterpretation. Restore validates everything before
  registering anything (atomic): oversize bounds, non-kinematic
  characters, invalid policies, and duplicate IDs are named
  rejections with nothing registered. As of v3 a character record
  carries the full controller state (`PhysicsCharacterRecord`:
  config, input, own/actual/carry velocities, ground state and
  counters); restore re-attaches the controller and overwrites
  the attach-time state with the captured state, validates the
  record field-by-field by name, and rolls the whole restore
  back (reverse unregister) on any failure — a partial restore
  is never left registered. A captured ground reference restores
  exactly when the ground body is live at restore time; a ground
  body that did not survive clears the grounded state (stale-
  ground guard) instead of carrying from a ghost.

**Recovery acceptance (review ruling 5).** Not persisting contact
caches is allowed only under quantified recovery stability —
"one-step settle" must not mask stack instability:

- Save records position, rotation, linear velocity, angular
  velocity, and sleep state per body (v2 record above).
- After restore, contacts regenerate on the first step. Sleeping
  bodies must not wake without cause (no new contact, no impulse).
- **First-step error bound**: for bodies asleep at save time, the
  first post-restore step may change position by at most **2 mm**
  (within contact slop) and linear speed by at most **0.02 m/s**.
- **10-second stability bound**: over 10 s of post-restore
  simulation, no resting body displaces more than **1 cm**, stack
  height changes by at most **5 mm**, and no body that was asleep
  at save time wakes without a wake trigger.
- **Regression test specification** (implemented in WF-M5-008):
  10-box tower and 5×5 pyramid — run to rest (all asleep) → save →
  unload regions → reload → restore → simulate 10 s. Compare
  pre-save vs post-restore position/rotation/velocity/sleep per
  body and assert the bounds above. Bit-identical internal solver
  caches are not required; player-visible stack stability is
  (hard failure #8).

The WF-M5-001 skeleton implements capture/restore in memory
(transforms, velocities, sleep, bounds, character/policy state)
with the v1→v2 migration, so the round-trip seam is tested before
file format work begins.

### 12. M5/M6 interface contracts

- **Physics Transform → Render Transform**: `PhysicsWorld::snapshot()`
  returns an immutable, step-indexed snapshot
  (`shared_ptr<const TransformSnapshot>`): per-body world transform
  (`double` position, quaternion), previous-step transform, and the
  interpolation alpha. Snapshots are double-buffered and published
  at step end; readers (renderer, gameplay, editor) never block the
  step and never mutate physics state. Render interpolation is
  read-only (§3).
- **Physics Material ≠ Surface Material**: `PhysicsMaterial`
  {static friction, dynamic friction, restitution, density} is a
  physics asset. M6 surface materials (PBR) are render assets. An
  optional asset-level association table maps surface material →
  physics material for authoring convenience; neither system reads
  the other's data at runtime.
- **Physics Events → Audio/VFX/Gameplay**: a per-step event queue
  (contact begin/end with impact impulse, constraint break, body
  sleep/wake, character ground change, region activate/deactivate,
  step-size/settings changes, quarantine/clamp diagnostics), drained
  by consumers after the step, ordered deterministically (step,
  then BodyId). Events carry world positions for spatial audio/VFX
  placement.
- **Physics Query → Editor Picking / Gameplay**: §9 query API;
  editor picking uses the same raycast path as gameplay (no separate
  editor-only collision code).
- **Character Body State → Animation/Camera**: grounded, ground
  normal, velocity, and step-up events exposed via snapshot + events.
- **Debug visualization data**: shapes, AABBs, contacts, and island
  coloring exposed as plain data buffers; M6 renders them (M5 does
  not draw).
- **Physics Region → Streaming lifecycle**: §5 reconciliation is
  the contract; Observatory exposes region counts, pair counts,
  contact counts, solver iterations, step time percentiles, memory,
  and region activation waits (WF-M5-009).

### 13. Error handling

All fallible physics operations return `Result<T>`/`Status` with
named `ErrorCode`s (M0 policy). Pinned cases: unknown BodyId →
`NotFound` (IDs are never reused, so stale IDs are unambiguous);
body creation with missing/uncooked shape → `NotFound`/`Unavailable`
naming the asset; invalid mass/inertia/step configuration →
`InvalidArgument`; step-size conflict on an owned clock →
`AlreadyExists` naming both step sizes; world-direct step change
while driver-coordinated → `Unavailable`; oversize collider
declaration → `InvalidArgument` naming extent and limit; invalid
solver settings → `InvalidArgument` naming the field; operations
after world shutdown → `ShutDown`; persistence version mismatch →
`ParseError`. Step-time anomalies (clamps, quarantine,
depenetration failure, suspended constraints) are counted in
Observatory statistics and emitted as events — never silently
dropped (hard failures #4, #7, #11). No exceptions cross the
physics API boundary.

## WF-M5-001 skeleton scope (this phase, v2)

Implemented now (seams only, no dynamics):

- `weftforge_physics` library: `BodyId` (= `WorldObjectId`),
  `ShapeHandle` + refcounted shape registry (identity/lifecycle
  only; geometry arrives in WF-M5-002 and is labeled as such),
  `PhysicsWorld` (body registry, region registry, step-boundary
  reconciliation, snapshot publication, event queue, in-memory
  chunk capture/restore), `FixedStepDriver` (SimulationClock
  binding), region-origin/rebase math, pair-ownership rule.
- ADR-revision seams: `SolverSettings` with validation, profiles,
  step-boundary application, and applied-step recording;
  step-size ownership (multi-world clock binding with named
  conflict rejection) and the coordinated safe-switch flow;
  large-object rules (declared bounds, extent limits,
  multi-region registration under unique home-region identity);
  character interaction policy types, storage, and pure resolution;
  physics state v2 records (velocities, sleep, bounds,
  character/policy) with explicit v1 migration.
- Bodies register with transforms but do not integrate; `step()`
  advances the step index, reconciles regions, and publishes
  snapshots. Every header states what is seam vs. simulation.

**Skeleton honesty (review supplement C).** The following are
architecture seams, not physics features: BodyId registration,
ShapeHandle registry, region registration, snapshot publishing,
in-memory capture/restore, rebase math, pair-ownership rules,
solver-settings storage, step-change plumbing, policy resolution.
**Rigid-body dynamics, collision detection, and character control
are not implemented.** Interfaces existing must never be reported
as features completed.

WF-M5-001 remains IMPLEMENTING until the closing re-review passes;
it becomes VERIFIED only on re-review approval plus the skeleton
test evidence.

## Consequences

- New runtime library `weftforge_physics` depends on
  `weftforge_world` + `weftforge_core`; it joins the Shipping
  dependency graph (game runtime) and the editor-symbol audit.
  Physics never depends on editor or graphics code.
- WF-M5-002..010 implement against these contracts under the
  review's task gating; any contract change requires an ADR
  amendment before code.
- M6 consumes §12 interfaces; M7 templates (FPS hitscan via queries,
  racing via kinematic/dynamic vehicle bodies later, city walking
  via WEFT BODY) build on §9. Physics APIs stay genre-neutral.
- Performance claims follow project policy: lavapipe is irrelevant
  to physics CPU benchmarks and must never be cited as GPU physics
  performance (hard failure #13); step-time percentiles are
  reported with scene scale, body/pair counts, step size, thread
  count, and memory (verdict #5 reporting rule).
- Self-build ownership is permanent: risks R-M5-01..05 are reviewed
  at each M5 task gate; hitting a re-evaluation trigger reopens
  the build-vs-adopt decision with evidence, not preference.

## Review rulings applied (formerly open questions)

1. Step size: 1/60 default retained; 1/120 is a named
   high-precision profile, not the universal default (§3).
2. Border margin 8 m: conditionally approved; large-object rules
   with numeric limits added (§5).
3. β = 0.2 / slop 5 mm: accepted as defaults inside configurable
   `SolverSettings`, stable only after WF-M5-004 scenes pass (§10).
4. Determinism: same-build contract accepted; explicitly not a
   lockstep guarantee; networking boundary stated (§4).
5. Contacts/warm-start not persisted: allowed under quantified
   recovery bounds and the stack save/restore regression test (§11).
6. Character one-way push: kinematic base approved; interaction is
   a configurable policy, not a global rule (§9).

## WF-M5-002 implementation record (collision shapes & resources)

Implemented 2026-12-08 per the six binding requirement groups in
`docs/reviews/M5_001_CLOSING_REVIEW.md`. This section records the
interface decisions the closing review must judge; it does not
change any §1–§13 decision.

### Identity and lifecycle (group 1)

- `ShapeHandle` = SHA-256 of the canonical source serialization
  plus the cook version. Identity is source-canonical: two sources
  describing equal geometry differently (e.g. sphere scale 2 r=1 vs
  scale 1 r=2) are different assets with equal cooked geometry.
  Hull point sets are sorted and deduplicated in the canonical
  form, so point permutation dedups; -0.0 hashes as 0.0.
- SHA-256 moved to core (`wf::sha256`) because the runtime physics
  library must not link the editor; the editor delegates to core.
- The WF-M5-001 identity-only `register_shape(hash, version)` API
  is removed; `request_shape(ShapeDesc)` is the sole entry point.
  Bodies require Ready cooked geometry; restore callers must
  request shapes before restoring chunk state.
- Refcounted entries; zero-ref entries free at step boundaries
  (into the content-addressed cache when Ready and current-version).
  Acquiring a zero-ref entry cancels its pending free. Use after
  free returns NotFound; refcount underflow returns InvalidArgument.
- The cache holds cooked geometry + source (source retained for
  retry/recook), move-out on hit, FIFO eviction, capacity default
  256 (configurable; 0 disables). A cook-version bump clears the
  cache; live entries keep geometry and refcounts, but acquiring a
  stale-version handle returns ParseError naming both versions;
  `recook_shape` returns the current-version handle.

### Shapes and geometry (group 2)

- Kinds: Sphere, Box, Capsule (Y-axis, hemisphere caps), Plane
  (half-space, solid where n·p ≤ offset), ConvexHull,
  TriangleMesh (static; BVH median-split, leaf ≤ 8, depth ≤ 32),
  HeightField (regular grid), Compound (children with transforms).
- Scale is baked at cook. Scale must be finite and positive per
  axis (mirroring/zero rejected). Sphere and Capsule require
  uniform scale (non-uniform would be an ellipsoid — a different
  kind, not silently approximated). Vertex shapes bake non-uniform
  scale. Plane scale transforms the plane equation exactly via
  S⁻¹n renormalization. Compound scale multiplies child scales
  and child positions.
- Cooked extent cap: any AABB axis wider than 2000 m (the static
  collider limit) is rejected at cook; Plane is exempt.
- Input caps (named rejection beyond): 65,536 hull points,
  2^20 mesh vertices / triangles, 2^20 heightfield cells, 256
  compound children. Nested compounds and Plane compound children
  are rejected (unbounded child breaks compound bounds).
- Convex hull: self-built incremental beneath-beyond construction
  in double precision (Preparata & Shamos; Barber, Dobkin &
  Huhdanpaa 1996), no third-party source. Degenerate inputs are
  named rejections: fewer than 4 distinct points, collinear,
  coplanar, NaN/Inf. A validation pass re-inserts any point found
  outside the hull with strict epsilon and re-validates the closed
  oriented manifold and positive volume; failure is an Internal
  cook error, never a silently wrong hull.
- Mass properties at unit density about the center of mass:
  analytic (sphere/box/capsule composite), tetrahedron
  decomposition (Mirtich; Eberly) for hulls, parallel-axis
  composition for compounds. Triangle mesh and heightfield are
  surface shapes: mass properties invalid by definition.
- World AABB is exact per kind (analytic for sphere/box/capsule,
  vertex scan for hull/mesh/heightfield, recursive union for
  compounds). Plane world bounds return Unavailable (unbounded).

### Cook pipeline (group 3)

- States Pending → Cooking → Ready / Failed / Cancelled, on the
  JobSystem when provided, synchronously otherwise. Cancellation
  is cooperative (checkpoints in hull insertion and BVH build,
  plus registry/job cancellation); a cancelled cook publishes no
  geometry and leaves the entry retryable. Cook failures retain
  their named error in the entry; `retry_cook` re-runs from the
  retained source. No path substitutes another shape silently.
- Deterministic finalization: job completion is polled at step
  boundaries and query points under the registry lock; the
  finalize guard makes double-finalization impossible. Events
  (Ready/Failed/Cancelled) are emitted in handle order at step
  boundaries. Registry shutdown cancels active cooks with a
  bounded wait; jobs hold weak references to the registry impl so
  late jobs cannot dangle.

### Region and body contract (group 4)

- §5 multi-region registration, unique identity, and home-region
  integration are unchanged. Shape resources are separate from
  body instances; cooked geometry is immutable and shared by
  pointer (tested: identical `shared_ptr` across bodies).
- Body registration cross-checks the shape's exact world AABB
  under the body orientation against the declared
  `collider_half_extents` (tolerance 1e-4 m + 1e-5·required);
  under-declared bounds are a named InvalidArgument. Kind rules:
  Plane is Static-only; TriangleMesh and HeightField cannot be
  Dynamic; Dynamic requires valid mass properties (so a compound
  containing a surface child cannot be Dynamic). Non-Ready shapes
  return Unavailable; Failed shapes surface their cook error;
  stale versions return ParseError.
- Region static shapes: `assign_region_static_shapes` holds
  references for the region; StaticPending → Active transitions
  at step boundaries when all assigned shapes are Ready
  (RegionStaticReady event); a Failed/Cancelled assigned shape
  emits RegionStaticFailed once per assignment and the region
  stays pending. Manual `mark_region_static_ready` is blocked
  (Unavailable) while assigned shapes are not Ready. Deactivation
  releases the region's references.
- Restore atomicity: chunk restore validates every record
  (including shape readiness and bounds) before registering any
  body. A migrated v1 record carrying a shape fails the bounds
  cross-check by name (v1 predates declared bounds) instead of
  being silently repaired.

### Known limitations recorded for the closing review

- Source descs are retained in entries and cache (memory cost of
  retry/recook); large-mesh sources are the dominant term.
- Heightfield world AABB uses an exact grid-vertex scan at body
  registration; for 2^20-cell fields this is a one-time ~1M-point
  scan per registration (measured cost is in the bench evidence
  only for cook; registration scan is not yet benchmarked).
- BVH is median-split (not SAH); query quality is WF-M5-003's
  concern, recorded here so 003 can improve it deliberately.
- Cook is single-job per shape (no intra-cook parallelism);
  throughput numbers are CPU measurements on the build VM.

## WF-M5-003 design amendment (broadphase & spatial query)

Full design: `docs/design/M5_003_BROADPHASE_DESIGN.md` (submitted
for GPT design review before implementation; this section records
the ADR-level decisions it proposes). Contract code:
`include/weftforge/physics/broadphase.h`,
`include/weftforge/physics/spatial_query.h`,
`src/physics/broadphase.cpp` (types + pure functions, unit
tested; no production pipeline yet).

- Candidate contract: immutable per-step `BroadphaseInputSnapshot`
  (tight double world AABBs from WF-M5-002 exact bounds) → unique
  candidate pairs normalized `(min(BodyId), max(BodyId))`,
  canonically sorted, worker-count independent. False positives
  allowed and measured; missed candidates forbidden
  (brute-force-gated).
- Participation: solver candidacy requires at least one Dynamic
  body. Static–static excluded; kinematic–static and
  kinematic–kinematic excluded from solver pairs (interaction via
  WEFT BODY sweeps/queries, section 9) but fully queryable.
  Sleeping dynamics remain candidates.
- Pair ownership refinement: the section 5 `pair_owner_region`
  seam (smaller BodyId's home region) is necessary but not
  sufficient — overlapping AABBs can overlap entirely outside the
  smaller body's home region. Production ownership is the
  deterministic shared-registration rule: smaller BodyId's home
  region if the other body is registered there, else the smallest
  shared registered region. Coverage registration guarantees a
  shared region exists for overlapping AABBs, so exactly one
  region emits each pair. (Caught by the design-phase
  brute-force gate; see design doc section 2.4.)
- Planes never enter finite indexes: separate unbounded list,
  exact half-space candidacy (`plane_aabb_candidate`), home-region
  registration.
- Unified filtering in one place (`broadphase.h`): ordered
  body/pair/query exclusion rules covering identity, shape
  readiness, region activity, AABB validity, class mask,
  participation, symmetric layer/mask, forbidden pairs,
  self-exclusion (incl. compound sub-shape self-pairs at body
  level), sleep policy.
- Queries: AABB (screening) / Overlap (tight-AABB exact) /
  Sphere (AABB/sphere exact) / Ray Candidate (slab-test
  screening, entry-distance sort key) / Shape Candidate
  (WF-M5-002 bounds screening). All results are candidates;
  exact ray-geometry intersection is WF-M5-004. Queries read the
  last completed index generation; publication is a step-boundary
  swap, so cancellation never leaves a half-updated structure.
- Structure selection (benchmark-proven, design doc section 7):
  per-region static AABB tree + per-region dynamic AABB tree
  (fat AABBs). Sweep-and-Prune (best native generation, weakest
  queries/churn) and spatial hash grid (cell-size/overflow
  fragility: fp 0.98+, generation up to 78 ms) rejected with
  measured data; SAP remains a documented alternative behind
  `BroadphaseIndex`.
- TD-M5-002-02/03 re-review data recorded in design doc section
  9: heightfield tiled exact bounds 2.2–3.3x at 1024^2 with
  per-(shape, orientation) extents caching recommended for the
  implementation phase; binned-SAH BVH recommended for mesh cook
  (visits/ray −12..44%, build ~2x, cook-time only). Debt closure
  remains with the WF-M5-003 closing review.

**Design-review rulings (GPT, 2026-12-08; full transcription in
`docs/reviews/M5_003_DESIGN_REVIEW.md`, APPROVED WITH
CONDITIONS).** Binding on the production implementation:

- Participation: Dynamic–Kinematic pairs are solver candidates
  (character pushes dynamic bodies; WF-M5-006 accepts
  character–dynamic interaction). Kinematic–Static /
  Kinematic–Kinematic / Static–Static remain query/sweep-only.
- Ownership invariant: any two eligible tight AABBs that overlap
  produce their pair exactly once (coverage registration + shared
  registration + deterministic ownership); the home-region
  counterexample is a permanent regression test. The 8 m band is
  a residency/interaction parameter only.
- Capacity: `max_pairs` overflow fails generation with named
  `CapacityExceeded`, publishes no incomplete set, preserves the
  previous generation, and reports pair count / budget / involved
  regions; budget changes apply at step boundaries; capacity
  errors are distinct from allocation failures.
- Generations: queries bind to one completely published
  immutable generation per step; build → validate → atomic
  publish; failure/cancellation/overflow never publishes a
  half-update. WF-M5-006 sweeps run in the step query phase
  after that step's generation is published, reading
  current-step positions; no arbitrary mid-step mutation.
- TD-M5-002-02 implemented in 003 (cook-time tile hierarchy,
  branch-and-bound exact bounds, bounded (shape, orientation)
  LRU cache); TD-M5-002-03 implemented in 003 (binned SAH
  preferred, deterministic median fallback, depth cap 32,
  post-build validation). Both debts stay OPEN until the 003
  closing review closes them.
- Structure approved as selected; benchmark evidence supports
  the engineering choice without a universal-optimality claim.
  Fat margins: static zero, dynamic configurable and
  velocity/scale-aware; raw/filtered pair counts and
  false-positive rate are recorded.

## WF-M5-004 design amendment (narrowphase & contact generation)

WF-M5-003 closed VERIFIED at its closing review
(`docs/reviews/M5_003_CLOSING_REVIEW.md`); TD-M5-002-02 and
TD-M5-002-03 are CLOSED. WF-M5-004 is admitted with the mandatory
requirements recorded there. The G1 contract freeze is
`docs/design/M5_004_NARROWPHASE_DESIGN.md`; the binding decisions:

- **Contact contract**: `ContactPoint` (world position, unit
  normal, non-negative penetration depth, signed separation,
  shape-local anchors, stable feature id, sub-shape indices) and
  `ContactManifold` (canonical pair, rebuildable manifold id,
  generation id, shape revisions, main normal, 1..N canonically
  ordered points). Invariants are validated before publication;
  violations are named failures, never published manifolds.
- **Normal convention**: A -> B with A = canonical pair.a, fixed
  engine-wide from 004 on; A/B swap negates the normal and swaps
  anchors and feature components. Moving B along +normal
  increases separation.
- **Computation frame**: region-local float in the pair-owner
  region (sections 1-2, 5); published positions are world
  doubles. Geometry never consumes world doubles, so rebase
  invariance is exact.
- **Threshold semantics**: manifolds generate at separation <=
  `contact_threshold_m` (default 0.002 m); positive-separation
  points are proximity points with depth 0, never reported as
  penetrating. Tolerances are centralized in
  `NarrowphaseConfig`; no scattered literals.
- **Support matrix**: Phase A implements Sphere/Box/Capsule/Plane
  pairs with per-pair strategies (analytic, closest-feature,
  SAT + reference-face clipping). Hull/Mesh/HeightField/Compound
  pairs are Phase B; until then they fail as named
  `NarrowphaseFailed`, never `NoContact`. Plane-Plane never
  reaches narrowphase (Static-only, S-S excluded); a direct call
  on overlapping half-spaces is `ContactGenerationFailed`.
- **Manifolds**: dedup by distance, deterministic farthest-point
  reduction to the configured cap, canonical sort. Face contacts
  keep true clipped-polygon coverage; edge/corner contacts stay
  single-point.
- **Filtering**: one order (validity -> generation -> shape
  revision -> layer/mask -> participation -> forbidden/class ->
  user callback -> geometry -> manifold), reusing the
  centralized broadphase predicates; outcomes observable.
- **Failure atomicity**: eight distinguished outcomes
  (Contact/NoContact/FilteredOut/InvalidInput/StaleGeneration/
  CapacityExceeded/AllocationFailed/NarrowphaseFailed/
  ContactGenerationFailed). Any hard failure discards the step's
  temporary set; the previously published contact set remains in
  effect. Algorithm failure never converts to NoContact.
- **Teleport invalidation**: `invalidate_contacts(BodyId,
  reason)` with TeleportCommitted/BodyDestroyed/ShapeChanged/
  WorldInstanceChanged/RegionUnloaded; aligned to the teleport
  commit boundary (prepare never invalidates);
  `set_body_position` invalidates as a teleport commit;
  unregister/deactivate/cook-version/restore invalidate
  automatically.
- **Pipeline**: stage 3 runs after broadphase generation
  publication, binds that generation id, merges per-pair results
  in canonical pair order (worker-count independent), and
  publishes atomically. Contact generation stays layered from
  contact solving (005).

## WF-M5-004 Phase A implementation record (2026-12-08)

Status: IMPLEMENTING (Phase A complete, Phase B pending; not
VERIFIED — the 004 closing review follows Phase B). Build
`wf-0.6.0-22d4899`, commit `22d4899`.

Landed: the frozen contact contract in code
(`ContactPoint`/`ContactManifold`, A→B normals, feature-id
encoding, rebuildable `manifold_id`, centralized
`NarrowphaseConfig`); core pairs Sphere/Box/Capsule/Plane with
per-pair strategies (closest-point analytics, SAT +
reference-face clipping, segment-feature enumeration);
manifold post-processing (threshold filter, relative band,
dedup, deterministic farthest-point reduction, canonical
order, publication validation); the unified filter pipeline
reusing 003 predicates with eight distinguished outcomes;
capacity/stale-generation hard failures that publish nothing;
PhysicsWorld stage 3 with atomic contact publication, pair
index, per-reason invalidation counters and automatic hooks
(teleport commit, destroy, region unload, cook-version bump,
restore, orientation edit); exact raycast for core shapes over
broadphase candidates. Tests: 31 cases / 4501 assertions
(`tests/test_physics_narrowphase.cpp`), including independent
analytic/SDF/SAT references, A/B swap symmetry, 1/2/4/8-worker
identical manifold sets, 100-step resting stability, 100 km /
negative-coordinate equivalence, and unload→restore manifold
identity rebuildability.

Implementation refinements recorded in
`docs/design/M5_004_NARROWPHASE_DESIGN.md` section 15 (relative
band, six-face incident selection, capsule-box interval
witnesses, segment-face interior candidate). Phase B remains:
Hull/Mesh/HeightField/Compound pairs, exact ShapeCast/Overlap,
the full eight-scene matrix, benchmarks.

## WF-M5-004 Phase B implementation record (2026-12-09)

Status: IMPLEMENTING (Phase B complete; not VERIFIED — the 004
closing review is submitted separately). Design record:
`docs/design/M5_004_NARROWPHASE_DESIGN.md` section 16.

Landed: self-built GJK distance + EPA penetration over
Minkowski support mappings (sphere/capsule cores as
radius-expanded vertex sets, one convex path for
Sphere/Box/Capsule/Hull/Triangle cores); reference-face
clipping manifolds with coplanar gathering and clip
provenance, GJK/EPA witness always included; analytic
Hull-Plane and Sphere-Hull; mesh/heightfield surface pairs
(BVH/cell candidates, signed-plane semantics for rounded
shapes, triangle-triangle SAT with push-out depth for
surface-surface); compound decomposition with
`sub_shape = child_index + 1` traceability mixed into
`manifold_id`; exact raycast completion (hull/mesh/
heightfield/compound, front-face surfaces), `overlap_pair`
and `shapecast_pair` (conservative advancement; surface cast
shapes are named `InvalidArgument`), and
`PhysicsWorld::overlap_exact` / `shapecast_exact`. Contract
amendments: feature_id packing widened 8/8 -> 32/32 bits
(Phase A indices unchanged; hull vertex/edge/face and
`tri * 7 + sub` mesh spaces defined); config additions
`shapecast_epsilon_m`, `gjk_max_iterations`,
`epa_max_iterations`, `max_triangle_pairs`,
`face_coplanar_epsilon`. Support matrix final: all 21 kind
pairs (Plane-Plane keeps its Phase A ruling).

Verification: eight-scene matrix 24/24; 240 random hull-hull
poses vs independent SAT + feature-enumeration references;
capsule-box Phase A SAT vs unified GJK/EPA recheck (200 poses,
no divergence justifying replacement); worker 1/2/4/8
identical manifolds; failure semantics (iteration caps,
triangle budget, invalid sub-shapes, hand-built surface
validation). Benchmarks in `weftforge_bench`
(`bench_narrowphase`, O(N^2)-gated stack scene); evidence
under `docs/evidence/m5_004b_*`. Defects found and fixed
during Phase B are listed in design section 16.6 (EPA
degenerate-simplex handling, GJK containment robustness,
triangle-triangle push-out depth, witness-attained depth,
coplanar-diagonal features, BVH-missing fallback).

## WF-M5-007 P1 implementation record (2026-12-09)

Design: `docs/design/M5_007_REGION_DESIGN.md`; GPT design ruling
transcribed in `docs/reviews/M5_007_DESIGN_REVIEW.md`. P1 scope:
lifecycle truth and static-terrain wiring.

- **RegionSyncReport (sync v2)**: `sync_regions` returns
  `Result<RegionSyncReport>`. The `Result` fails only for a shut
  down world or a reentrant (nested) sync; every per-region
  outcome is a report entry with phase, committed state, named
  error, and captured-state-retained flag. Activations and
  deactivations run in ChunkCoord order; a failed region never
  blocks or corrupts its neighbors (per-region atomicity).
- **Region states**: `StaticPending` / `Active` / `Quiescent`
  (P3 scheduling; enum present, no P1 behavior) / `Unloading`
  (transient transaction state). A region becomes collidable only
  when its statics are real (assigned shapes Ready, or derived
  terrain body registered, or derived zero-statics) **and** no
  captured-state restore is pending. No half-Active region exists.
- **Static derivation**: resident chunk `height_grid` (17x17,
  31.25 m cells) becomes a HeightField shape through the 002
  cook path and registers as a Static terrain body at the chunk
  corner origin with a deterministically derived BodyId
  (`terrain_body_id`: salt high word + biased-bijective ChunkCoord
  encoding; ordinary registration into the reserved salt namespace
  is rejected by name). Invalid grids (wrong size, non-finite)
  fail by name and leave the region StaticPending; no substitute
  geometry is ever fabricated. Chunk `resource_refs`/objects
  carry no collision shape source in `ChunkContent` and derive
  nothing (documented limit, not silent coverage).
- **Restore-on-activation**: region creation wakes
  dormant-registered bodies, then restores retained captured
  state (captured sleep preserved exactly). Restore is
  all-or-nothing: full prevalidation, register-all, controller
  attach with captured-state overwrite, reverse-unregister
  rollback on any failure. Restore failure leaves the region
  StaticPending with the captured state retained and retries at
  the next sync.
- **Unload transaction**: `Unloading` -> pending-teleport-commit
  check -> capture -> commit. Capture failure or a pending
  commit blocks the unload with `RegionUnloadBlocked` (named
  reason), the region restored to its previous state, nothing
  destroyed, no success event. Commit disposition by class:
  persistent homed bodies captured+unregistered; non-persistent
  homed bodies destroyed with `BodyUnloadedDestroyed` + counters;
  the derived terrain body removed with the region (never
  captured); coverage-only bodies (homed elsewhere) untouched.
  `ChunkStateCaptured` fires only at the commit point, before
  disposition; `RegionDeactivated` only after it.
- **Events distinguish request/prepare/commit**: `RegionActivated`
  (region created, StaticPending), `RegionStaticReady` (commit:
  collidable), `RegionRestored` (commit: restore applied, body
  count), `RegionUnloadBlocked` (prepare failed; nothing
  committed), `ChunkStateCaptured` / `BodyUnloadedDestroyed` /
  `RegionDeactivated` (commit facts in that order).
- **State v3** (section 11): controller state captured in
  `PhysicsCharacterRecord`; v2 states restore characters
  unattached (explicit migration).
- **Fault injection**: `RegionFaultInjection` (test seam through
  the real failure channels: capture, restore, derivation, and a
  during-sync hook for the nested-sync rejection).
- **Diagnostics**: `region_info()` / `region_infos()` expose
  per-region state, homed/registered body counts, terrain and
  restore status, last named failure, and generation coverage.
