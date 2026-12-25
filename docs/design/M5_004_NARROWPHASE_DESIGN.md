# WF-M5-004 Narrowphase & Contact Generation — Design (G1 Contract Freeze)

- Status: FROZEN for Phase A implementation (2026-12-08)
- Authority: `docs/reviews/M5_003_CLOSING_REVIEW.md` (WF-M5-003
  VERIFIED; WF-M5-004 admitted with mandatory requirements),
  ADR-0012 sections 1, 2, 4, 5, 7, 10, 12, 13
- Phase A scope: contract freeze + core shape pairs (Sphere, Box,
  Capsule, Plane) + manifold system + filter/failure semantics +
  teleport invalidation interface + PhysicsWorld stage 3.
- Phase B scope (later task): ConvexHull / TriangleMesh /
  HeightField / Compound pairs, exact ShapeCast/Overlap, full
  eight-scene matrix, benchmarks.

## 1. Computation frame

Narrowphase geometry runs in **region-local float space**
(ADR-0012 sections 1-2): each pair is computed in the local frame
of its deterministic pair-owner region (`shared_pair_owner_region`,
WF-M5-003). Body world positions (double) convert through
`to_region_local(position, owner_origin)`; orientations are float
quaternions. Region extents are <= ~1000 m around the origin, so
float ulp stays <= 6.1e-5 m, far below the 5 mm contact slop.

Published contact data is world-space: `ContactPoint::position` is
a double `WorldPosition`; normals are unit float vectors in world
axes (rotation-only quantity, frame-independent). Local anchors
(`anchor_a`, `anchor_b`) are shape-local float points so WF-M5-005
can re-derive world contact points after motion and judge contact
persistence without trusting stale world coordinates.

The standalone pair API (`collide_pair`) operates in one shared
float frame supplied by the caller (positions are float `Vec3`);
PhysicsWorld converts region-local results to world space. The
geometry code never sees world doubles, which keeps the 100 km
rebase test exact: identical local geometry at any world offset
produces bit-identical local results.

## 2. Contact data contract (frozen)

```cpp
struct ContactPoint {
  world::WorldPosition position;   // world-space contact point
  Vec3 normal;                     // unit, A -> B (section 3)
  float penetration_depth = 0;     // >= 0, finite
  float separation = 0;            // signed: <0 penetrating, 0 touching, >0 gap
  Vec3 anchor_a;                   // shape-local point on A
  Vec3 anchor_b;                   // shape-local point on B
  std::uint32_t feature_id = 0;    // section 5 encoding
  std::uint32_t sub_shape_a = 0;   // compound child index (0 = not compound)
  std::uint32_t sub_shape_b = 0;
};

struct ContactManifold {
  BroadphasePair pair;             // canonical (a < b)
  std::uint64_t manifold_id = 0;   // section 5 rebuildable identity
  std::uint64_t generation_id = 0; // broadphase generation consumed
  std::uint32_t shape_revision_a = 0;  // cook version of A's shape
  std::uint32_t shape_revision_b = 0;
  Vec3 normal;                     // manifold main normal (deepest point's)
  std::vector<ContactPoint> points;    // 1..max_points, canonical order
};
```

Invariants (validated before publication; violation is a named
failure, never a published manifold):

- `normal` is finite and unit length within `normal_length_tolerance`
  (renormalized once at generation; a normal that cannot be
  reliably normalized is `NarrowphaseFailed`).
- `penetration_depth` finite, `>= 0`; `separation` finite;
  `penetration_depth == max(0, -separation)` within float rounding.
- `position` finite (all three doubles).
- Points are deduplicated, reduced to the cap, and sorted by
  `(feature_id, position.x, position.y, position.z)` — canonical
  order independent of worker count and generation path.
- `points.size()` in `[1, max_points_per_manifold]`.

### Contact threshold semantics

A pair produces a manifold when its signed separation
`<= contact_threshold_m` (config, default 0.002 m). Points with
`separation > 0` are proximity points: `penetration_depth == 0`,
and they exist so WF-M5-005 can warm-start and apply speculative
handling; they are never reported as penetrating. Separation
`> contact_threshold_m` yields `NoContact`. Tangency
(`separation == 0`) yields a depth-0 contact. The threshold is a
generation parameter recorded in metrics, not a tolerance used to
mask geometric error: separation itself is computed exactly (within
float arithmetic) and reported per point.

## 3. Normal convention (frozen)

- The manifold normal points **from body A to body B**, where A is
  `pair.a` (the smaller BodyId of the canonical pair). Moving B
  along `+normal` increases separation; moving A along `-normal`
  increases separation.
- The geometry layer computes each unordered shape pair in one
  canonical internal order and flips normal + anchors when the
  caller's A/B order differs. Input order never changes semantics:
  `collide_pair(B, A)` returns the same depth/separation, negated
  normal, swapped anchors, and feature-id components swapped.
- `ContactManifold::normal` is the normal of the deepest point
  (ties broken by canonical point order). Per-point normals may
  differ (e.g. box corner regions); consumers must not assume all
  point normals equal the manifold normal.

## 4. Shape-pair support matrix (G1 freeze)

Legend: **A** = Phase A implemented + tested; **B** = Phase B;
**X** = excluded by construction (never reaches narrowphase).

| Pair | Status | Strategy |
|------|--------|----------|
| Sphere-Sphere | A | analytic center distance |
| Sphere-Plane | A | analytic signed distance |
| Sphere-Box | A | closest point (clamp); inside -> min-axis exit |
| Sphere-Capsule | A | segment-point closest |
| Box-Plane | A | corner signed distances (<=4 points) |
| Box-Box | A | SAT 15 axes; face-axis -> reference-face clipping; edge-edge -> segment-segment closest |
| Capsule-Plane | A | segment endpoint distances (1-2 points) |
| Capsule-Capsule | A | segment-segment closest; near-parallel overlap -> 2 points |
| Capsule-Box | A | feature enumeration (endpoint-box, segment-edge, segment-face) + SAT penetration |
| Plane-Plane | X | planes are Static-only; S-S never candidacy. Direct call: disjoint half-spaces -> NoContact; overlapping solids -> ContactGenerationFailed (no finite manifold exists) |
| Hull-* | B | GJK distance + EPA penetration; face clipping for manifolds |
| Mesh-* | B | BVH traversal to triangle pairs; triangle vs shape analytic |
| HeightField-* | B | tile/cell traversal; cell triangles vs shape |
| Compound-* | B | child-pair decomposition, sub-shape identity preserved |
| Mesh-Mesh, Mesh-HeightField | B | BVH/cell pair traversal |

Capability boundary (Phase A): a candidate pair involving a
Hull/Mesh/HeightField/Compound shape returns `NarrowphaseFailed`
with a message naming the unsupported pair — an explicit, counted
failure, never `NoContact` and never a substituted shape. (In
practice Phase A worlds register only core shapes; the failure path
is still implemented and tested.)

Phase B (section 16) implements every **B** row: the final
support matrix is all 21 kind pairs, with Plane-Plane keeping
its Phase A ruling.

Mesh/HeightField remain surface shapes: they never back Dynamic
bodies (WF-M5-002 rule, unchanged).

## 5. Feature identity (frozen encoding)

`feature_id = (feature_a << 32) | feature_b` (Phase A froze an
8/8 packing; Phase B widened it to 32/32 — section 16.2 —
because hull/mesh feature spaces exceed 256 entries; the
feature indices below are unchanged), where `feature_a` is
the feature index on pair.a's shape and `feature_b` on pair.b's.
Feature indices are stable for identical geometry state:

- Sphere: 0 (surface point toward partner; no discrete features).
- Plane: 0.
- Capsule: 0 = segment interior (side), 1 = end cap at `-Y`
  (segment start), 2 = end cap at `+Y` (segment end). Determined by
  the closest-point parameter: exactly at an endpoint (within
  `feature_endpoint_epsilon`) -> cap feature, else side.
- Box: vertices 0..7 (bit pattern x=1,y=2,z=4 of the +half side),
  edges 8..19 (axis-major: edges parallel to X: 8..11, Y: 12..15,
  Z: 16..19, ordered by the two fixed-sign bits), faces 20..25
  (+X,-X,+Y,-Y,+Z,-Z). Clipping carries vertex provenance: a
  clipped polygon vertex originating from incident-face vertex `v`
  keeps feature `v`; intersection points created on incident edge
  `e` carry feature `e`.

`manifold_id` is a rebuildable identity: FNV-1a 64-bit over the
canonical byte encoding of `(pair.a, pair.b, sub_shape_a,
sub_shape_b, sorted feature_ids)`. Identical geometry state
regenerates the identical id; WF-M5-005 may use it for warm-start
matching but must revalidate anchors before trusting it.

## 6. Manifold construction (frozen rules)

1. Generate raw points with the pair strategy (section 4).
2. Drop points whose separation `> contact_threshold_m`.
   Then apply the **relative band**: only points within one
   `contact_threshold_m` of the deepest point belong to this
   contact patch (strict: `separation < min_separation +
   contact_threshold_m`, the deepest point itself always kept).
   Without the band, a thin shape's far-side features sitting
   exactly at the threshold would publish phantom points on the
   wrong side of the shape. (Implementation amendment,
   WF-M5-004 Phase A: found by the 2 mm thin-box test.)
3. **Dedup**: points closer than `dedup_epsilon_m` (default
   5e-4 m) collapse to the deeper one (ties: smaller feature_id,
   then lexicographic position). Deterministic regardless of
   generation order: sort first by the canonical key, then sweep.
4. **Reduce** to `max_points_per_manifold` (default 8, validated
   `[1, 32]`) by deterministic farthest-point selection: seed with
   the deepest point (ties by canonical key), then repeatedly add
   the point maximizing the minimum distance to the selected set
   (ties by canonical key). This maximizes covered contact area
   deterministically; no randomness, no hash order.
5. Sort by canonical key; compute manifold normal from the deepest
   point.

Face-contact coverage: box-box face clipping yields the true
intersection polygon (up to 8 vertices); reduction to 8 keeps all
of them in the common case. Edge/corner contacts yield 1 point —
the algorithm never expands them into a fabricated area.

## 7. Filter pipeline (frozen order)

Narrowphase re-validates every candidate pair (broadphase filtering
is candidacy, not final eligibility; state may have changed):

1. **Body validity**: both BodyIds valid and registered in this
   PhysicsWorld -> else `InvalidInput` (unregistered) /
   `FilteredOut(InvalidBodyId)`.
2. **Generation binding**: pair set generation must equal the
   generation the caller bound -> else `StaleGeneration`.
3. **Shape validity**: shape handle valid, cook version current
   (`shape_revision` match), cooked shape present -> stale version
   is `InvalidInput` naming both versions; uncooked is
   `FilteredOut(ShapeNotReady)`.
4. **Layer/Mask**: symmetric rule, same predicate as broadphase
   (`broadphase_pair_exclusion`) -> `FilteredOut(FilteredByLayerMask)`.
5. **Participation**: D-D/D-K/D-S proceed; K-S/K-K/S-S ->
   `FilteredOut(StaticStaticPair|NonDynamicPair)`.
6. **Forbidden pairs / class mask**: via the same
   `BroadphaseFilterContext` -> `FilteredOut(ForbiddenPair|...)`.
7. **User filter callback**: `NarrowphaseConfig::pair_filter`
   (optional `std::function<bool(BodyId, BodyId)>`, called with
   canonical order; returning false -> `FilteredOut(UserFilter)`;
   a throwing callback is caught and reported as
   `NarrowphaseFailed`, never propagated into the step).
8. **Geometry**: pair strategy -> `NoContact` or raw points.
9. **Manifold construction**: section 6 -> manifold or
   `ContactGenerationFailed`.

Steps 1-7 reuse the centralized broadphase predicates where they
exist (no divergent second implementation); narrowphase adds only
the registry/revision/generation checks broadphase cannot see.

## 8. Failure semantics (frozen)

Per-pair outcome kinds (`NarrowphaseOutcome`):

| Outcome | Meaning | Step effect |
|---------|---------|-------------|
| `Contact` | manifold generated | published |
| `NoContact` | geometry executed, separation > threshold | none |
| `FilteredOut` | excluded by section 7 steps 1-7 (reason recorded) | none, counted |
| `InvalidInput` | illegal input (NaN transform, stale shape version, unregistered body, invalid sub-shape) | **hard failure** |
| `StaleGeneration` | bound generation != published generation | **hard failure** |
| `CapacityExceeded` | manifold/point capacity exceeded | **hard failure** |
| `AllocationFailed` | allocation failure during generation | **hard failure** |
| `NarrowphaseFailed` | geometry algorithm cannot judge (degenerate input, unnormalizable normal, unsupported pair) | **hard failure** |
| `ContactGenerationFailed` | geometry judged contact but manifold construction failed (validation invariant violated) | **hard failure** |

**Failure atomicity**: the step's manifold set is built in a
temporary buffer. Any hard failure discards the buffer: the
previously published contact set stays in effect unchanged,
`narrowphase_status()` returns the named error, metrics count the
failure, and a `NarrowphaseGenerationFailed` event is emitted.
No partial set is ever published. `NoContact`/`FilteredOut` are
per-pair outcomes, not step failures.

Capacity: `max_manifolds` (default 65536; 0 = unbounded is
rejected at validation — capacity must be explicit) and
`max_points_per_manifold` (default 8). Counting completes before
the failure is reported (the report carries the reached counts),
mirroring the broadphase capacity contract.

## 9. Tolerances (centralized, frozen defaults)

All tolerances live in `NarrowphaseConfig`; no scattered literals
in geometry code.

| Field | Default | Role |
|-------|---------|------|
| `contact_threshold_m` | 0.002 | max separation that still generates points |
| `dedup_epsilon_m` | 0.0005 | point dedup distance |
| `normal_length_tolerance` | 1e-3 | unit-length acceptance before renormalize/fail |
| `feature_endpoint_epsilon` | 1e-6 | capsule cap vs side feature boundary (segment parameter) |
| `parallel_axis_epsilon` | 1e-6 | near-parallel axis detection (squared sine) |
| `sat_axis_epsilon` | 1e-9 | degenerate SAT axis (near-zero cross product) skip bound |
| `max_points_per_manifold` | 8 | reduction cap (validated [1,32]) |
| `max_manifolds` | 65536 | step manifold capacity (validated >= 1) |

Config changes are validated and staged to step boundaries like
broadphase config (event `NarrowphaseConfigChanged`). The active
config is queryable; benchmarks record it.

Stability contract: with identical inputs the output is bit-stable
(same-build determinism, ADR-0012 section 4). Micro-perturbation
contract (tested): perturbing a body by <= 1e-4 m changes point
count by at most the points whose separation crosses the threshold
band, and never flips the manifold normal by more than the
geometric feature change implies (test bounds: resting box-box
normal deviation < 1e-3 rad over 100 steps; slow-slide normal
step-to-step change < 0.05 rad).

## 10. Teleport invalidation interface (frozen)

```cpp
enum class ContactInvalidationReason {
  TeleportCommitted,
  BodyDestroyed,
  ShapeChanged,
  WorldInstanceChanged,
  RegionUnloaded,
};
Status PhysicsWorld::invalidate_contacts(BodyId body,
                                         ContactInvalidationReason reason);
```

Semantics:

- Removes every published manifold containing `body` from the
  contact cache, counts them per reason, emits
  `ContactsInvalidated` (event body = the body). Idempotent:
  invalidating a body with no manifolds is a successful no-op
  (counted as an invalidation call with 0 removals).
- Unknown BodyId -> `NotFound` (named, not silent).
- The next narrowphase stage regenerates contacts from current
  state; invalidated manifolds never reappear from cache.
- **Commit-boundary rule**: invalidation happens only at/after a
  teleport commit. `PhysicsWorld::set_body_position` is a teleport
  (its contract says so) and invalidates with
  `TeleportCommitted` immediately. The WORLD-001 transaction layer
  (E stage) will call `invalidate_contacts` from its commit path;
  its prepare phase must not call it — that discipline is enforced
  by the WORLD-001 adapter contract and tested here at interface
  level (prepare-simulated no-call leaves cache intact; commit
  call clears exactly the body's manifolds; a failed/aborted
  transaction that never calls it leaves source contacts valid).
- Automatic invalidation: `unregister_body` -> `BodyDestroyed`;
  `deactivate_region` -> `RegionUnloaded` for bodies homed there;
  `set_shape_cook_version` -> `ShapeChanged` for all bodies (their
  shape revisions are stale); `restore_chunk_state` ->
  `WorldInstanceChanged` for restored bodies (state replaced).
- BodyIds are never reused (M4 identity), so a stale manifold can
  never attach to a different body; the cache is keyed by canonical
  pair and purged on every path above regardless.

## 11. Pipeline integration (stage 3)

`step_once` order: solver-settings boundary -> shape boundary ->
migration -> **broadphase stage (publish generation)** ->
**narrowphase stage** -> snapshot publication.

Narrowphase stage:

1. Apply staged narrowphase config (event on change).
2. If `broadphase_status()` is not ok, skip generation: keep the
   previous contact set, set narrowphase status to the broadphase
   error propagated as `StaleGeneration`-class failure (the bound
   generation did not advance), emit `NarrowphaseGenerationFailed`.
   Bookkeeping proceeds; candidacy failure never corrupts state.
3. Bind `generation_id = broadphase_generation().generation`;
   build per-body narrowphase inputs from the registry (cooked
   shape pointer, region-local transform in the pair-owner frame is
   computed per pair from world doubles + owner origin).
4. Run pairs (parallel over pair index when workers > 1; per-pair
   results merged in canonical pair order — identical output for
   any worker count, ADR-0012 section 7).
5. On success atomically replace the published contact set and the
   cache; on hard failure keep the old set (section 8).

Published access: `contact_manifolds()` returns the published set
(canonical order, immutable snapshot semantics via shared_ptr swap
like transform snapshots); `narrowphase_status()`,
`narrowphase_metrics()`, `contact_manifold(pair)` cache lookup.

## 12. Exact ray queries (Phase A subset)

`raycast_shape(shape, local_transform, ray)` returns the nearest
exact hit (distance, point, normal, feature_id) for Sphere, Box,
Capsule, Plane; other kinds return `NarrowphaseFailed` naming the
kind (Phase B). `PhysicsWorld::raycast_exact` screens with the
broadphase ray-candidate query, exact-tests candidates, and
returns hits sorted by (distance, BodyId) with the generation id.
A ray whose origin is inside a shape reports the exit hit:
`started_inside = true`, distance = exit distance, point = exit
point, normal = outward surface normal at the exit point. A ray
origin exactly on the surface counts as outside (entry distance 0
hit).
ShapeCast/Overlap exact semantics are Phase B.

## 13. Metrics (NarrowphaseMetrics)

Pairs considered; per-outcome counts (contact/no-contact/filtered
by reason class/invalid/stale/capacity/allocation/narrowphase-
failed/generation-failed); manifolds published; points published;
max points in one manifold; peak manifolds; generation failures;
invalidations per reason + manifolds removed; stage time ms;
worker count; bound generation id. Mirrored into `PhysicsStats`
for WF-M5-009.

## 14. Testing map (Phase A)

- Per pair (section 4 A rows): intersect/tangent/separate numeric
  assertions (normal, depth, separation, position, anchors,
  feature ids) + independent reference (analytic formulas /
  sampling reference in test code) + A/B swap symmetry.
- Manifold: dedup, reduction cap + coverage (face contact keeps
  corner coverage), canonical order, manifold_id rebuildability.
- Filter: each section-7 step observable; user callback accept/
  reject/throw.
- Failure: NaN transform -> InvalidInput; stale generation;
  capacity overflow keeps old set; unsupported pair (Hull) ->
  NarrowphaseFailed; plane-plane overlap ->
  ContactGenerationFailed.
- Invalidation: five reasons; prepare/commit simulation;
  set_body_position auto-invalidation; unregister/deactivate/
  cook-version paths; idempotence; NotFound.
- Stability: resting 100 steps invariant; micro-perturbation
  bounds; slow slide/rotate normal continuity; repeated
  contact/separation; negative + 100 km-offset coordinates;
  extreme proportions (thin box 1e-3, long capsule 100 m).
- Integration: PhysicsWorld stage order, worker 1/2/4/8 identical
  manifold sets, stats/events, raycast exact vs analytic.

## 15. Phase A implementation record (2026-12-08)

Implemented in commit `22d4899` (Build ID `wf-0.6.0-22d4899`):
`include/weftforge/physics/narrowphase.h`,
`src/physics/narrowphase.cpp`, PhysicsWorld stage-3 integration,
`tests/test_physics_narrowphase.cpp` (31 cases / 4501 assertions,
`[narrowphase]` tag, all passing at commit time).

Deviations and refinements found during implementation (contract
unchanged; mechanics recorded for the closing review):

- **Relative band** in manifold post-processing (section 6,
  amended above): points must lie within one threshold of the
  deepest point. Found by the 2 mm thin-box-on-plane test, where
  the far-side corners sat exactly at the threshold.
- **Box-box incident-face selection** searches all six faces for
  the most anti-parallel outward normal (an early version only
  considered positive axes and clipped a side face; caught by the
  face-coverage test).
- **Capsule-box two-point witnesses** come from the
  segment/face-rectangle overlap interval ends, checked per face
  directly; the single closest witness can classify as an edge
  at exact face boundaries and must not decide the manifold shape.
- **Segment-box closest enumeration** includes a segment-interior
  vs face-interior candidate (projection-interval clip); endpoint
  and corner enumeration alone overestimates distance for a
  segment passing parallel above a face.
- **Orientation edits invalidate** (`set_body_orientation` →
  `TeleportCommitted`): a committed transform edit makes old
  manifolds stale exactly like a position edit.
- **Raycast range translation**: `RayQuery.max_distance_m = 0`
  (unbounded) is translated to a large finite range for
  broadphase screening, which takes the range literally.
- **Test reference correction**: the capsule-box sampling
  reference uses SDF distance only while the segment is outside
  the box and a double-precision SAT depth once the segment
  passes through it; the SDF minimum underestimates true
  penetration depth for an embedded segment. Production values
  were correct in both disputed cases.

Phase B leftovers (unchanged from section 4): Hull/Mesh/
HeightField/Compound pairs (GJK/EPA + BVH/cell traversal +
compound decomposition with sub-shape identity), exact
ShapeCast/Overlap, the full eight-scene matrix with independent
references, and narrowphase benchmarks for WF-M5-009.

## 16. Phase B implementation record (2026-12-09)

Implemented in `src/physics/narrowphase_convex.cpp` (+ internal
header `src/physics/narrowphase_internal.h` shared with the Phase
A translation unit), PhysicsWorld exact-query additions, and
`tests/test_physics_narrowphase_convex.cpp`. WF-M5-004 remains
IMPLEMENTING pending the GPT closing review.

### 16.1 Algorithms and references

- **GJK distance** over Minkowski-difference support mappings,
  with closest-feature enumeration over the simplex (point /
  segment / triangle / tetrahedron-containment by signed-volume
  barycentric test). Sphere and capsule cores enter as vertex
  sets with a radius expansion (Minkowski sum with a ball), so
  one convex path serves Sphere/Box/Capsule/Hull/Triangle cores.
  Termination: duplicate support point, non-positive progress,
  or non-decreasing distance; the iteration cap
  (`gjk_max_iterations`, default 64) yields `NarrowphaseFailed`,
  never a guessed verdict.
- **EPA penetration** (expanding polytope with horizon
  reconstruction). Termination: support point already in the
  polytope, or expansion gap within `1e-6 * max(1, depth)`.
  The initial tetrahedron comes from the GJK simplex; when the
  simplex is a segment/face through the origin (face-face
  contact), horizon expansion repairs the degenerate initial
  polytope instead of reporting a false touch.
- **Hull topology cache**: edges/adjacency derived from cooked
  hull data are cached by content fingerprint (vertex/face
  counts + FNV-1a over all vertex/face data), never by pointer,
  so the engine's persistent cache cannot serve stale topology
  after a shape is freed. Surface-validation verdicts are
  pointer-keyed and cleared at each engine run boundary.
  Thread-safe (mutex-guarded); results are identical with or
  without cache hits (pure function of shape content).
- **Manifolds**: reference-face clipping (Catto) with coplanar
  face gathering (triangulated planar regions produce one patch,
  `face_coplanar_epsilon`), clip provenance features on the
  incident side, reference-face feature on the reference side,
  and the GJK/EPA witness point always included so the deepest
  point attains `-depth` exactly. Edge-edge / vertex contacts
  keep the single witness (no fabricated area). Capsule-face
  contacts use segment/face interval witnesses.
- **Analytic hull pairs**: Hull-Plane (support vertices on the
  min-distance face, coplanar gathering), Sphere-Hull
  (face-plane distances; inside -> nearest-face exit).
- **Surfaces**: shape-vs-triangle via the convex path with
  signed-plane semantics for sphere/capsule (a center behind
  the triangle plane inside the prism is pushed back out the
  front side, matching Phase A sphere-plane); mesh candidates
  from the cooked BVH, heightfield candidates from cell ranges;
  mesh-mesh / mesh-heightfield / heightfield-heightfield via
  triangle-triangle SAT (push-out depth) with vertex-in-prism
  and edge-crossing witnesses. Surface-surface contact means
  the surfaces cross or touch; parallel offset surfaces are
  separated by their gap. Degenerate (zero-area) triangles —
  rejected at cook since WF-M5-002 — still get a segment-core
  fallback if a hand-built shape carries one. Hand-built
  surfaces are validated (indices, BVH ranges, finite data)
  and fail by name; a missing BVH falls back to a linear scan,
  never a silent empty candidate set.
- **Compound**: child-pair decomposition; every point carries
  `sub_shape = child_index + 1` (0 = not a compound child,
  preserving the Phase A default) on both sides, mixed into
  `manifold_id`. Nested compounds, null children, empty
  compounds, and non-finite child transforms are
  `InvalidInput`; child hard failures propagate.
- **Exact queries**: `raycast_shape` completed (hull Cyrus-Beck,
  mesh/heightfield front-face Moller-Trumbore over BVH/cells,
  compound child decomposition with sub-shape reporting);
  `overlap_pair` (exact signed separation; surfaces via the
  pair machinery); `shapecast_pair` via GJK conservative
  advancement (128-advance cap -> named failure; started-
  overlapping reported at distance 0). Cast shapes: Sphere /
  Box / Capsule / ConvexHull / Compound supported;
  TriangleMesh / HeightField / Plane cast shapes are named
  `InvalidArgument` (surfaces are not cast volumes).
  `PhysicsWorld::overlap_exact` / `shapecast_exact` screen with
  the 003 broadphase, test exactly in region-local frames, and
  sort hits by (separation, BodyId) / (distance, BodyId).
- Literature (algorithms reimplemented from descriptions, no
  third-party source copied): GJK — Gilbert, Johnson & Keerthi
  (1988), Johnson subalgorithm distance; EPA — van den Bergen,
  "Proximity Queries and Penetration Depth Computation on 3D
  Game Objects" (GDC 2001); reference-face clipping — Catto,
  "Modeling and Solving Constraints" (GDC 2009) / Box2D
  manifold generation; closest-point feature tests — Ericson,
  "Real-Time Collision Detection" (2005), ch. 5.

### 16.2 Contract amendments (Phase B)

- **feature_id packing widened 8/8 -> 32/32 bits**
  (`(feature_a << 32) | feature_b`; helpers `feature_id_a/b`).
  Hull and mesh feature spaces exceed 256 entries; Phase A
  feature indices themselves are unchanged. Hull features:
  vertex `v`, edge `V + e`, face `V + E + f` (edges = sorted
  unique face-edge pairs; triangulation diagonals whose
  adjacent faces are coplanar report as the merged face).
  Mesh/heightfield features: `tri * 7 + sub` (0 face, 1-3 edge
  opposite vertex sub-1, 4-6 vertex sub-4). `LocalRayHit` and
  world ray hits carry the same packing plus `sub_shape`.
- **Config additions** (validated): `shapecast_epsilon_m`
  (1e-4), `gjk_max_iterations` (64), `epa_max_iterations`
  (256), `max_triangle_pairs` (2^20 -> `CapacityExceeded`),
  `face_coplanar_epsilon` (1e-4).
- **Support matrix final**: all 21 kind pairs supported.
  Plane-Plane keeps the Phase A ruling (disjoint ->
  NoContact; overlapping solids -> ContactGenerationFailed).
  Mesh-Mesh is supported for queries and direct calls
  (static-static pairs never enter solver candidacy, but the
  pair function is exact).

### 16.3 Eight-scene matrix (G5)

All 24 cells pass (test case "eight-scene matrix",
`tests/test_physics_narrowphase_convex.cpp`): each cell checks
outcome, separation against the analytic reference (tolerance
5e-3), normal direction (< 0.05 rad), and minimum point count.

| Scene | Penetrating | Tangent | Separated |
|-------|-------------|---------|-----------|
| sphere-sphere | -0.2, 1 pt | 0, 1 pt | +0.3 |
| sphere-plane | -0.1, 1 pt | 0, 1 pt | +0.2 |
| box-box face | -0.1, >=4 pts | 0, >=4 pts | +0.2 |
| box-box edge-corner | -0.157, 1 pt | 0, 1 pt | +0.3 |
| capsule-plane | -0.05, 1 pt | 0, 1 pt | +0.25 |
| capsule-capsule | -0.1, >=2 pts | 0, >=2 pts | +0.2 |
| hull-hull | -0.1, >=4 pts | 0, >=4 pts | +0.25 |
| compound-compound | -0.1, 1 pt | 0, 1 pt | +0.2 |

Independent cross-validation beyond the matrix: 240 random
hull-hull poses vs a double-precision SAT reference (depth /
normal) and a feature-enumeration distance reference
(separation); sphere-triangle vs an analytic reference;
capsule-box Phase A SAT path vs the unified GJK/EPA path over
200 random poses including deep penetration (separations agree
within 5e-3, normals within 0.2 rad — the Phase A path is
retained; no divergence found that would justify replacing
it).

### 16.4 G1-G8 self-check

- **G1 contract freeze**: section 2-10 contract unchanged
  except the recorded Phase B amendments (16.2).
- **G2 basic geometry**: all pairs produce finite, normalized
  outputs or named failures (failure-semantics test).
- **G3 point/normal/depth**: analytic + SAT + sampling
  references per pair family (16.3).
- **G4 manifold dedup/stability**: Phase A reduction reused;
  hull face patches cover the contact area (coverage
  assertions); worker counts 1/2/4/8 and 60 repeated steps
  produce byte-identical manifolds in a hull/compound/mesh
  world.
- **G5 eight scenes**: 24/24 (16.3).
- **G6 generation/capacity/failure atomicity/region
  lifecycle**: `max_triangle_pairs` -> `CapacityExceeded`;
  GJK/EPA caps -> `NarrowphaseFailed`; invalid sub-shapes ->
  `InvalidInput`; Phase A generation/lifecycle tests still
  pass.
- **G7 teleport invalidation**: Phase A tests pass; hull and
  compound bodies ride the same stage-3 path (world test).
- **G8 PhysicsWorld integration + regression**: stage-3
  manifolds for hull/compound/mesh bodies verified; full
  suite 412 cases / 366,733 assertions PASS, narrowphase tag
  45 / 7,183, CTest 15/15, clean build zero warnings
  (evidence `docs/evidence/m5_004b_*`).

### 16.5 Benchmarks

Measured by `bench_narrowphase()` in `weftforge_bench` on the
build VM (x86_64 CPU, 4 shared cores; lavapipe irrelevant —
physics is CPU work; numbers are VM CPU timings, not GPU
performance). The VM is shared with concurrent agent builds;
each evidence file records the load average at run start
(run 1: 4.95, run 2: 3.58 after a VM restart), so absolute
timings are inflated by contention and P99 tails especially
so. The dense-stack scene (257 bodies, 8x8x4 box/hull stack
at 0.999 m spacing on a mesh ground, step 1/60 s, 1 thread)
is gated by an O(N^2) reference contact set (missed = 0
required) before its timings count; both runs pass the gate
(2,356 reference contacts = 2,356 world manifolds, 11,288
points, 2,356 candidates). Two runs are recorded in
`docs/evidence/m5_004b_bench_run1.txt` and
`m5_004b_bench_run2.txt`. Transcribed key numbers (run 2,
20,000 samples per pair):

| Pair | P50 ns | P95 ns | P99 ns | Points/call |
|---|---:|---:|---:|---:|
| sphere-sphere | 290 | 301 | 311 | 1 |
| box-box | 1,382 | 1,543 | 1,582 | 4 |
| capsule-capsule | 561 | 571 | 601 | 2 |
| capsule-box | 1,082 | 1,101 | 1,132 | 2 |
| hull-hull | 18,417 | 21,542 | 32,479 | 5 |
| hull-box | 16,564 | 25,718 | 49,374 | 4 |
| hull-capsule | 7,512 | 10,987 | 28,573 | 3 |
| sphere-mesh | 1,302 | 1,352 | 1,842 | 1 |
| box-mesh | 15,102 | 23,925 | 39,799 | 6 |
| hull-mesh | 22,123 | 33,911 | 59,399 | 7 |
| compound-compound | 12,288 | 13,971 | 27,902 | 1 |

Queries (run 2): raycast_hull P50 5,829 ns; raycast_mesh
421 ns; overlap_hull_box 16,525 ns; shapecast_sphere_box
3,275 ns; shapecast_box_mesh 8,983 ns. Dense stack full
step (broadphase + narrowphase, 257 bodies / 2,356 pairs):
P50 89.4 ms, P95 104.0 ms, P99 109.6 ms (run 1: 85.1 /
134.7 / 162.8 ms) — dominated by hull-involved pairs at
~16-22 µs each on this contended VM; the engine's persistent
hull-topology cache (content-fingerprinted, 16.1) amortizes
topology builds across pairs/steps. Memory: cooked cube hull
432 B, ContactManifold 96 B, ContactPoint 88 B. Honest
bound: at these per-pair costs a 2,356-pair dense step does
not fit a 16.7 ms frame on this VM; sleeping/islands and
solver-side pair pruning are WF-M5-005 scope, and unloaded
hardware numbers remain NOT VERIFIED.

### 16.6 Defects found and fixed during Phase B

- EPA false "touching" exit when the GJK simplex is a segment
  through the origin (face-face contact): initial tetrahedron
  faces at distance 0 short-circuited to depth 0. Fixed by
  letting horizon expansion decide (16.1).
- EPA non-convergence on tetrahedron pairs: float noise made
  EPA re-add the same support vertex; fixed with the
  duplicate-support termination + 1e-6 relative gap tolerance.
- GJK false containment on near-coplanar simplexes: face-plane
  tests with near-zero normals reported the origin inside;
  fixed with signed-volume barycentric containment.
- Triangle-triangle depth read 0 for crossing surfaces: the
  interval-overlap formula underestimates push-out depth when
  one projection contains the other (generic for
  zero-thickness triangles); fixed to the push-out formula
  (Phase A box-box already used the radii form).
- Clipped-point separations did not attain `-depth` when the
  EPA normal differed from the reference face normal; fixed
  by plane-projection counterparts plus always including the
  GJK/EPA witness point.
- Triangulation diagonals reported as hull edges (feature
  identity + manifold shape); coplanar-diagonal promotion to
  the merged face.
- Hand-built meshes without a BVH silently produced no
  candidates; linear-scan fallback + named validation errors
  (out-of-range indices previously read out of bounds).
- Surface raycasts were double-sided; now front-face only,
  matching the signed contact semantics.
- GJK separated-path normal vanished for a box corner exactly
  on a 40 m ground quad's diagonal: reconstructing the normal
  from barycentric witnesses (`witness_b - witness_a`) lost
  it to float cancellation at large frame coordinates with a
  ~1e-6 m distance. Fixed by deriving the normal from the
  Minkowski-space closest point (`-closest.point / dist`),
  which is exact; regression test in
  `test_physics_narrowphase_convex.cpp`. Found by the stack
  benchmark's correctness gate (two pairs failed generation,
  correctly publishing nothing, until fixed).
