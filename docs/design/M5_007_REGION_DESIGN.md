# WF-M5-007 — Physics Region & World Partition Integration: Design

- Status: DESIGN PHASE (admitted for design only at WF-M5-006
  closing review 2026-12-09; implementation admission requires this
  design to pass GPT design review first)
- Task: WF-M5-007 (M5 WEFT WORLD PHYSICS)
- Authority: `docs/reviews/M4_VERDICT.md` (M5 sequence, 14 gates,
  11 hard failures), `docs/adr/ADR-0012-physics-architecture.md`
  §2 (coordinates/rebase), §5 (region model, large-object rules),
  §7 (threading phases), §11 (persistence hooks), §12 (interfaces)
- Governing contracts inherited unchanged: WF-M5-003 generation
  publication + shared-registration exactly-once pair ownership
  (`docs/design/M5_003_BROADPHASE_DESIGN.md` §2.4/§5.1), WF-M5-004
  contact invalidation reasons incl. `RegionUnloaded`, WF-M5-005
  step-boundary teleport commits + global islands + sleep/wake
  (`docs/design/M5_005_SOLVER_DESIGN.md`), WF-M5-006 character phase
  placement (`docs/design/M5_006_BODY_DESIGN.md` §2.1), WORLD
  E-004/E-005 teleport contracts (`docs/design/WORLD_001_TELEPORT_DESIGN.md`
  §18/§19)
- Explicitly not in this submission: any implementation code. This
  document is the design-review input; §14 defines the phased
  implementation plan that becomes admissible only after design
  approval.

## 1. Scope, non-goals, and boundaries

WF-M5-007 formally integrates the physics region lifecycle with the
M4 world partition/streaming system. The seams already exist
(ADR-0012 §5 step-boundary reconciliation, `sync_regions`,
capture/restore hooks); 007 turns them into a complete, tested
contract covering:

1. Region lifecycle state machine bound to partition residency,
   including static-collision readiness from real chunk content
   (heightfield statics wiring — the seam `mark_region_static_ready`
   explicitly reserves for 007).
2. Cross-region bodies and contacts: home-region migration,
   boundary crossing continuity for dynamic bodies and WEFT BODY
   characters, island behavior across regions and across unloads.
3. Unload disposition: what happens to every class of body when its
   home region unloads, with zero silent state loss.
4. Physics-side budget and capacity under multiple load centers,
   with honest named failure instead of silent truncation.
5. Region-level quiescence (sleep) distinguished from streaming
   unload.
6. Vertical (Y) region rebase triggering, and end-to-end proof that
   render floating-origin rebase never perturbs physics.

Non-goals (owned elsewhere, interfaces reserved in §12):

- Persistence file format, save migration, and the quantified
  stack-restore regression: WF-M5-008. 007 defines *when* capture
  and restore happen and guarantees the in-memory round-trip;
  008 owns serialization.
- Observatory presentation and benchmark reporting: WF-M5-009.
  007 defines and emits the region metrics 009 consumes.
- Integrated acceptance: WF-M5-010.
- Joints/constraints as a feature: no M5 task owns joint
  implementation (005 scope note). 007 defines the cross-region
  constraint *suspension contract* (§6.4) so a future joint module
  inherits region semantics instead of inventing them; it does not
  implement joints.
- Physics-driven residency demand (physics asking the partition to
  load chunks): reserved for the M7 `WorldStreamingInterestLease`
  generalization. In 007 physics remains a residency *consumer*;
  the only demand path is the existing teleport protection-center
  mechanism owned by the teleport service (§9).
- Networking, vehicles, soft bodies: unchanged non-goals.

Boundary against WF-M5-001..006 (what 007 may and may not change):

| Module | 007 relationship |
|---|---|
| 001 architecture | Implements ADR-0012 §5/§11 as written; any deviation found necessary during implementation returns as an ADR amendment before code, per ADR consequences |
| 002 shapes | Consumes cook lifecycle for region statics; no shape-contract change |
| 003 broadphase | Consumes generations and pair ownership; region lifecycle must preserve generation integrity (never patch a published generation); capacity semantics (`CapacityExceeded`) extended, not redefined |
| 004 narrowphase | Consumes `invalidate_contacts(RegionUnloaded)`; no contact-contract change |
| 005 solver | Islands stay global (§6.3 analysis); sleep/wake rules unchanged except the unload wake-relevance rule (§6.3), which is additive and test-gated |
| 006 WEFT BODY | Character phase placement unchanged; 007 adds border-crossing continuity guarantees and character unload disposition (§8) |

## 2. Current-state audit (what exists, what is missing)

Read-only audit of the tree at design time (`src/physics/physics_world.cpp`,
`include/weftforge/physics/physics_world.h`, `physics_region.h`,
`src/physics/rigid_solver.cpp`, `include/weftforge/world/partition.h`):

**Exists and is relied on:**

- `PhysicsRegion` with `RegionState {StaticPending, Active}`,
  500 m-snapped origin, `rebase_y` math (no trigger wired).
- `activate_region` / `deactivate_region`: deactivation captures
  homed persistent bodies (`capture_locked`, home-region only,
  BodyId-sorted), unregisters homed bodies with
  `RegionUnloaded` contact invalidation, releases region static
  shape references, destroys the region. Activation wakes bodies
  whose current chunk matches the region.
- `sync_regions(partition)`: diffs `partition.loaded_chunks()`
  against active regions; activates new regions (Y anchor from
  chunk height-grid median); deactivates departed regions, with
  one deferral rule already implemented — a region containing a
  body with a queued step-boundary teleport commit is deferred to
  the next sync so the commit applies first (005/E-005 coupling).
- Body migration at step boundaries (`migration_pending`,
  `BodyMigrated` event, BodyId order), including a second migration
  pass after teleport commits so a teleported body's home settles
  in the same step.
- Dormant bodies: a body whose home region is inactive stays
  registered, is excluded from snapshots and broadphase
  (`RegionInactive` exclusion), and participates again on
  activation.
- `generation_covers_region(coord)`: published-generation region
  coverage proof consumed by E-004 landing validation.
- Islands are **global**: `compute_islands` union-finds over all
  solver bodies from dynamic–dynamic contact edges (including
  dormant-pair edges), ordered deterministically by smallest
  BodyId. There is no per-region island structure to merge or
  split; §6.3 builds on this.
- Partition side: multi-center demand with union unload,
  hysteresis, budgets (`max_loaded_chunks`, `max_bytes`),
  round-robin fairness, dirty-unload protection hooks
  (`is_dirty`/`on_before_unload`), demand introspection
  (`chunk_demanded`, `chunk_centers`, `CenterStats`).

**Missing (the 007 work):**

1. `sync_regions` returns `void` and discards activation/
   deactivation statuses (`(void)` casts). Failures are invisible:
   a failed activation or deactivation currently has no named
   error, no event, and no retry semantics. This violates the
   project's named-failure discipline and is the first fix.
2. No capture-failure path: `capture_locked` cannot fail today
   (pure in-memory copy). Once 008 serializes, capture can fail;
   ADR-0012 §11 requires capture failure to block deactivation.
   007 defines the blocking contract and a fault-injection seam
   now, so 008 inherits it.
3. Activation does not restore captured state. `restore_chunk_state`
   exists but nothing calls it on region activation; the host must
   know to take captured state and restore it manually. The
   activate→restore ordering, atomicity, and failure behavior are
   undefined.
4. Region statics are not wired to chunk content: nothing builds a
   HeightField shape from `ChunkContent.height_grid` and assigns
   it via `assign_region_static_shapes`. A region activated by
   `sync_regions` today has no terrain collision unless the host
   wires shapes manually.
5. No region budget: partition budgets bound chunk residency, but
   physics has no bound on active regions, bodies, or per-region
   load, and no admission priority when demand exceeds capacity.
6. No region quiescence state: a region whose islands all sleep
   is indistinguishable from a busy one in stats and scheduling.
7. `rebase_y` has no trigger; a region whose bodies migrate
   >1000 m vertically keeps a stale Y anchor indefinitely.
8. Unload disposition for non-persistent bodies and attached
   characters is implicit (non-persistent bodies are unregistered
   without capture; character controller state is dropped with the
   body record). Neither has an event, a counter, or a test.
9. Character border crossing is untested: 006 sweeps read the
   step generation (which includes neighbor-region bodies via
   coverage registration), but no acceptance test walks a character
   across a 500 m border, steps up across it, or verifies event
   continuity (no spurious Landed/GroundLost at the seam).
10. The activation wake rule and ADR-0012 §11 restore-asleep rule
    are in tension: `activate_region` wakes resident dynamics,
    while §11 requires bodies asleep at capture to restore asleep
    and not wake without cause. §5.3 resolves this by body origin
    (restored-from-capture vs dormant-registered).

## 3. Region lifecycle state machine

### 3.1 States

```
                 sync: chunk resident, budget admits
  Absent ───────────────────────────────────▶ StaticPending
    ▲                                              │ all assigned
    │                                              │ statics Ready
    │                                              ▼
    │                                           Active ◀──┐
    │                                              │      │ wake trigger
    │                          all homed islands   ▼      │
    │                          asleep + no awake  Quiescent
    │                          character              │
    │                                              │ sync: chunk departed
    │                                              ▼ (or explicit deactivate)
    └────────────── capture ok ◀────────────── Unloading
                      (region destroyed)        │ capture fails /
                                                │ pending teleport commit
                                                └──▶ back to previous
                                                     state (named error /
                                                     deferral event)
```

Plus one orthogonal admission outcome: a resident chunk whose
activation is refused by budget stays **Absent** with a recorded
deferral (§7); it is not a state, it is a sync-report entry, so
`region_state()` keeps its current two-value-plus-quiescent
semantics and absent regions still answer `NotFound`.

`RegionState` gains `Quiescent` and `Unloading` values. Existing
consumers treat `Active` as "collidable"; `Quiescent` is also
collidable (its statics and sleeping bodies remain in the
published generation — quiescence is a scheduling/observability
property, §3.3), and `static_ready()` returns true for both.

### 3.2 Transition rules (all at step boundaries)

- **Absent → StaticPending**: during `sync_regions` (host-called
  between steps) or explicit `activate_region`. The region object
  is created, region statics are derived from chunk content and
  assigned (§5.2), captured state restore is attempted (§5.3).
  The region enters the *next* step's broadphase snapshot only
  after restore completes; a region activated after the last
  publish is not generation-covered until the next publish
  (existing `generation_covers_region` semantics, unchanged).
- **StaticPending → Active**: at a step boundary when every
  assigned static shape is Ready (existing
  `process_shape_boundary` transition + `RegionStaticReady`
  event). A failed/cancelled static shape keeps the region
  StaticPending and emits `RegionStaticFailed` once per assignment
  (existing). Bodies homed in a StaticPending region are dormant
  for dynamics (existing `RegionInactive` broadphase exclusion
  treats non-Active as inactive; 007 keeps this: StaticPending
  regions do not integrate dynamics against unfinished statics —
  ADR-0012 §6: never silently treat pending statics as empty
  space; the state is observable in stats and events).
- **Active → Quiescent**: evaluated at step end (after sleep
  update): every island with at least one homed body is asleep,
  no attached character is homed in the region awake, and no
  teleport commit targets a homed body. Emits `RegionQuiescent`.
  **Entry condition (amendment 2026-12-09, ratified at the 007
  overall closing review, `docs/reviews/M5_007_CLOSING_REVIEW.md`):
  Quiescent entry additionally requires a non-empty homed
  population. An Active region with no homed bodies stays Active;
  it does not enter Quiescent.** Rationale: quiescence is a
  scheduling/observability signal about a resident population's
  cost; an empty region has no population to schedule, and keeping
  it Active keeps budget accounting and wake semantics unambiguous.
  Empty-region Quiescent support is *not* claimed; if a future
  module needs it, its lifecycle/wake/budget/unload semantics must
  be verified separately before the entry condition changes.
- **Quiescent → Active**: any wake trigger (§3.3) at a step
  boundary. Emits `RegionWoken` with the trigger reason.
- **Active/Quiescent/StaticPending → Unloading**: during
  `sync_regions` when the chunk left residency, or explicit
  `deactivate_region`. Unloading is a *transient* state inside
  one sync call: capture → disposition (§6.5) → unregister →
  release statics → destroy. It is observable via events and the
  sync report, never a resting state across steps.
- **Unloading → previous state**: capture failure or a pending
  teleport commit for a homed body aborts the unload; the region
  remains fully operational, the abort is a named error in the
  sync report plus a `RegionUnloadBlocked` event with reason.
  Retried at the next sync. There is no partial unload.

Deterministic ordering: within one sync, activations process in
ChunkCoord order, then deactivations in ChunkCoord order (the
current implementation already iterates `std::map` order for
deactivations; 007 pins both orders and the activation-before-
deactivation order, which matters when a body teleports between
two regions in the same sync window).

### 3.3 Quiescence semantics (region sleep ≠ unload)

Quiescence is deliberately conservative — it must never change
simulation results, only scheduling and observability:

- A Quiescent region's bodies remain in every published generation
  exactly as before (generation coverage, queries, landing
  validation unchanged). Pair generation for dormant pairs is
  already skipped at constraint build by 005; quiescence does not
  remove pairs from the broadphase set.
- What quiescence skips: static-tree rebuild checks for the region
  (statics cannot change while quiescent — any static assignment
  wakes the region first), and per-region metrics recomputation
  beyond counters. Dynamics cost for sleeping islands is already
  near-zero by island sleep; quiescence's value is observability
  (009) and a truthful "this region costs nothing" signal for
  budget accounting (§7).
- Wake triggers: body registered/migrated/teleported into the
  region; impulse or velocity set on a homed body; an awake island
  in a neighboring region gains a contact edge to a homed body
  (cross-region island wake relevance, §6.3); character attaches
  or receives input while homed; static shapes reassigned;
  explicit `wake_region` (new API, §4).
- Quiescence never unregisters, captures, or destroys anything.
  Unload is the only path that removes state, and it requires
  residency departure. A test (§13 R11) proves a quiescent region
  survives arbitrary steps with bit-identical body state and
  wakes correctly on each trigger.

## 4. Public API and data ownership

### 4.1 New / changed API (PhysicsWorld)

```cpp
struct RegionSyncReport {
  std::uint64_t step_index = 0;              // step the sync precedes
  std::vector<ChunkCoord> activated;         // sorted
  std::vector<ChunkCoord> deactivated;       // sorted
  std::vector<ChunkCoord> deferred_budget;   // resident, refused by budget
  std::vector<RegionUnloadBlock> unload_blocked;  // coord + reason + Status
  std::vector<RegionSyncFailure> failures;   // coord + named Status
  std::size_t regions_active = 0;            // post-sync counts
  std::size_t regions_quiescent = 0;
  std::size_t regions_static_pending = 0;
};

// Replaces void sync_regions. Host calls between steps (or before
// the first step). Calling it while a step executes is impossible
// by construction (single-threaded host driving; §5.4) — the
// contract is documented, and reentrant calls from partition
// callbacks are rejected with Unavailable (§10).
Result<RegionSyncReport> sync_regions(const WorldPartition& partition);

struct RegionBudgetConfig {
  std::size_t max_active_regions = 0;    // 0 = unbounded
  std::size_t max_bodies_total = 0;      // 0 = unbounded (registered, all regions)
  std::size_t max_bodies_per_region = 0; // 0 = unbounded (homed bodies)
};
Status set_region_budget(const RegionBudgetConfig& config);  // staged to next sync
RegionBudgetConfig region_budget() const;

struct RegionInfo {
  ChunkCoord coord;
  RegionState state;
  WorldPosition origin;                  // incl. current Y anchor
  std::size_t bodies_homed = 0;
  std::size_t bodies_registered = 0;     // coverage presence incl. neighbors' bodies
  std::size_t islands_homed = 0;         // islands with >=1 homed member
  std::size_t islands_awake = 0;
  std::uint64_t activated_step = 0;
  std::uint64_t static_ready_step = 0;   // 0 while pending
  std::uint64_t activation_wait_ms = 0;  // residency -> Active (009 input)
  bool generation_covered = false;
};
Result<RegionInfo> region_info(ChunkCoord coord) const;
std::vector<RegionInfo> region_infos() const;  // sorted by coord

Status wake_region(ChunkCoord coord);   // Quiescent -> Active; no-op Ok if Active
```

`activate_region` / `deactivate_region` remain as the explicit
single-region path (tests, editor, hosts without a partition) and
share the same internal transition code as sync; their error
semantics gain the capture-block rule (§6.5): `deactivate_region`
returns the capture `Status` on failure and leaves the region
untouched.

### 4.2 Events (additive to `PhysicsEventKind`)

`RegionQuiescent`, `RegionWoken` (reason in event payload
extension), `RegionUnloadBlocked` (reason: `CaptureFailed` /
`PendingTeleportCommit`), `RegionActivationDeferred` (budget),
`RegionRebasedY` (old/new anchor), `BodyUnloadedDestroyed`
(non-persistent body destroyed by unload, §6.5),
`RegionRestored` (captured state restored on activation, body
count). Event ordering stays (step, BodyId/coord, emission order)
per the existing drain contract; region events use `kInvalidBodyId`
with the coord field as today.

### 4.3 Ownership table

| Data | Owner | Lifetime / rule |
|---|---|---|
| Residency truth (which chunks are loaded) | `WorldPartition` | Physics reads a snapshot per sync; never writes residency |
| Region objects, origins, states | `PhysicsWorld` | Created/destroyed only in sync or explicit activate/deactivate, between steps |
| Region static shapes | `PhysicsWorld` (refcounted via shape registry) | Assigned at activation from chunk content; released at unload; cook is async (002) |
| Captured chunk physics state | `PhysicsWorld` until `take_captured_state`; then host/008 | Captured at unload; restore consumes the retained copy on next activation unless taken (§5.3) |
| Body records | `PhysicsWorld` | Homed bodies unregister at unload; identity (BodyId) survives via captured state |
| Character controller state | `PhysicsWorld` | Captured into the chunk state character record (§8.3, fields reserved for 008 serialization) |
| Load centers / protection centers | Host / teleport service | Physics never creates load centers in 007 |
| Budget config | `PhysicsWorld` (host-set) | Staged; applies at next sync; recorded in stats |

## 5. Residency reconciliation (sync v2)

### 5.1 Algorithm

`sync_regions(partition)` executes, in order:

1. Snapshot residency: `loaded = partition.loaded_chunks()`
   (sorted), plus per-chunk demand priority from
   `partition.chunk_centers(coord)` + center priorities for budget
   admission (§7).
2. **Activations** (ChunkCoord order): for each resident chunk
   without a region — budget admission check (§7); if admitted,
   create region (Y anchor from height-grid median, existing
   rule), derive + assign statics (§5.2), restore captured state
   (§5.3). Each failure is recorded in the report with its named
   `Status`; a failed activation leaves no half-created region
   (region object erased, shape references released, restored
   bodies rolled back — restore is atomic per §5.3).
3. **Deactivations** (ChunkCoord order): for each region whose
   chunk is not resident — pending-teleport-commit check
   (existing rule, now reported as `RegionUnloadBlocked` instead
   of silently skipped); capture (fault-injectable, §10); on
   capture success, disposition + unregister + release + destroy
   (§6.5); on failure, region untouched, block recorded.
4. **Y-rebase evaluation** (§6.6) for surviving regions.
5. Report assembly; stats update; `RegionSyncCompleted` is not
   an event (the report is the record; per-region events already
   fired).

Sync is idempotent: syncing twice with unchanged residency
activates/deactivates nothing and reports empty change lists
(test R2). Sync before the first step and sync with zero resident
chunks are legal.

### 5.2 Static derivation from chunk content

On activation, physics derives the region's static collision from
the resident `ChunkContent`:

- If `height_grid` is non-empty: cook (or reuse by content hash,
  002 registry) a HeightField shape from the grid + chunk height
  parameters, register one Static body for the terrain at the
  chunk origin, and assign the shape via the existing
  `assign_region_static_shapes` path so readiness, failure
  events, and refcounting reuse 002 machinery unchanged. The
  terrain body is a normal Static body (BodyId from the chunk's
  object identity space — exact ID derivation follows ADR-0011
  chunk-object identity; pinned at implementation against the
  world instance's spawn path so physics and rendering agree on
  the same object).
- Additional static collision resources referenced by the chunk
  manifest (ADR-0011 seam) assign the same way when present.
- A chunk with no height grid and no collision references
  activates with zero statics and is marked ready immediately
  (existing manual-ready path becomes the derived-ready path;
  `mark_region_static_ready` remains for host-managed regions
  without chunk content, with its current anti-assertion guard).
- Cook failure (degenerate grid, named 002 error) keeps the
  region StaticPending, emits `RegionStaticFailed`, and surfaces
  in `region_info` + sync report. It never substitutes a flat
  plane or empty collision (hard failure #10).

Heightfield bounds/registration cost is already governed by
TD-M5-002-02 (tiled exact bounds, closed at 003).

### 5.3 Restore-on-activation

- If a retained captured state exists for the coord
  (`captured_` map, not taken by the host), activation restores
  it via the existing atomic `restore_chunk_state` validation
  (whole-block validation before any registration; oversize
  bounds, duplicate IDs, invalid policies are named rejections
  with nothing registered). On success the retained copy is
  consumed and `RegionRestored` fires. On failure the region
  stays StaticPending, the captured state is **retained** (not
  dropped — hard failure #7), the failure is reported, and the
  next sync retries (e.g., after the host recooks a shape).
- If the host took the captured state (`take_captured_state`),
  activation restores nothing; the host owns re-supplying state
  (008 save/load path). This preserves the current explicit API.
- **Sleep resolution (audit item 10):** bodies restored from
  captured state keep their captured sleep state exactly
  (ADR-0012 §11: sleeping restores asleep, wakes only on a wake
  trigger). Bodies that were *dormant-registered* (registered
  while the region was absent, never captured) wake on activation
  (current behavior): they were never simulated, so "restore
  asleep" does not apply to them, and freezing them while
  neighbors simulate would be the anomaly the current code
  correctly avoids. The distinction is by body origin and is
  test-gated (R9).

### 5.4 Threading and step-phase contract

- `sync_regions` is host-called **between steps** (the existing
  contract: "Call before stepping; never called mid-step"). All
  region mutations therefore land at step boundaries by
  construction; asynchronous partition load completions affect
  physics only through the next sync, quantizing residency timing
  to step boundaries (ADR-0012 §5 determinism argument).
- Within `step_once`, region-relevant order is unchanged from
  005/006: shape boundary → migration → teleport commits →
  migration again → dynamics substeps (broadphase generation
  built from the reconciled snapshot) → character phase →
  snapshot publish. 007 adds two boundary actions inside the
  existing phase-1 slot: quiescence evaluation after the sleep
  update (step end, before publish), and Y-rebase application
  (§6.6) alongside migration (both are exact translations; order
  between them is irrelevant to results and pinned as
  migration-then-rebase for event determinism).
- Partition callbacks (`on_loaded`/`on_unloaded`) fire outside
  the partition lock on host threads; physics must not call
  `sync_regions` from inside them. The documented host pattern is:
  `partition.update()` → `physics.sync_regions(partition)` →
  step. A reentrancy guard (sync-in-progress flag) returns
  `Unavailable` on nested sync instead of corrupting state (§10).
- Parallelism: reconciliation stays serial (ADR-0012 §7 phase 1).
  Per-region broadphase work remains parallel per region in
  phase 2. Region count changes never alter arithmetic order:
  pair canonicalization, island ordering, and event ordering are
  all sort-based (003/005), so worker-count determinism extends
  to residency churn scripts (§11).

## 6. Cross-region bodies, contacts, and islands

### 6.1 Home region and migration

Home = chunk of the body's center (existing `chunk_of(position)`;
position is the shape origin per the 005 contract — 007 does not
redefine home in terms of COM: ADR-0012 §5 says "chunk containing
its center of mass", but every shipped mechanism (capture,
migration, broadphase `home_region`) uses the origin position,
and 005 integrates COM while publishing origin. 007 records this
as a **known wording divergence** and proposes the ADR amendment
in §15: home is defined by the body origin position, because
(a) it is the position every boundary consumer already uses,
(b) COM-based home would make home depend on shape cook state,
and (c) the difference is bounded by shape extent (≤250 m
dynamic) and covered by coverage registration either way. The
design review is asked to ratify or redirect this.

Migration mechanics are unchanged (step-boundary, BodyId order,
`BodyMigrated`). 007 adds the guarantees around them:

- A body is integrated exactly once per step regardless of home
  changes (integration is world-level in 005, not per-region;
  home affects capture ownership, broadphase presence, and
  dormancy only). Test R4 asserts no double integration across a
  scripted border crossing (position equals the single-region
  reference run within 1e-4 m over 600 steps; velocities equal
  within 1e-5 m/s — tolerances cover float frame conversion at
  re-home, and the test also asserts the *same-build* run repeated
  is bit-identical).
- Re-home recomputes local coordinates in double then casts to
  float (ADR-0012 §2); velocity/angular velocity/orientation/
  sleep are translation-invariant and copied unchanged. Contacts
  survive by construction (body-local anchors); warm-start cache
  entries keyed by pair/feature survive migration (migration is
  not a contact invalidation reason — only the five 004 reasons
  invalidate, and migration is none of them).

### 6.2 Pair ownership across regions (inherited, re-gated)

Coverage registration + shared-registration ownership (003 §2.4)
already guarantees exactly-once pair generation for overlapping
AABBs, including overlaps lying entirely outside the smaller
body's home region (permanent regression). 007 re-gates this
under *churn*: pairs must remain exactly-once while regions
activate/deactivate around a border-straddling pair, and a pair
whose owner region unloads must be regenerated by the next
shared region in the following generation — never duplicated,
never dropped while both bodies remain registered and their
AABBs overlap (R5, brute-force reference per step).

Registration-set recomputation: broadphase snapshots rebuild
`registered_regions` from current exact bounds every step
(existing), so a body rotating across a border gains/loses
coverage presence automatically; 007 tests rotation-driven
coverage changes at a border (R5b).

### 6.3 Islands across regions and across unloads

**Read-only analysis conclusion** (from `compute_islands` in
`rigid_solver.cpp`): islands are computed globally over all
solver bodies from dynamic–dynamic contact edges, dormant edges
included, deterministically ordered by smallest BodyId. Contact
ownership (which region *generates* a pair) therefore has no
island consequence: a cross-region contact is indistinguishable
from an intra-region one in the solver, exactly as ADR-0012 §5
requires. No per-region island merge/split machinery is needed,
and 007 must not introduce one.

Unload interaction (the one additive solver rule):

- When region R unloads, homed bodies unregister; their contacts
  invalidate with `RegionUnloaded` (existing). Remaining bodies
  that shared an island with removed bodies keep their sleep
  state **unless** they lose support: a sleeping body whose
  supporting contacts were invalidated by the unload must wake,
  or it would float forever (sleeping bodies do not integrate
  gravity). Rule: contact invalidation by `RegionUnloaded`
  marks the surviving partner *wake-relevant*; at the next
  step's wake pass, a sleeping body with wake-relevant
  invalidation and no remaining supporting contact (normal
  opposing gravity within the solver's existing support test)
  wakes with its island. A body still supported by surviving
  contacts stays asleep (no causeless wake — ADR-0012 §11
  discipline). Both halves are test-gated (R7: border stack,
  unload the supporting side → remainder falls and settles;
  unload a non-supporting neighbor → remainder stays asleep,
  displacement ≤ 2 mm first step).
- Island recomputation after unload is automatic (next step's
  union-find over surviving edges); island indices may change —
  `body_island` is documented as most-recent-solve observability,
  so index churn across unloads is acceptable and noted in the
  API comment.

### 6.4 Constraint suspension contract (interface only)

No joint implementation exists in M5. For the future joint
module, 007 freezes the region contract now:

- A constraint record in chunk state names both endpoint BodyIds
  and local anchors (ADR-0012 §11 record shape). Capture writes
  the constraint into the home chunk state of *each* endpoint
  whose home region is capturing (so whichever side unloads
  first, the record survives; restore deduplicates by constraint
  identity — a future constraint ID space analogous to BodyId).
- A constraint with one endpoint unloaded is **suspended**:
  excluded from island formation and solving, retained in state,
  counted in metrics (`constraints_suspended`), never silently
  dropped (hard failure #7). It reactivates at the step boundary
  after both endpoints are registered again.
- Constraint span > 500 m remains rejected at creation
  (ADR-0012 §5 rule 5).
- 007 implements only the state-record reservation (versioned,
  empty in practice) and the metrics counter; acceptance tests
  for suspension belong to the joint module. This is stated
  plainly so 007 cannot be read as delivering joints.

### 6.5 Unload disposition (per body class)

At unload of region R, in BodyId order:

| Body class | Disposition |
|---|---|
| Persistent, homed in R | Captured into R's chunk state (home-only capture, existing); unregistered; contacts invalidated (`RegionUnloaded`); warm-cache entries dropped |
| Non-persistent, homed in R | **Destroyed**: unregistered, contacts invalidated, `BodyUnloadedDestroyed` event + counter. Non-persistent means "not saved" by definition (001); destroying at unload is the honest semantics — but it must be observable, never silent. Hosts that need survival mark bodies persistent or migrate them out before unload (teleport protection, §9) |
| Homed elsewhere, coverage-registered in R | Presence removed only (next generation omits R from its registration set); body, contacts with surviving partners, and warm cache unaffected except pairs owned by R regenerate per §6.2 |
| Character (attached controller), homed in R | Captured like a persistent body if persistent, **plus** controller state record (§8.3); controller detaches as part of unregistration; on restore the controller re-attaches with captured config/state. A non-persistent character is destroyed with the same event as any non-persistent body — hosts must not home the player character in a region they let unload without protection (§9); 007 documents this as a host obligation, and the teleport service's protection centers are the mechanism |
| Static terrain body of R | Unregistered with the region; its shape reference released; re-derived on next activation (§5.2), never captured (terrain is chunk content, not physics state) |
| Body with queued teleport commit | Unload of its home region is **blocked** until the commit applies (existing deferral, now reported); after the commit the body re-homes and the source region unloads cleanly |

Capture atomicity: capture produces the complete chunk state or
fails; on failure nothing unregisters (§3.2). Capture includes
exactly the persistent homed set — a test asserts captured count
== persistent homed count and that no body is captured by two
regions (multi-region bodies capture from home only, existing
rule, re-gated under churn in R8).

### 6.6 Y rebase trigger

At sync step 4 (§5.1) and at step boundaries: if every awake
homed body's |world_y − anchor| > `kRegionRebaseThresholdMeters`
(1000 m) — i.e., the whole active population has left the
anchor's precision band — rebase to `snap_region_y_anchor` of
the median awake body Y. Sleeping-only regions do not rebase
(no precision consumer). Rebase is an exact double translation;
world transforms, velocities, contacts, and warm caches are
unchanged by construction (ADR-0012 §2). `RegionRebasedY` event
+ counter. Test R12: bodies simulated 1500 m above anchor in a
tall shaft region; after rebase, world positions bit-equal,
stack stability unchanged, region-local float error re-bounded.

## 7. Budget and capacity under multiple load centers

Physics budget is independent of, and subordinate to, partition
budget: the partition decides residency; physics decides how
much of that residency it can afford to simulate. Refusing
activation never unloads a chunk and never affects rendering or
FAR HORIZON — the chunk stays resident, its physics region is
deferred, and bodies homed there stay dormant (observable).

Admission order when `max_active_regions` binds:

1. Regions already Active/Quiescent/StaticPending are never
   evicted by budget (budget gates admission, not retention;
   eviction would fight the partition's hysteresis).
2. Candidate regions sort by (highest demanding center priority
   desc, ChunkCoord asc). Center priority comes from
   `partition.chunk_centers` + `LoadCenter.priority`; chunks
   demanded by no center (explicit `request_load`) sort last by
   ChunkCoord. Teleport protection centers carry the teleport
   service's priority (existing cap: 4 protective centers at the
   default 256-chunk budget, WORLD design §16) — protection
   demand therefore wins admission over ambient demand, which is
   the point of protection.
3. `max_bodies_total` / `max_bodies_per_region` gate *body
   registration into simulation*, not region existence: a region
   over its per-region body budget still activates (statics
   matter for queries/landing), but body restore/registration
   beyond the budget fails with named `CapacityExceeded` at the
   registration call, counted, never silently dropped. Restore
   under budget pressure is all-or-nothing per chunk state
   (atomic restore, §5.3): if the chunk's bodies do not fit,
   restore defers whole and the region stays StaticPending with
   the deferral reported — partial restore is forbidden.

Capacity failure naming follows 003: budget exhaustion is
`CapacityExceeded` with a report (limit, demand, involved
regions); allocation failure stays `AllocationFailed`. The
broadphase `max_pairs` breaker is unchanged and orthogonal
(it bounds pairs, this bounds regions/bodies). Config changes
stage to the next sync (existing staged-config discipline).

Determinism: admission depends only on residency set, center
priorities, and ChunkCoord order — all sync inputs — so budget
decisions are reproducible for a scripted residency sequence.

## 8. WEFT BODY border crossing

### 8.1 Crossing continuity

The character phase reads the step's published generation, which
includes coverage-registered bodies from neighboring regions
(006 §2.2 candidate screening over the swept AABB). Crossing a
border mid-step therefore needs no special case in the sweep:
ground, walls, and steps across the border are ordinary
candidates. 007's job is to *prove* continuity and pin the
home-migration timing:

- The character's home re-homes at the next step boundary after
  the character phase moves it across (existing migration pass
  runs before the character phase; the character's own move sets
  `migration_pending`, applied next step). During the crossing
  step the character is simulated against the generation that
  contains both regions — no gap step exists.
- Ground continuity: `ground_body` may be homed in the neighbor
  region; ground carry, snap, and step-up read it through the
  normal query path. A step-up whose landing footprint straddles
  the border uses the same landing-height guard as intra-region
  steps.
- Event continuity: crossing on flat ground emits no
  `Landed`, `GroundLost`, or spurious contact events attributable
  to the seam (R13 asserts event-stream equality against a
  single-region reference run, modulo BodyId/region fields).

### 8.2 Character vs region states

- Character homed in a StaticPending region: the character phase
  treats not-ready statics as absent candidates but the region
  state is observable; hosts must not spawn characters into
  StaticPending regions (documented host obligation; the
  teleport path already refuses PhysicsValidated there).
  Character queries that hit `RegionInactive` exclusions behave
  as 006 specifies (candidate absent, never fabricated ground).
- Character pushing a dynamic body across a border: the push
  impulse path is region-agnostic (005); the pushed body's
  migration and island wake follow §6. R13 covers push-across.
- Character ground body unloads (region under the character
  unloads while the character's home region stays): the ground
  body's contacts invalidate; next character phase finds no
  ground and the character falls — correct physics, tested
  (R13b). The character's own home region unloading follows
  §6.5 disposition.

### 8.3 Character state capture (008 seam)

The chunk-state character record (ADR-0012 §11: BodyId, velocity,
grounded) is extended by reservation to include controller state:
config, own velocity, grounded + ground BodyId, air state,
applied-config step. 007 captures/restores this record in memory
through the same atomic chunk-state path (round-trip test R14:
character captured mid-jump, region unloaded/reloaded, restored
character continues the jump arc within 1e-4 m of the
uninterrupted reference). File serialization of the record is
008's; the record layout is versioned with `kPhysicsStateVersion`
rules (explicit migration, unknown version = `ParseError`).

## 9. TeleportService integration boundary

007 changes no teleport contract; it formalizes the region side
of the existing ones:

- **Destination readiness**: commit preconditions stay E-004's
  (destination region Active + generation coverage + freshness).
  007 guarantees the region lifecycle can *reach* that state:
  protection centers demand residency → sync activates → statics
  cook → Active → next publish covers the region. `region_info`
  exposes `generation_covered` and activation wait so the
  teleport service (and 009) can observe progress instead of
  polling blindly.
- **Source protection**: the pending-commit unload block (§6.5)
  plus protection centers keep the source region alive until the
  commit lands; after commit, the actor's load center migrates
  (teleport service owns this; physics sees ordinary residency
  change at the next sync).
- **Budget interplay**: protection-center demand priority (§7)
  ensures a teleport destination is not starved by ambient
  regions under budget pressure; if budget still refuses, the
  deferral is named and the teleport waits in
  `WaitingForStreaming` — it never commits into an uncovered
  region (E-004 contract preserved).
- **E-006/E-007**: WORLD E-006 (character teleport integration)
  consumes §8 guarantees; the WORLD "region coordination"
  direction (E-007 in state notes) is gated on 007 VERIFIED and
  will consume `RegionSyncReport`/`region_info` — 007 defines
  these readouts with that consumer in mind but does not
  implement WORLD-side coordination.

## 10. Failure semantics and fault injection

Named outcomes (no silent paths):

| Failure | Behavior |
|---|---|
| Capture failure (injected) | Unload blocked; region untouched; `RegionUnloadBlocked(CaptureFailed)` + report entry with `Status`; retry next sync |
| Static cook failure | Region stays StaticPending; `RegionStaticFailed`; bodies homed there dormant; sync report names the shape error |
| Restore validation failure | Nothing registered; captured state retained; region StaticPending; named error (`ParseError`/`InvalidArgument`/`NotFound` per cause); retry next sync |
| Budget refusal | `RegionActivationDeferred` + report entry; region Absent; bodies dormant; no error status on sync itself (deferral is a policy outcome, reported, not a failure) |
| Registration over body budget | `CapacityExceeded` at the call; body not registered; counter incremented |
| Pending teleport commit | Unload blocked with reason; not an error; resolves after commit applies |
| Nested/reentrant sync | `Unavailable`; outer sync unaffected |
| Sync after shutdown | `ShutDown` (existing `require_running` discipline) |
| Partition reports resident chunk with corrupt content | Static derivation fails named (`ParseError` from heightfield cook validation); region StaticPending; never a substituted flat plane |
| Allocation failure during sync | `AllocationFailed`; regions processed before the failure keep their completed transitions (per-region atomicity), the failing region is untouched, report names it; sync is not globally transactional across regions — per-region atomicity is the contract, stated plainly |

Fault-injection seams (test-only, following the E-004
`set_fault_injection` precedent): `set_region_fault_injection`
with flags `FailNextCapture`, `FailNextRestore`,
`FailStaticDerivation`. Injection points are real code paths
(the capture function returns the injected `Status` through the
same channel a serializer error would use), not test-only
branches around them.

Hard failures (any one blocks 007 VERIFIED): region unload loses
persistent state; a body integrated twice or a pair generated
twice/lost under churn; dangling BodyId reachable from queries
or generations after unload; character seam artifacts (spurious
events, ground loss on flat crossing); budget refusal silently
dropping bodies/pairs; capture failure proceeding to unload;
restored sleeping stack waking without cause; sync failure
invisible to the host (the current `(void)` behavior surviving
in any path).

## 11. Determinism

- Residency is an input: a scripted sequence of sync calls
  (residency sets + center priorities per step) is part of the
  deterministic input, like body inputs. Same script + same
  initial state + same build ⇒ bit-identical results, at 1/2/4/8
  workers (R16). Asynchronous load *completion timing* is not an
  input: it is quantized by sync calls, which the host script
  controls. This matches ADR-0012 §5 and is stated so test
  authors script syncs, not wall-clock waits.
- All sync iteration is ChunkCoord-ordered; admission ties break
  by ChunkCoord; event order is (step, coord/BodyId, emission).
- Hash containers remain lookup-only in region paths (the
  existing `unordered_set` residency set in `sync_regions` is
  membership-only; iteration uses the sorted `loaded` vector —
  007 pins this as a reviewed invariant).

## 12. Interface reservations for 008 and 009

**008 (persistence):** capture/restore call points are exactly
§5.3/§6.5; `PhysicsChunkState` remains the unit; 007 adds the
character controller record (§8.3) and the suspended-constraint
record reservation (§6.4) under the existing versioning rules.
The partition dirty-unload hook integration point: physics
capture success is the precondition for partition unload
completion — 008 wires `is_dirty`/`on_before_unload` so a chunk
whose physics capture failed stays resident (today the two
systems unload independently; 007 defines the ordering contract:
physics sync deactivation must precede partition content
release for the same chunk, host-sequenced as
`partition.update()` → `sync_regions` → partition releases
departed content only for chunks physics reports deactivated or
absent; chunks physics blocked remain resident by host
re-demand). The quantified restore bounds (first-step ≤2 mm /
≤0.02 m/s; 10 s ≤1 cm / ≤5 mm stack height) are 008's acceptance;
007's in-memory round-trip tests (R9/R14) use the same bounds so
008 inherits passing seams.

**009 (observatory):** 007 emits, per step and per region:
state, bodies homed/registered, islands homed/awake, pairs owned
(from broadphase metrics by owner region), activation wait ms
(residency→Active), static-pending duration, migrations in/out,
quiescent duration, unload blocks by reason, budget deferrals,
capture/restore counts and bytes (state size), rebase count.
`PhysicsStats` gains a `regions` summary block; `region_infos()`
is the detailed readout. M5-PERF-005 consumes the same data for
region-cost attribution (§13).

## 13. M5-PERF-005 impact assessment

- Added cost: sync is O(resident + active regions + homed bodies
  of transitioning regions) per call, host-paced (typically once
  per frame), not per substep. Static derivation pays one
  heightfield cook per chunk activation (async, 002; tiled
  bounds per TD-M5-002-02). Quiescence evaluation is O(islands)
  at step end, reusing the sleep update's island list.
- Removed cost: none claimed. Quiescence skips only static-tree
  rebuild checks and metrics recomputation; the solver's dormant
  savings already exist (005). 007 must not be sold as a
  performance fix.
- Forbidden trades (binding): no dropping cross-region pairs to
  save generation time; no skipping capture to speed unload; no
  widening the border margin as a completeness substitute; no
  region-count reduction by merging regions (breaks the
  1 chunk = 1 region persistence alignment). Any future
  region-parallel solver work belongs to M5-PERF-005 with the
  correctness gates of §14 re-run.
- Measurement duty: 007 implementation reports sync cost,
  activation latency distribution, and per-region step-cost
  attribution on the standard scenes (dense257 awake/sleeping,
  ordinary) in the three-class P50/P95/P99 format M5-PERF-005
  requires, so region integration cannot hide inside solver
  numbers. Real-time performance remains NOT VERIFIED until
  M5-PERF-005's separate acceptance.

## 14. Acceptance matrix

All tests are automated, deterministic, and run in the standard
suite (`[region]` tag) plus full-suite/CTest/clean-build gates.
"Reference" means an independent computation not sharing the
production path (brute-force pair enumeration, single-region
reference runs, analytic expectations).

| ID | Scenario | Pass threshold |
|---|---|---|
| R1 | Lifecycle: resident chunk → StaticPending → Active (heightfield statics from chunk content); body falls and rests on derived terrain | Rest height within 5 mm of analytic terrain height; `RegionStaticReady` fired exactly once; generation covers region only after first publish post-activation |
| R2 | Sync idempotence + ordering: repeated syncs, mixed activate/deactivate sets | Second sync reports zero changes; event order ChunkCoord-ascending per class; activations before deactivations |
| R3 | Sync failure visibility: injected activation failure (bad static), injected capture failure | Report names coord + `Status`; no `(void)`-swallowed path (grep-gated in review); region states as §10 table |
| R4 | Dynamic border crossing: box sliding/rolling across border, 600 steps, vs single-region reference | Position deviation ≤1e-4 m, velocity ≤1e-5 m/s; `BodyMigrated` exactly once per crossing; no double integration (kinetic energy within 1e-6 relative of reference) |
| R5 | Pair exactly-once under churn: border-straddling overlapping pairs while neighbor regions activate/deactivate/rotate | Emitted pair set == brute-force eligible set every step; missed=0, duplicates=0 |
| R6 | Large-object border cases: 250 m dynamic and 2000 m static at limit boundaries crossing borders | Registration sets exact (≤4 / ≤25 regions); pairs exactly-once; oversize still named-rejected |
| R7 | Island unload split: stack spanning border; (a) unload supporting side, (b) unload non-supporting side | (a) remainder wakes, falls, settles; max speed finite, clamp counters 0; (b) remainder stays asleep, first-step displacement ≤2 mm, 10 s ≤1 cm |
| R8 | Unload disposition: mixed persistent/non-persistent/multi-region/character bodies in unloading region | Captured count == persistent homed count; no body captured twice; non-persistent destroyed with event+counter; coverage-only bodies unaffected; post-unload queries return zero hits for unloaded BodyIds; generation region list excludes coord |
| R9 | Restore-on-activation: capture → unload → reload → restore (tower + pyramid, asleep at capture) | Positions/velocities/sleep bit-equal to captured; first-step displacement ≤2 mm, speed change ≤0.02 m/s; 10 s displacement ≤1 cm, stack height change ≤5 mm; no causeless wake. Dormant-registered body in same region wakes (origin distinction, §5.3) |
| R10 | Budget admission: 6 demanded regions, `max_active_regions=4`, mixed center priorities incl. one protection center | Exactly the priority-ordered 4 activate (protection first); 2 deferred named in report; deferred regions' bodies dormant and queryable-as-inactive (named exclusion, not fabricated hits); raising budget + resync activates remainder |
| R11 | Quiescence: region sleeps → Quiescent; each wake trigger (§3.3) exercised | State bit-identical across 600 quiescent steps; generation coverage true throughout; each trigger wakes within one step boundary; unload from Quiescent works |
| R12 | Y rebase: tall-shaft region, bodies 1500 m above anchor | Rebase fires once; world positions bit-equal before/after; stack drift bounds as R9; `RegionRebasedY` recorded |
| R13 | Character border crossing: flat walk, step-up straddling border, slope crossing, push crate across, ground-body unload fall | Event stream equals single-region reference (no spurious Landed/GroundLost); speed deviation ≤1e-3 m/s; step-up succeeds/fails identically to intra-region; push-across wakes target island; ground unload → character falls and lands on next ground |
| R14 | Character capture round-trip: capture mid-jump → unload → reload → restore | Trajectory deviation ≤1e-4 m vs uninterrupted reference; controller config/state restored exactly |
| R15 | Teleport-region interplay: commit queued while source chunk departs residency; destination under budget pressure | Source unload blocked until commit applies, then unloads; destination deferral named, teleport waits, commits only after Active+coverage; no commit into uncovered region |
| R16 | Determinism under churn: scripted residency churn + crossings + unloads at 1/2/4/8 workers | State hashes bit-identical across worker counts and across repeated runs |
| R17 | Render-origin independence: render floating-origin rebase during cross-region stack simulation | Physics state hash identical with/without render rebase |
| R18 | Fault injection suite: capture fail, restore fail, static-derivation fail, nested sync, sync after shutdown | §10 table behavior per case; zero partial transitions (state hashes prove untouched regions) |
| R19 | Multi-center union: two centers, chunk demanded by both; one center leaves | Region stays Active (union unload); deactivates only when no center demands it (partition hysteresis honored, physics adds no extra unload) |
| R20 | Full regression: entire suite + CTest + clean build zero warnings; 001–006 matrices re-run unchanged | All pass; no 001–006 acceptance threshold weakened |

Performance reporting (not a pass gate, mandatory disclosure):
sync cost, activation latency P50/P95/P99, per-region step-cost
attribution on dense257 awake/sleeping + ordinary scenes, in
M5-PERF-005 format.

## 15. Implementation plan (post-approval) and ADR amendment

Phases, each independently test-gated and separately reviewable:

- **P1 — Lifecycle truth**: `RegionSyncReport` + named failures
  everywhere (kill the `(void)` paths), per-region atomicity,
  static derivation from chunk content, restore-on-activation
  with the sleep-origin rule, unload disposition events/counters,
  fault-injection seams. Tests R1–R3, R8, R9, R18, R19.
- **P2 — Crossing & islands**: border-crossing hardening,
  unload wake-relevance rule, character crossing + capture
  round-trip, render-origin e2e. Tests R4–R7, R13, R14, R17.
  (Phase correction at P1 closing review 2026-12-09,
  `docs/reviews/M5_007_P1_REVIEW.md`: the Y-rebase trigger R12
  moves to P3 per the verdict's closing directive; P2 adds
  static HeightField cross-region-boundary seam scenarios.)
- **P3 — Budget & quiescence**: `RegionBudgetConfig` admission,
  quiescence state + triggers, Y-rebase trigger, teleport
  interplay, determinism churn suite, metrics block for 009.
  Tests R10–R12, R15, R16, R20 + performance disclosure.

**ADR amendment proposed** (for design-review ratification,
recorded in ADR-0012 as a 007 addendum if approved): home region
is defined by the body origin position (the shipped
`chunk_of(position)` rule), superseding the §5 "center of mass"
wording; rationale in §6.1. No other ADR-0012 contract changes
are proposed.

## 16. Risks and open questions for the design review

1. **Home definition** (§6.1): ratify origin-based home, or
   require COM-based home with a migration of capture/broadphase
   semantics? Recommendation: ratify origin (shipped behavior,
   bounded divergence).
2. **StaticPending dynamics**: homed dynamics stay dormant until
   statics are Ready (current exclusion behavior). Alternative —
   integrate against already-Ready statics of the same region
   while others cook — risks bodies falling through not-yet-
   cooked terrain. Recommendation: keep full dormancy; the
   region becomes collidable atomically.
3. **Budget eviction**: 007 never evicts an active region for
   budget (§7). If a future host needs physics-side eviction
   (memory pressure), it must go through residency (partition
   unload), not a physics-only eviction that would desync
   capture ownership. Confirm.
4. **Non-persistent destruction at unload** (§6.5): observable
   destruction vs. an opt-in "migrate-or-die" host callback.
   Recommendation: observable destruction only; callbacks invite
   reentrancy into sync. Confirm.
5. **Quiescence value**: deliberately minimal (§3.3). If the
   review prefers no quiescence state in 007 (defer to 009/PERF
   work), R11 and the state can be cut without affecting the
   rest of the design. Recommendation: keep — 009 needs the
   signal and the state machine is cheaper to add now.
6. **Terrain BodyId derivation** (§5.2): must match the world
   instance's chunk-object identity so physics terrain and
   rendered terrain are one object. Implementation will pin the
   exact derivation against `world_instance` spawn; flagged here
   so the review can demand the mapping be specified before P1
   code.
