# WF-M5-003 — WEFT BROADPHASE & SPATIAL QUERY: Interface Design & Spatial Structure Selection

- **Status**: Design APPROVED WITH CONDITIONS by GPT design review
  (`docs/reviews/M5_003_DESIGN_REVIEW.md`); production implementation
  complete under the seven binding rulings recorded there (Build
  `wf-0.6.0-daaeea1`); WF-M5-003 IMPLEMENTING pending GPT closing
  review — not VERIFIED until that review passes
- **Task**: WF-M5-003 (M5 WEFT WORLD PHYSICS)
- **Authority**: `docs/reviews/M5_002_CLOSING_REVIEW.md` (WF-M5-003 authorization, interface contracts, required tests, benchmarks, TD-M5-002-01..04)
- **Governing ADR**: `docs/adr/ADR-0012-physics-architecture.md` §5 (regions), §7 (threading), §9 (queries/WEFT BODY), §12 (M5/M6 contracts)
- **Code in this submission**: `include/weftforge/physics/broadphase.h`, `include/weftforge/physics/spatial_query.h`, `src/physics/broadphase.cpp` (contract types + pure functions, unit-tested), `benchmarks/broadphase_candidates.h`, `benchmarks/bvh_sah.h`, `benchmarks/heightfield_bounds.h` (bench/test-only candidates), `tests/test_physics_broadphase_design.cpp`, bench extensions in `apps/bench/main.cpp`
- **Explicitly not in the design submission**: the production broadphase pipeline inside `PhysicsWorld::step_once`, narrowphase, contact generation, dynamics. The production pipeline lands in the WF-M5-003 implementation phase (design approved with conditions, see §12); narrowphase/dynamics remain WF-M5-004/005. Nothing in this document claims simulation capability beyond broadphase candidacy and spatial queries.

## 1. Scope and boundaries

WF-M5-003 delivers two subsystems:

1. **Broadphase candidate generation** — given the registered bodies of a step, produce the set of body pairs that *might* collide, for WF-M5-004 narrowphase to test exactly.
2. **Spatial queries** — AABB / Overlap / Sphere / Ray Candidate / Shape Candidate queries for gameplay, WEFT BODY sweeps (WF-M5-006), and editor picking (ADR-0012 §12).

Boundaries (from the M5-002 closing review, binding):

- Broadphase screens candidates; it never proves collision. Narrowphase/contact/dynamics are not folded into 003.
- Candidate completeness outranks performance: a missed candidate is a failure; false positives are acceptable and measured.
- Ray support in 003 is **candidate screening only**. Exact ray-geometry intersection belongs to WF-M5-004+ and will be exposed under distinct names. Nothing in 003 is named or documented as a completed exact Raycast.
- All 003 query results are candidates (`SpatialQueryResultKind::Candidate` is the only kind). "Exact" in 003 means exact at the AABB-predicate level only (see §4).

## 2. Candidate generation contract

### 2.1 Input: immutable per-step snapshot

At step reconciliation (ADR-0012 §7 phase 1), `PhysicsWorld` builds a `BroadphaseInputSnapshot`:

```cpp
struct BroadphaseBodyInput {
  BodyId id;                                  // never reused (ADR-0012 §13)
  ShapeHandle shape;                          // WF-M5-002 content-addressed handle
  BodyType type;                              // Static / Dynamic / Kinematic
  BroadphaseAabb aabb;                        // tight world AABB, double precision
  bool unbounded_plane;                       // plane half-space (no finite AABB)
  Vec3 plane_normal; double plane_offset;     // solid where dot(n, p) <= offset
  world::ChunkCoord home_region;
  std::vector<world::ChunkCoord> registered_regions;  // sorted, unique, contains home
  CollisionFilter filter;                     // layer + mask (WF-M5-001)
  bool shape_ready;                           // shape cooked Ready at snapshot time
  bool region_active;                         // home region Active
  bool sleeping;
  bool character;                             // WEFT BODY capsule (WF-M5-006)
};
```

- The tight world AABB comes from WF-M5-002 `shape_world_bounds` under the body's current world transform (double precision; region-local float state is converted at the boundary per ADR-0012 §1/§2). Bounds are exact (vertex scans / analytic), never conservative approximations, so eligibility never depends on approximation error.
- The snapshot is canonicalized (bodies sorted by BodyId, duplicates removed, region lists sorted/unique) and validated (`validate_broadphase_snapshot`): sorted unique IDs, finite AABBs, finite non-zero plane normals, region lists containing the home region. Validation failures are named `InvalidArgument` errors; the snapshot is never silently repaired.
- The snapshot is immutable for the step. Mid-step registrations/unregistrations are queued and take effect at the next step boundary (existing WF-M5-001 semantics), so the index never observes a half-updated body set.

### 2.2 Output: normalized unique candidate pairs

```cpp
struct BroadphasePair { BodyId a; BodyId b; };  // invariant: a < b
```

- Every pair is normalized to `(min(BodyId), max(BodyId))` via `make_broadphase_pair` (self-pairs and invalid IDs yield `nullopt`).
- The output set is canonical: sorted by `(a, b)`, duplicates removed (`canonicalize_pairs`). It is **independent of worker count and task completion order**: per-region generation emits pairs into per-region buffers, the merge canonicalizes. WF-M5-004 therefore consumes a deterministic pair order, which the same-build determinism contract (ADR-0012 §4) requires.
- Raw candidate output is a superset of eligible tight-AABB-overlap pairs. False positives (candidates whose tight AABBs do not overlap, caused by fat AABBs / grid cells / endpoint ranges) are permitted and reported via `BroadphaseMetrics::false_positive_rate()`. **Missed candidates are forbidden** and gated by brute-force O(N²) reference tests (§8).

### 2.3 Participation rules (which pairs are solver candidates)

Solver candidacy requires **at least one Dynamic body**:

| Pair | Solver candidate | Reason |
|---|---|---|
| Dynamic–Dynamic | yes | both integrate |
| Dynamic–Static | yes | dynamic resolves against static |
| Dynamic–Kinematic | yes | dynamic resolves against kinematic |
| Static–Static | no (`StaticStaticPair`) | neither integrates; no solver work exists |
| Kinematic–Static | no (`NonDynamicPair`) | kinematic motion is scripted; interaction is via sweeps/queries (ADR-0012 §9), not the solver |
| Kinematic–Kinematic | no (`NonDynamicPair`) | same; character-vs-character is resolved by WEFT BODY policy (WF-M5-001 `CharacterInteractionPolicy`), not impulse solving |

Sleeping dynamics still generate candidacy (sleep is a solver state, WF-M5-005 decides skipping; broadphase must not hide a pair the solver needs to wake on). All bodies remain fully queryable regardless of solver participation (§4) — participation gates pair generation only.

**Kinematic–Dynamic boundary (design-review ruling 1, binding).**
The exclusion of Kinematic–Static and Kinematic–Kinematic pairs
must not be misread as excluding character–dynamic interaction.
Dynamic–Kinematic pairs **are** solver candidates: a WEFT BODY
character (Kinematic capsule) pushing a dynamic crate produces a
Dynamic–Kinematic pair that enters the solver candidate list, and
WF-M5-006 acceptance covers character–dynamic interaction
(push/block/event per `CharacterInteractionPolicy`). Kinematic
bodies interact with Static and other Kinematic bodies through
sweeps and queries (the character's own collide-and-slide), not
through impulse solving; Dynamic bodies resolve against Kinematic
bodies through the solver pairs generated here.

### 2.4 Special geometries

- **Planes** (`ShapeKind::Plane`, Static-only per WF-M5-002) have no finite AABB and never enter a finite spatial index. They live on a separate unbounded list. Plane candidacy is the exact half-space test `plane_aabb_candidate(normal, offset, aabb)` (minimum signed distance over the AABB's corners ≤ offset). A plane registers in its home region only; per region it is tested against that region's finite bodies (including border-registered bodies from neighboring regions). Plane–plane pairs are static–static and excluded.
- **Oversize / multi-region bodies** follow the WF-M5-001 rules unchanged: declared world AABB, multi-region registration by actual coverage (dynamic/kinematic extent ≤ 250 m, static ≤ 2000 m, cross-region interaction ≤ 500 m, ≤ 25 registered regions; oversize is a named `InvalidArgument` at registration). Broadphase presence exists in every registered region; unique physical identity is preserved (integrated only by the home region, WF-M5-005; presence elsewhere is read-only).
- **Pair ownership (refined during design testing)**: the WF-M5-001 seam `pair_owner_region` (home region of the smaller BodyId) is **not sufficient alone**: two AABBs can overlap entirely outside the smaller body's home region (e.g. a 120 m dynamic centered on a border overlapping a small body just across it — the overlap volume lies in the neighbor region, where the small body is registered but the owner region never sees it). The design-phase brute-force gate caught exactly this missed candidate. Production ownership is therefore the deterministic **shared-registration rule**: the smaller BodyId's home region if the other body is registered there, otherwise the smallest shared registered region (ChunkCoord order). Two overlapping AABBs always share ≥1 registered region (coverage registration includes the chunk of every AABB point), so exactly one region emits the pair — uniqueness and completeness both hold, and the canonical merge remains the final guard. `pair_owner_region` stays as the home-region preference inside this rule; the ADR-0012 amendment records the refinement.
- **Border band**: the 8 m border margin (ADR-0012 §5) is a residency/interaction-range parameter, not a correctness crutch: completeness follows from coverage registration + the shared-ownership rule, independent of the margin value.

**Ownership invariant (design-review ruling 2, binding and
testable).** For any two storage-eligible finite bodies whose
tight world AABBs overlap, the emitted candidate set contains
their normalized pair **exactly once**. Proof sketch: coverage
registration places each body in every region its AABB overlaps
(plus its home region), so two overlapping AABBs share at least
one registered region (the chunk containing any overlap point);
the shared-registration owner rule selects exactly one of the
shared regions deterministically (smaller BodyId's home if shared,
else the smallest shared region in ChunkCoord order); generation
in the owner region finds the pair (both bodies are present in
that region's trees and their fat AABBs overlap because tight
AABBs overlap and fat AABBs contain tight AABBs); generation in
every other shared region suppresses it by the same owner rule.
Plane pairs are generated once by the global plane pass (§2.4).
The invariant is gated by brute-force O(N²) reference tests,
including the permanent home-region counterexample regression:
a smaller-BodyId body whose AABB overlaps a neighbor-region body
entirely outside the smaller body's home region.

### 2.5 Index structure (selection summary; data in §7)

Production structure: **per-region hybrid** — static bodies in a per-region static AABB tree (bulk-built at region activation, refit/rebuilt on static change), dynamic/kinematic bodies in a per-region dynamic AABB tree with fat AABBs; pairs from dynamic-tree self-collision plus dynamic-vs-static tree queries, with eligibility (§3) applied during generation. Selection rationale and measured comparison: §7.

## 3. Unified filtering (single implementation)

All filtering lives in `broadphase.h` pure functions; pair generation and every query share them. There is exactly one rule set.

### 3.1 Body-level exclusion (`broadphase_body_exclusion`, ordered)

1. `InvalidBodyId` — zero/invalid BodyId.
2. `NoShape` — invalid ShapeHandle (body without collision).
3. `ShapeNotReady` — shape not in Ready state at snapshot time (Pending/Cooking/Failed/Cancelled). Not-Ready shapes are never valid collision objects; the region's `StaticPending` state (WF-M5-002) already surfaces this observably.
4. `RegionInactive` — home region not Active (streaming state).
5. `InvalidAabb` — non-finite or inverted AABB; for planes, non-finite/zero normal or non-finite offset.
6. `FilteredByClass` — body's collision class bit not in the context/query class mask.

### 3.2 Pair-level exclusion (`broadphase_pair_exclusion`, ordered)

1. `SelfPair` — same BodyId (also covers same-object compound sub-shape self-pairs: pair identity is body-level because solver islands are body-level; sub-shape expansion is narrowphase work in 004).
2. Body-level exclusions of both bodies.
3. Participation: `StaticStaticPair` / `NonDynamicPair` (§2.3).
4. `FilteredByLayerMask` — symmetric layer/mask: pair admitted only if `(a.layer & b.mask) != 0 && (b.layer & a.mask) != 0`.
5. `ForbiddenPair` — pair present in the context's forbidden-pair set (canonicalized, binary-searched).

`BroadphaseFilterContext` (class mask + forbidden pairs) is built once per step via `make_broadphase_filter_context` (forbidden pairs canonicalized at construction; invalid pairs rejected by name).

### 3.3 Query-level exclusion (`spatial_query_body_exclusion`)

Body-level rules with the query's class mask, then query self-exclusion (`exclude_body`), sleeping policy (`include_sleeping=false` excludes sleeping bodies, reported as `FilteredByClass`), then the symmetric layer/mask test against the query filter. Forbidden pairs are pair-level and do not apply to single-body queries.

## 4. Spatial query API

All queries run against the last completed index generation (§5) and return `SpatialQueryResult { hits, truncated, candidates_screened }`. Hits are canonicalized (`canonicalize_query_hits`): deduplicated by BodyId keeping the smallest sort key; ray results sorted by `(sort_key, BodyId)`, all others by BodyId; `max_results` truncation applied after sorting and reported via `truncated` (never silent).

| Query | Semantics | Exactness |
|---|---|---|
| `AabbQuery` | bodies whose index entry intersects the bounds (screening form; may include fat-AABB/cell false positives) | candidate |
| `OverlapQuery` | `AabbQuery` post-filtered to tight-AABB overlap | exact at AABB level, candidate at geometry level |
| `SphereQuery` | bodies whose tight AABB intersects the sphere (exact AABB/sphere predicate `aabb_sphere_intersects`) | exact at AABB level; **not** shape-sphere collision |
| `RayCandidateQuery` | bodies whose tight AABB the ray segment enters (slab test `ray_aabb_entry_distance`; sort key = AABB entry distance, 0 when origin inside; max distance honored) | candidate screening only; exact ray-geometry intersection is WF-M5-004 |
| `ShapeCandidateQuery` | query shape resolved to its exact world AABB via WF-M5-002 bounds (`shape_candidate_bounds`), then AABB candidate screening | candidate; plane query shapes take the half-space path and are rejected for AABB resolution with `Unavailable` |

Validators (`validate_*_query`) reject non-finite bounds/centers, negative radii/distances, zero/non-finite ray directions, invalid shape handles, non-finite orientations, and unknown class-mask bits — all named `InvalidArgument`.

`SpatialQueryIndex` is the abstract query surface; `BroadphaseIndex` is the abstract pair-generation surface. The implementation phase provides one concrete class implementing both over the selected structure.

## 5. Lifecycle and thread safety

### 5.1 Generation contract (design-review ruling 4, binding)

- **Generation lifecycle**: Published N → Build N+1 → Validate
  N+1 → Atomic Publish N+1. Building constructs a complete
  candidate generation (per-region static/dynamic trees, plane
  list, emitted pair set, metrics) without touching the published
  generation. Validation checks structural invariants (every
  storage-eligible body present exactly once per registered
  region in the correct tree; leaf fat AABBs contain tight AABBs;
  internal node AABBs contain children; emitted pairs sorted,
  unique, eligible, and tight-overlapping; metrics consistent).
  Only a fully validated generation is published, by a single
  pointer swap. Build failure, cancellation, validation failure,
  or capacity overflow discards the candidate; generation N stays
  published and fully queryable.
- **Query binding**: every query captures the published generation
  pointer once at entry and reads only that immutable generation
  to completion; the result records the generation ID it read.
  Queries issued during one step all bind to the same generation;
  the published structure is never switched or modified mid-step.
  A query concurrent with publication completes on the generation
  it captured (complete, never half-updated).
- **WF-M5-006 WEFT BODY timing**: character sweeps run in the
  step's query phase **after** broadphase generation N+1 (built
  from the step's reconciled snapshot, which already contains the
  step's migrated body positions) is published, and before
  narrowphase/solve consume the pair list. Sweeps therefore read
  current-step body positions from generation N+1, never a stale
  generation. Between steps, gameplay/editor queries read the
  last published generation (the state after the last completed
  step). WF-M5-003 provides no arbitrary mid-step structural
  mutation: body moves requested during a step take effect in the
  next step's snapshot and generation.
- **Capacity circuit breaker (ruling 3)**: `max_pairs` (0 =
  unbounded) budgets the emitted candidate pair count. If
  generation would emit more than the budget, generation fails
  with the named error `CapacityExceeded`; the incomplete set is
  not published and generation N remains valid. The failure
  report (`BroadphaseCapacityReport`) carries the exact emitted
  pair count (counting completes even when storage stops at the
  budget), the budget limit, the raw candidate count, and the
  sorted involved regions. Peak emitted count and capacity
  trigger count are recorded in metrics/stats. Budget changes are
  staged and take effect at the next step boundary. Capacity
  errors (`CapacityExceeded`) are distinct from allocation
  failures (`AllocationFailed`, raised only on actual allocation
  failure). Silent truncation and silent candidate loss are both
  forbidden; tests prove the old generation survives a capacity
  failure intact.
- **Movement**: a body's AABB update happens once per step from the snapshot (single writer per body — the reconciliation phase owns body state; ADR-0012 §7 phase 1 is serial). Structures with fat AABBs keep the leaf when the tight AABB stays inside; otherwise remove+insert. No object is updated by two tasks at once: parallel phases operate on disjoint region/body slices with deterministic merge.
- **Destruction**: unregistration is queued to the step boundary; the next generation simply omits the body. No queryable dangling references: query results carry BodyIds (never reused), and resolution of a stale BodyId is a named `NotFound`.
- **Region unload**: deactivation captures homed body state before destroy (WF-M5-001 rule), unregisters homed bodies, and the next step-boundary generation is rebuilt from the reconciled snapshot, which no longer contains those bodies in any region's tree or in query results. Coverage partitions are snapshot-derived: a region with no remaining registered bodies has no partition in the new generation; bodies homed in still-active regions keep coverage presence where their AABBs overlap. No dangling BodyIds and no duplicate references survive an unload, because generations are rebuilt from the snapshot rather than patched in place. Region activation symmetrically bulk-builds the region's static tree at the next generation build; static-set changes trigger a static-tree rebuild, dynamic changes update the dynamic tree incrementally (fat-AABB leaf retention, remove/insert on escape).
- **Not-Ready shapes**: excluded at snapshot build (`ShapeNotReady`); a shape becoming Ready mid-step joins at the next boundary. Async cook completion timing cannot leak into step contents (WF-M5-002 finalize-at-boundary discipline).
- **Cancellation**: index build/generation jobs are JobSystem tasks writing into per-region buffers; cancellation discards buffers and the previous generation stays published. A cancelled job never leaves a half-updated structure because publication is a single swap after all region buffers complete.
- **Queries during a step**: gameplay/editor queries issued between steps read the current published generation; the step's internal query phase (WF-M5-006 sweeps) reads the generation published for that step (§5.1). Arbitrary mid-step structural mutation is not supported in 003.

## 6. Integration with the WF-M5-001 pipeline

ADR-0012 §7 seven-phase step; 003 owns phase 2 and the query surface:

1. **Reconcile (serial)** — existing: shape boundary processing, region activation/deactivation, body migration. *003 addition*: build `BroadphaseInputSnapshot` from the reconciled body set; build/update the index generation; publish.
2. **Broadphase (parallel per region)** — *003*: per-region pair generation with owner filtering → canonical merge → `BroadphaseMetrics`. Output feeds phase 3.
3. **Narrowphase (parallel)** — WF-M5-004 consumes the canonical pair list.
4–7. Islands/solve/integrate/publish — WF-M5-005; unchanged by 003.

`PhysicsWorld::step_once` ordering today: solver-settings apply → `process_shape_boundary()` → body migration → `++step_index_` → `publish_snapshot()` → step-size apply. The implementation phase inserts snapshot+index build after migration and pair generation before `publish_snapshot()`, keeping the existing boundary semantics intact.

**Metrics interface (WF-M5-009 consumes)**: `BroadphaseMetrics` — generation ID and step index, bodies considered/excluded (with per-reason exclusion counts), raw candidate pairs (structure output after ownership), eligible raw pairs (after pair filtering), emitted candidate pairs (after tight filtering; equals the eligible tight-overlap count), false-positive pairs + rate (eligible raw pairs failing the tight test), peak emitted pairs, capacity trigger count, node visits, tree depths, memory bytes, build/update/generate/query milliseconds, query count and candidates screened, worker count. Recorded per step into `PhysicsStats` with the same reproducibility discipline as the M4 Observatory.

**Configuration**: `BroadphaseConfig { border_margin_m=8, fatten_margin_m=0.1, dynamic_fatten_velocity_scale=1.0, dynamic_fatten_max_margin_m=1.0, grid_cell_size_m=4.0, max_pairs=0 }` with named validation, staged to step boundaries. Static bodies use zero fat margin; dynamic/kinematic fat margin = base + speed × step × velocity scale, capped at the configured maximum (dense-scene experiments use base 0.02–0.05; the default 0.1 is a starting value, not a hard-coded global). `max_pairs` is the capacity circuit breaker of §5.1 (0 = unbounded): exceeding it fails generation with `CapacityExceeded` and never silently drops pairs.

## 7. Spatial structure benchmark & selection

### 7.1 Candidates implemented (real code, `benchmarks/broadphase_candidates.h`)

1. **Dynamic AABB tree** — fat AABBs (0.1 m margin), SAH-guided sibling choice, height rotations, remove/promote/refit; native pair generation by tree self-collision traversal.
2. **Sweep-and-Prune (SAP)** — x-axis endpoints, insertion-sort endpoint updates on move, active-set sweep with y/z tight test (generates exactly tight pairs; zero false positives by construction).
3. **Spatial hash grid** — hashed uniform cells (4 m default; 2/8 m sensitivity measured), bodies in all overlapped cells, >64-cell bodies to an overflow list, per-body stamp dedup.
4. **Hybrid static/dynamic** — statics in a dynamic AABB tree, dynamics/kinematics in a spatial hash; pairs = grid pairs + dynamic-vs-static tree queries.

All four run inside the same per-region wrapper (`RegionedIndex`): bodies registered per overlapped region, owner-region pair filtering, canonical merge; planes via the common exact plane pass. Parallel generation uses JobSystem per-region jobs and a uniform per-body query path (worker-scaling measurement). Correctness gate per scene×structure: raw ⊇ brute-force reference and tight-filtered == reference, plus AABB-query superset checks and 1/2/4/8-worker canonical-set equality. The gate runs in `weftforge_tests` (small scenes) and in `weftforge_bench` (full scenes, `BENCH broadphase.correctness` lines).

### 7.2 Scenes (deterministic, fixed seeds)

| Scene | Bodies | Character |
|---|---|---|
| static_heavy | 4,233 | 4,032 statics jittered grid over 3×3 regions + 200 dynamics + ground plane |
| dynamic_heavy | 3,501 | 3,000 dynamics/kinematics + 500 statics |
| dense_stack | 1,441 | 12×12×10 box stack, dense contacts, single region |
| cross_region_large | 344 | 13 large statics (300–1900 m), 30 large dynamics (60–240 m), 300 border bodies |
| extreme_aspect | 2,001 | long-thin AABBs (20–200 m × 0.1 m) on random axes |
| churn (flat) | 3,500→ | per round: delete 2%, insert 2%, move 20% (dynamic_heavy base) |

Metrics per scene×structure: build ms (median of 3), update ms/round and native generate ms (10 move rounds), regioned generate ms, 2000× AABB/sphere/ray query ms, raw/tight pairs, false-positive rate, memory bytes, node/cell visits, worst-round generate ms, worker 1/2/4/8 query-generation ms + consistency. Environment: Ubuntu 24.04 VM, 4 cores, g++ 13.3 Release; CPU numbers only (no GPU involvement; lavapipe irrelevant here).

### 7.3 Results

All structures passed the correctness gate in every scene: `missed=0`, tight-filtered candidates exactly equal to the brute-force reference, 1/2/4/8-worker canonical pair sets identical (`BENCH broadphase.correctness` lines, `docs/evidence/bench_m5_003d.txt`). Timings below are medians across two bench runs (each query/worker figure is itself a median of 3); the shared 4-core VM shows contention spikes in worst-round figures, so medians are the decision basis and worst-round values are reported as contention-affected. Units: ms. `gen` = regioned native generation; `update/rnd` = flat-structure move-all update round; queries = 2000 queries through the regioned index; `w1/w4/w8` = parallel per-body query generation.

**static_heavy** (4,233 bodies, 7 tight pairs)

| structure | build | update/rnd | gen | AABB q | sphere q | ray q | w1 | w4 | w8 | raw | fp | mem KB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| dynamic_aabb_tree | 3.26 | 0.26 | 0.74 | 2.12 | 1.81 | 4.18 | 3.69 | 5.97 | 4.51 | 7 | 0.000 | 2138 |
| sweep_and_prune | 2.73 | 0.43 | 0.57 | 39.04 | 14.51 | 42.09 | 93.18 | 81.01 | 82.85 | 7 | 0.000 | 1651 |
| spatial_hash_grid | 21.25 | 3.83 | 3.28 | 130.22 | 16.52 | 647.12 | 4.64 | 2.75 | 3.18 | 20 | 0.650 | 4820 |
| hybrid | 6.24 | 0.14 | 0.18 | 49.19 | 5.88 | 266.88 | 3.89 | 5.23 | 7.26 | 7 | 0.000 | 2983 |

**dynamic_heavy** (3,501 bodies, 88 tight pairs)

| structure | build | update/rnd | gen | AABB q | sphere q | ray q | w1 | w4 | w8 | raw | fp | mem KB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| dynamic_aabb_tree | 5.05 | 9.06 | 0.83 | 4.86 | 1.79 | 7.04 | 5.38 | 5.40 | 5.03 | 131 | 0.038 | 1873 |
| sweep_and_prune | 2.01 | 3.85 | 0.44 | 12.98 | 12.37 | 16.31 | 20.25 | 43.53 | 44.81 | 126 | 0.000 | 1382 |
| spatial_hash_grid | 6.49 | 2.66 | 50.97 | 89.28 | 9.29 | 364.51 | 5.72 | 7.96 | 11.97 | 43,011 | 0.997 | 3168 |
| hybrid | 6.00 | 1.55 | 1.13 | 20.57 | 10.87 | 311.54 | 3.34 | 2.30 | 3.41 | 120 | 0.217 | 2646 |

**dense_stack** (1,441 bodies, 1,553 tight pairs)

| structure | build | update/rnd | gen | AABB q | sphere q | ray q | w1 | w4 | w8 | raw | fp | mem KB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| dynamic_aabb_tree | 1.43 | 1.56 | 6.97 | 0.26 | 0.24 | 0.69 | 6.93 | 4.49 | 6.69 | 11,683 | 0.867 | 834 |
| sweep_and_prune | 0.83 | 13.05 | 2.86 | 9.47 | 5.99 | 10.11 | 53.38 | 53.62 | 74.91 | 1,553 | 0.000 | 616 |
| spatial_hash_grid | 1.10 | 0.46 | 77.91 | 9.99 | 2.66 | 105.47 | 14.08 | 12.30 | 13.04 | 78,325 | 0.980 | 654 |
| hybrid | 0.99 | 0.38 | 66.95 | 10.62 | 2.56 | 96.02 | 11.64 | 12.40 | 10.81 | 78,325 | 0.980 | 973 |

**cross_region_large** (344 bodies, 1,216 tight pairs)

| structure | build | update/rnd | gen | AABB q | sphere q | ray q | w1 | w4 | w8 | raw | fp | mem KB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| dynamic_aabb_tree | 0.33 | 0.15 | 1.21 | 2.23 | 1.98 | 2.68 | 0.86 | 0.84 | 1.16 | 2,196 | 0.000 | 237 |
| sweep_and_prune | 0.21 | 0.03 | 0.89 | 2.11 | 1.82 | 2.62 | 1.01 | 1.57 | 1.05 | 2,196 | 0.000 | 167 |
| spatial_hash_grid | 0.39 | 0.10 | 1.31 | 45.02 | 5.29 | 205.55 | 1.44 | 1.32 | 1.85 | 4,420 | 0.503 | 244 |
| hybrid | 0.46 | 0.12 | 0.75 | 17.59 | 6.47 | 221.63 | 1.94 | 1.80 | 2.08 | 1,907 | 0.362 | 333 |

**extreme_aspect** (2,001 bodies, 481 tight pairs)

| structure | build | update/rnd | gen | AABB q | sphere q | ray q | w1 | w4 | w8 | raw | fp | mem KB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| dynamic_aabb_tree | 1.63 | 1.42 | 2.56 | 3.18 | 2.28 | 5.22 | 4.86 | 2.97 | 4.34 | 510 | 0.055 | 1220 |
| sweep_and_prune | 1.10 | 0.27 | 0.78 | 10.75 | 9.23 | 14.20 | 20.95 | 15.56 | 14.45 | 482 | 0.000 | 879 |
| spatial_hash_grid | 25.22 | 15.32 | 45.50 | 69.25 | 10.08 | 402.00 | 17.19 | 9.25 | 8.92 | 71,449 | 0.993 | 6991 |
| hybrid | 11.03 | 7.25 | 13.16 | 49.49 | 8.00 | 256.56 | 15.18 | 7.66 | 8.24 | 31,184 | 0.985 | 5161 |

**Churn** (dynamic_heavy base; per round delete 2% / insert 2% / move 20%; correctness re-verified after churn, all `correct=1`): tree churn 0.82 ms + gen 1.09 ms; SAP churn 79.19 ms (endpoint insert/delete memmoves) + gen 0.56 ms; grid churn 0.53 ms + gen 17.99 ms; hybrid churn 0.58 ms + gen 1.46 ms.

**Grid cell-size sensitivity** (flat): dynamic_heavy at 2 m cells → 356 overflow bodies, 1,182,468 raw pairs, gen 163 ms; at 8 m → 0 overflow, 319 raw, gen 0.43 ms. dense_stack at 2 m → 31,690 raw; at 8 m → 253,296 raw. No single cell size serves both scenes; the overflow policy, not the cell lookup, dominates cost whenever body sizes vary.

**Worker scaling**: canonical results identical at 1/2/4/8 workers for every structure/scene. Absolute generation times at these scales (0.2–7 ms serial) leave little headroom: tree w4/w1 ≈ 1.0–1.6×, grid query path scales best (its per-body queries are cheap), SAP query path is intrinsically O(N) per query so parallel generation stays 15–90 ms regardless of workers. Parallel benefit grows with world size (more regions/bodies per job); the implementation parallelizes per region first, then per-body slices within large regions.

**Ray-query caveat**: bench ray screening uses segment-AABB queries (uniform across structures). Grid/hybrid ray costs (96–647 ms/2000) reflect segment-bounds cell enumeration + overflow inclusion, not a ray walk. Production `RayCandidateQuery` traverses the tree with slab tests directly; the tree's segment numbers (0.69–7.04 ms) already bound that cost from above.

### 7.4 Selection

**Selected: per-region dynamic AABB tree (dynamic/kinematic) + per-region static AABB tree (bulk-built at region activation, refit/rebuilt on static change)** — the hybrid division of labor with trees on both sides. (§2.5 summary matches this selection.)

Measured basis:

- The tree is the only candidate strong at **all three** 003 duties: generation (0.74–6.97 ms, within 2× of SAP's best), queries (AABB 0.26–4.86 ms/2000 — 4–60× faster than SAP/grid; ray 0.69–7.04 ms — 10–150× faster than grid/hybrid segment screening), and updates (0.15–9.06 ms/round; churn total lowest with generation included).
- False positives: tree fp ≤ 0.055 except dense_stack (0.867), where 0.1 m fat margins on 1 m boxes at 1.02 m spacing overlap every neighbor shell. Mitigation in implementation: fatten margin is configurable (`BroadphaseConfig::fatten_margin_m`, default 0.1); dense scenes use 0.02–0.05, trading update frequency for candidate quality; eligibility + tight filtering during generation keeps emitted pairs eligible-only, and `BroadphaseMetrics` reports the geometric fp rate so the trade stays observable. SAP's zero-fp advantage in dense scenes is real but does not outweigh its query weakness for a subsystem that must serve five query types.
- Static/dynamic split: static_heavy generation drops from 0.74 ms (single tree) to 0.18 ms (hybrid) because static–static work vanishes and dynamics query the static tree directly; the static tree also bulk-builds once per region activation instead of paying per-body inserts during streaming. Dynamics stay in a tree (not the grid) per the grid evidence below.
- Memory: tree 0.24–2.14 MB across scenes (regioned, includes body copies); SAP is leanest (0.17–1.65 MB) but the difference is not decision-grade at these scales.

**Rejected candidates (measured shortcomings)**:

- **Sweep-and-Prune**: best native generation (0.44–2.86 ms) and zero false positives, lowest memory — but it is a pair generator, not a query index: AABB queries cost 9–39 ms/2000 (O(N) endpoint scan), per-body parallel generation 15–93 ms (no worker scaling), churn insert/delete 79 ms/round (endpoint memmoves), dense-stack update 13.05 ms/round (long insertion-sort crossings). WF-M5-003 must deliver the query API on the same structure; SAP would force a second index for queries. Retained as a documented alternative generation strategy behind `BroadphaseIndex` if WF-M5-005 profiling ever shows tree generation dominating step time.
- **Spatial hash grid**: rejected as primary. False-positive rates 0.98–0.997 and generation 46–78 ms in dynamic/dense/extreme scenes at 4 m cells; extreme cell-size sensitivity (2 m → 1.18M raw pairs via 356 overflow bodies; 8 m fixes dynamic_heavy but breaks dense_stack with 253k raw pairs). Mixed body sizes (0.8 m dynamics beside 16 m statics beside 200 m slivers) defeat any single cell size, and the >64-cell overflow list degenerates to O(N) checks per body. Ray screening 105–647 ms/2000.
- **Hybrid (static tree + dynamic grid)**: inherits the grid's failures wherever dynamics dominate (dense_stack numbers identical to grid; extreme_aspect fp 0.985). The static-tree half is adopted; the grid half is not.

Production structure notes for the implementation phase: fat-AABB dynamic tree with SAH sibling choice + rotations (as benchmarked); static tree bulk-built via the same insertion path at activation (a top-down SAH bulk build is an implementation-phase optimization candidate, gated by the same correctness tests); per-region instances; eligibility applied during generation; ray queries traverse with slab tests; queries read the published generation (§5).

## 8. Implementation-phase test plan (mapped to the closing review's required tests)

| Required test (M5-002 closing review) | Design-phase evidence | Implementation-phase completion |
|---|---|---|
| Brute-force O(N²) reference, zero missed candidates | candidate gate in tests + bench (all structures/scenes) | production index gated identically on randomized sets incl. filter variations |
| Pair uniqueness: same-region/cross-region/multi-region/boundary | RegionedIndex owner filtering + canonical merge; cross-region test scene | production index same tests at scale |
| Large-object coverage of WF-M5-001 limits | cross_region_large scene (250 m dynamics, 1900 m statics) | + limit-boundary cases (exactly 250/2000 m, 25 regions) |
| High-frequency move/rotate/scale/create/destroy | churn bench + move/insert/delete unit test | rotation-driven AABB changes via real body transforms |
| Filter tests (layer/mask, classes, ignore lists, invalid) | pure-function unit tests (both layer/mask directions, forbidden, not-ready, inactive) | end-to-end through PhysicsWorld registration |
| Region streaming churn, no index residue | generation-rebuild design (§5) | load/unload cycles with residue assertions |
| 1/2/4/8-worker normalized pair-set equality | query-path consistency in tests + bench | native path consistency in production |
| Stress (mass static/dynamic/dense/cross-region) | bench scenes | + PhysicsWorld-level stress with step loop |
| Degenerate scenes (mass overlap, extreme aspect, dense stacks, huge queries) | dense_stack + extreme_aspect scenes; huge-query fallback in grid | + all-bodies-overlap scene, query larger than world |
| Query results vs brute-force reference | AABB-query superset checks in tests | all five query types vs reference |

## 9. Technical debt re-reviews

### 9.1 TD-M5-002-02 — HeightField registration scan

WF-M5-002 computes heightfield world bounds by scanning every grid vertex in `shape_world_bounds`; registration calls it per body (`shape_required_half_extents`). Re-review data (bench `heightfield.*` lines): cook time vs scan time vs registration cost at grids 64…1024, plus a tiled branch-and-bound prototype (`benchmarks/heightfield_bounds.h`: 16×16 tiles with exact local AABBs; per-axis bound-ordered exact vertex scans; result identical to the full scan — unit-tested across orientations).

Data (`BENCH heightfield.*`, medians; smooth+noise heights):

| grid | heights | cook ms | full scan ms (identity) | tiled ms | speedup (identity/yaw45/tilt) | vertices scanned | tile memory |
|---|---|---|---|---|---|---|---|
| 64 | 4,096 | 0.028 | 0.021 | 0.011 | 1.85 / 4.33 / 2.44 | 37–113%* | 1 KB |
| 128 | 16,384 | 0.108 | 0.081 | 0.034 | 2.41 / 6.98 / 4.32 | 9–53% | 4 KB |
| 256 | 65,536 | 0.440 | 0.334 | 0.076 | 4.45 / 7.92 / 6.31 | 2–26% | 16 KB |
| 512 | 262,144 | 1.771 | 1.441 | 0.435 | 3.32 / 3.09 / 3.81 | 0.6–13% | 64 KB |
| 1024 | 1,048,576 | 7.754 | 6.531 | 1.987 | 3.29 / 2.17 / 2.23 | 0.15–6.3% | 256 KB |

*64² identity scans 4,608 vertex visits across the six extrema searches (small grids amortize tile overhead poorly; absolute cost is 0.011 ms, immaterial).

Registration cost at 1024² (50 static bodies sharing one shape, cell 0.9 m): **18.0 ms/body** total registration, of which the bounds scan (`shape_required_half_extents` → full scan, 6.6 ms at cell 1.0) is the dominant repeatable term — paid **per body** even when shape and orientation repeat. Cook of the same field is 7.75 ms once. Exactness: tiled bounds match the full scan with max diff ≤ 6.1e-05 m (float result rounding; identity orientation exact 0), unit-tested across orientations.

**Implementation decision (design-review ruling 5)**: both parts land in the WF-M5-003 implementation phase: (1) tile AABBs (16×16 tiles) are built at cook time into `CookedShape` (256 KB at 1024², ~0.1% of height data) and the heightfield branch of `shape_world_bounds` uses tiled branch-and-bound — per-axis tile bounds from transformed tile-AABB corners (a valid upper bound under any rotation), exact vertex scans only in tiles that can still beat the current extremum, so the result is exact and never under-covers; (2) required half extents are cached per (shape handle, orientation) in a bounded LRU cache (configurable capacity, default 256 entries; evictions counted in stats) so repeated registrations pay the scan once and arbitrary rotations cannot grow memory without bound. Randomized tests compare production bounds against an independent full-scan reference across orientations and grid shapes. The debt remains OPEN pending the 003 closing review ("implementation complete, pending closing-review closure").

### 9.2 TD-M5-002-03 — BVH median-split vs SAH

Baseline: WF-M5-002 median-split BVH (centroid nth_element, leaf ≤8, depth ≤32). Prototype: binned-SAH builder (`benchmarks/bvh_sah.h`, 16 bins, same node layout, leaf cost model). Compared on uniform displaced grid (80k tris), clustered (40k), sliver (40k): build ms, node count, depth, bytes, ray-candidate node visits + triangle candidates per ray (10k rays, candidate-level only).

Data (`BENCH bvh`, two runs; node visits/candidates are deterministic, build/ray ms are medians of 5 under VM contention):

| scene | build ms median→SAH | nodes | depth | bytes | visits/ray | ray ms | candidates/ray |
|---|---|---|---|---|---|---|---|
| uniform_grid (80k) | ~88 → ~178 | 32,767 → 26,495 (−19%) | 14 → 14 | 1.31 MB → 1.06 MB | 9.6 → 8.2 (−15%) | ~40 → ~10 | 0.53 = 0.53 |
| clustered (40k) | ~58 → ~111 | 16,383 → 14,679 (−10%) | 13 → 21 | 655 KB → 587 KB | 42.0 → 23.5 (−44%) | ~112 → ~78 | 15.05 = 15.05 |
| sliver (40k) | ~61 → ~107 | 16,383 → 15,589 (−5%) | 13 → 19 | 655 KB → 624 KB | 4,586 → 4,042 (−12%) | ~21.4 s → ~18.3 s | 4.42 = 4.42 |

Candidates per ray are identical (both BVHs are exact candidate screens; SAH changes traversal cost, not results). SAH build costs ~1.8–2× the median split (paid once at cook); traversal improves 12–44% by visits and memory drops 5–19%. The sliver scene degrades both builders (4,586 visits/ray: long overlapping triangles defeat any bounds hierarchy; SAH recovers only 12%) — recorded honestly: sliver-heavy meshes remain a known weak case for triangle-mesh queries regardless of builder, and WF-M5-004 narrowphase cost there is bounded by candidate counts (4.42/ray), not visits alone.

**Implementation decision (design-review ruling 6)**: binned SAH (16 bins) becomes the preferred triangle-mesh BVH builder in WF-M5-003 production cook. **Fallback rules**: when SAH finds no paying split for a node above the leaf threshold, that node is split by the deterministic median-split rule and the fallback is counted on the cooked shape; depth is capped at 32 (nodes at the cap become leaves); after building, the BVH is validated (triangle order is a permutation, leaf ranges partition the triangle set, child indices valid, depth ≤ 32, node bounds contain their triangles) — a validation failure rebuilds the whole BVH with the median-split builder and records the fallback; a median-build validation failure is a named `Internal` cook error, never a silently invalid structure. The cooked shape records builder kind, depth, and fallback count. SAH vs median candidate sets (AABB and ray screening) are consistency-tested for equality, and sliver-scene metrics (visits/ray, depth, build time) remain separately reported in the benchmark. The debt remains OPEN pending the 003 closing review.

TD-M5-002-01 (cook source retention) and TD-M5-002-04 (cook single-job) remain scheduled for WF-M5-009/010 re-review and are untouched by this design.

## 10. Design-review rulings (formerly open questions)

GPT design review (`docs/reviews/M5_003_DESIGN_REVIEW.md`) ruled
APPROVED WITH CONDITIONS. The seven open questions were resolved
as the seven binding rulings transcribed there:

1. Participation rules approved, with the Dynamic–Kinematic
   pushing boundary made explicit (§2.3).
2. The 8 m band is a residency/interaction parameter only;
   completeness = coverage registration + shared registration +
   deterministic ownership, with the exactly-once invariant and
   the permanent home-region counterexample regression (§2.4).
3. `max_pairs` is a named `CapacityExceeded` failure, not a
   record-only tripwire (§5.1).
4. Query generations approved conditionally, with the full
   generation lifecycle and WF-M5-006 sweep timing specified
   (§5.1).
5. TD-M5-002-02 implemented in this phase; debt stays OPEN
   pending closing-review closure (§9.1).
6. TD-M5-002-03 implemented in this phase (SAH preferred,
   median fallback); debt stays OPEN pending closing-review
   closure (§9.2).
7. Structure selection approved: per-region static tree +
   dynamic tree (fat AABBs) + unbounded Plane list +
   shared-registration ownership (§7.4). Benchmark data supports
   this engineering selection; universal optimality is not
   claimed.

## 11. Honesty boundaries

- WF-M5-003 is IMPLEMENTING until its closing review passes; the
  design approval does not mark anything VERIFIED and does not
  release WF-M5-004.
- Benchmark numbers are local CPU measurements on the stated VM
  (shared 4-core VM; medians reported, worst rounds
  contention-affected); they are not GPU numbers and not
  commercial-engine comparisons.
- Candidate structures in `benchmarks/` remain bench/test-only
  comparison baselines; the production structure lives in
  `src/physics/` and is re-gated by the production test suite.
- Broadphase output is candidacy only: no narrowphase, contact,
  or dynamics capability is claimed by WF-M5-003.

## 12. Implementation record (WF-M5-003 production phase)

Production implementation (`ProductionBroadphaseIndex` in
`src/physics/production_broadphase.cpp`, integrated into
`PhysicsWorld::step_once` phase 2) follows this design as amended
by the rulings above:

- Step-boundary reconciliation builds the immutable snapshot from
  WF-M5-002 exact shape bounds (double world AABBs; plane
  half-spaces transformed exactly); per-region static trees
  (zero fat margin, bulk-built, rebuilt on static-set change)
  and dynamic trees (per-body fat margins, incremental
  insert/update/remove) are updated into a candidate generation;
  candidate generation applies ownership, eligibility, and tight
  filtering during generation; the validated generation is
  atomically published and its pair set exposed to WF-M5-004.
- The five candidate queries execute against the published
  generation (tree slab traversal for rays; exact half-space
  tests for planes) and record the generation they read.
- TD-M5-002-02: cook-time heightfield tile hierarchy + tiled
  branch-and-bound exact bounds + bounded (shape, orientation)
  extents LRU cache. TD-M5-002-03: binned-SAH mesh BVH with
  deterministic median fallback and post-build validation. Both
  debts remain OPEN pending the closing review.
- `BroadphaseMetrics` is productionized into `PhysicsStats`
  (raw/eligible/emitted pairs, false-positive rate, generation
  and capacity counters, tree depths, node visits, memory,
  timings) for WF-M5-009.
