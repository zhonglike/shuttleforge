# WF-M5-009 Physics Observatory & Benchmark — Design

Status: APPROVED FOR IMPLEMENTATION (GPT design review
2026-12-09, `docs/reviews/M5_009_DESIGN_REVIEW.md` — Q1–Q10
approved with amendments; P1 in progress). Task: WF-M5-009
"Physics Observatory & Benchmark" (`docs/TASK_QUEUE.md`).
Admitted to the design phase at the WF-M5-008 closing review
(2026-12-09, `docs/reviews/M5_008_CLOSING_REVIEW.md`). The GPT
amendments in s.16 are binding and supersede conflicting
proposals below (notably the Shipping default in s.10).

Normative sources: ADR-0012 s.12 (Observatory exposes region
counts, pair counts, contact counts, solver iterations, step
time percentiles, memory, region activation waits) and s.13
(step-time anomalies counted in Observatory statistics and
emitted as events, never silently dropped); WF-M5-002 closing
review debt registrations TD-M5-002-01/04
(`docs/reviews/M5_002_CLOSING_REVIEW.md`); WF-M5-008 closing
review admission conditions (008 interface compatibility,
read-only authority, lifecycle, cross-chunk determinism, S21
impact, persistence regression continuity).

## 1. Purpose and scope

WF-M5-009 builds the physics observability layer: one
authoritative, queryable picture of what the physics system is
doing — per-stage cost, contact/island/sleep structure, region
lifecycle behavior, memory ownership, cook pipeline health,
persistence cost, and anomalies — plus the reproducible
benchmark harness that turns those numbers into evidence for
M5-PERF-005 governance and the WF-M5-010 integrated acceptance.

In scope:

1. **Metric collection core**: per-step physics records
   aggregated from the existing stage metrics, with bounded
   history and percentile computation.
2. **Memory & budget monitoring**: per-category byte accounting
   (bodies, broadphase, manifolds, warm cache, shape sources,
   cooked geometry, BVH, cache), in-use vs evictable
   classification, named budget violations.
3. **Cook pipeline observability**: per-kind/per-scale cook
   timing, queue and cancellation latency, source/cooked/BVH
   byte split (TD-M5-002-01/04 evidence base, s.7–s.8).
4. **Region & persistence observability**: activation waits,
   budget deferrals, StaticPending/Quiescent residency,
   save/load cost and dirty-chunk accounting.
5. **Anomaly accounting**: step-time anomalies (velocity clamps,
   CCD clamps, quarantine, depenetration failure, suspended
   constraints) counted and emitted as events per ADR-0012 s.13.
6. **Benchmark harness**: fixed-seed, reproducible physics
   benchmark scenes with P50/P95/P99 reporting, formalizing the
   existing `weftforge_bench` physics measurements.
7. **Editor interface**: a physics panel consuming the public
   snapshot API, plus debug-visualization data buffers
   (ADR-0012 s.12: shapes, AABBs, contacts, island coloring as
   plain data; M5 exposes data, rendering belongs to the
   editor/M6).
8. **Export**: JSON/text snapshot export consistent with the M4
   world Observatory conventions.

Out of scope (explicit non-goals):

- **Optimization itself.** 009 measures; M5-PERF-005 owns
  optimization decisions (SIMD, batching, island parallelism).
  009 must not change solver/broadphase/narrowphase algorithms
  to chase numbers.
- **Rendering debug geometry in the 3D viewport** beyond data
  buffers (M6 renders; the editor panel is 2D UI).
- **Persisting observatory state.** Observatory data is derived
  and ephemeral; it never enters WFPH or any save format
  (s.9).
- **Gameplay-facing analytics** (telemetry upload, player
  statistics). No network, no external reporting.
- **Real-time performance certification.** Benchmarks report
  measured numbers on the machine that ran them; GPU/real-time
  claims stay NOT VERIFIED until their own acceptance
  (M5-PERF-005, TD-M2-03).

## 2. Existing observability inventory (baseline)

009 aggregates and completes what exists; it does not replace
the stage metrics, which are already wired into the step:

| Source | What exists today | Gap 009 closes |
|---|---|---|
| `SolverMetrics` (`rigid_solver.h`) | Per-step stage timings (broadphase/narrowphase/manifold/velocity/position/integration), islands, awake/sleeping counts, constraints, warm hits/misses, cumulative clamp/wake/sleep/surface counters | No history/percentiles; iterations actually used not recorded; no per-region split; character and region-sync stage time not separated |
| `BroadphaseMetrics` (`broadphase.h`) | Candidate pair funnel (raw/eligible/emitted/false-positive), exclusions, tree depths, memory_bytes, stage ms | Not surfaced in any snapshot; no history; false-positive rate not tracked over time |
| `NarrowphaseMetrics` (`narrowphase.h`) | Pair outcomes, filter/failure breakdown, manifolds/points published, invalidations by reason, generate ms | Same: per-step only, no aggregation or budget view |
| `ShapeRegistryStats` (`shape_registry.h`) | Entry/cache counts, cook counters, `cooked_bytes` (estimated) | Estimate, not measured; no source/cooked/BVH split; no in-use vs evictable; no cook timing (TD-M5-002-01/04) |
| `RegionSyncReport` (`physics_world.h`) | Per-sync activations/deferrals/failures, region state counts, capture/restore counts | No activation-wait latency, no deferral duration, no StaticPending residency time |
| M4 world `Observatory` (`world/observatory.h`) | Frame/partition/job/GPU/LOD snapshot, JSON/text export, budget violations | No physics content; the integration point for 009's plain-view bridge |
| `weftforge_bench` | Ad-hoc BENCH lines incl. physics scenes (dense257 lineage from 005) | No fixed scene registry, no percentile reporting, no reproducibility contract |
| Persistence (008) | Save/load reports with counts; S21 peak measured by test harness | No runtime save-cost metrics; S21 peak not observable outside tests |

Design rule: stage metrics remain the single source of raw
counts. The observatory aggregates them; it never recomputes
physics quantities by a second path (a second computation would
drift from the first and could mask defects). Independent
recounts belong in tests (s.13, O2), not in production code.

## 3. Authority and determinism contract

The observatory is a **read-only observer**. Binding rules:

1. **No writes to physics state.** The observatory never
   creates, destroys, moves, wakes, sleeps, or reconfigures
   bodies, shapes, regions, or solver settings. Its only
   outputs are snapshots, exports, budget evaluations, and
   anomaly events.
2. **No feedback into simulation decisions.** Timings are
   wall-clock measurements for reporting only (the existing
   `SolverMetrics` contract, extended to all observatory
   timing). No adaptive quality, no step-size change, no
   budget-driven behavior change may read observatory data
   inside the step. Budget violations are reported, never
   acted on by the physics system itself.
3. **Determinism preserved.** With the observatory at any
   level (s.10), simulation results are bit-identical to the
   observatory-off run: same capture hashes after N steps, at
   1/2/4/8 workers (acceptance O1). Counters increment in
   existing code paths in deterministic order; aggregation
   happens at step boundaries over already-published metrics.
   Timing values are excluded from determinism claims and from
   any hash.
4. **No step-path allocation after warmup.** History storage is
   a preallocated ring buffer (s.5); per-step recording writes
   into preallocated slots. Recording must not allocate, lock
   contended mutexes, or perform I/O inside the step. Export
   and percentile computation run on demand outside the step.
5. **Failure isolation.** Observatory failures (export I/O,
   budget evaluation) return named errors to the caller and
   never fail a physics step. A step never returns an error
   because observation failed.

## 4. Architecture

### 4.1 Placement

`PhysicsObservatory` lives in the physics layer
(`weftforge_physics`), owned per-`PhysicsWorld` (no globals, no
singletons; multiple worlds observe independently). It consumes
the stage metrics the world already produces at each step
boundary.

The M4 world Observatory gains an optional physics section via
a plain-data view (`PhysicsStatsView`), following the existing
`GpuStatsView`/`LodStatsView` pattern: the world layer receives
a filled struct and never depends on physics internals. The
editor consumes the same public snapshot API. Layering stays:
Editor → Engine Public API; World Observatory → plain views;
Physics → its own metrics.

### 4.2 Data flow

```
PhysicsWorld step
  └─ stage metrics (Solver/Broadphase/Narrowphase, existing)
       └─ step boundary: PhysicsObservatory::record_step()
            ├─ ring buffer of PhysicsStepRecord (bounded)
            ├─ cumulative counters (anomalies, wakes, cooks)
            └─ region/persistence event intake (sync reports,
               save/load reports — counters only)
On demand (outside step):
  snapshot()        → PhysicsSnapshot (current + window stats)
  percentiles()     → P50/P95/P99 over ring window
  memory_report()   → per-category bytes (s.6)
  evaluate_budgets()→ named violations
  export_json/text()
```

### 4.3 Types (design-level)

- `PhysicsStepRecord`: one step's aggregated record — step
  index, stage timings (existing 7 stages + region-sync +
  character phase, s.5), counts (bodies awake/sleeping,
  islands, constraints, points, candidate pairs, manifolds),
  solver iterations used, anomaly deltas. Fixed-size struct;
  ring capacity is a compile-time/config bound (default 600
  steps ≈ 10 s at 60 Hz).
- `PhysicsSnapshot`: current-step record + window aggregates
  (means, percentiles, min/max) + region summary + memory
  summary + cook summary + persistence summary.
- `PhysicsBudgets`: named limits (step P95, stage shares,
  memory categories, false-positive rate, cook queue latency,
  activation wait) evaluated to `BudgetViolation` records
  (reusing the M4 violation shape).
- `PhysicsStatsView`: the plain struct handed to the world
  Observatory and the editor.

### 4.4 Lifecycle

- Created with the `PhysicsWorld` (config selects the level,
  s.10); destroyed with it. Shutdown follows the world:
  post-shutdown observatory calls fail with `ShutDown` like
  other world operations.
- The observatory stores **no BodyId-keyed or pointer-keyed
  state** that could dangle: aggregates are counts, per-region
  aggregates keyed by `ChunkCoord`, island data reduced to
  count/size histogram at record time. Body destruction churn
  cannot invalidate observatory storage (acceptance O12).
- Ring buffer and aggregates are allocated at world creation,
  before any save window, so save-peak accounting (S21) sees
  them as baseline, not delta — and O4 re-proves S21 with the
  observatory enabled regardless (s.9).

## 5. Metrics catalog

All metrics are per-step records plus window aggregates
(mean/P50/P95/P99/max over the ring window) unless noted.
Timings in ms (wall clock, reporting only). Counts are exact
integers from the stage metrics.

### 5.1 Stage timing

Existing solver stages (broadphase, narrowphase,
manifold-build, velocity solve, position solve, integration,
step total) plus two newly separated stages, timed at the same
step-boundary discipline:

- `region_sync_ms`: partition reconciliation + region
  lifecycle work in the step.
- `character_ms`: WEFT BODY character phase (sweep/slide/
  ground), currently folded into the query phase.

Percentiles are computed over the ring window on demand by
sorting a copy of the window's stage samples (bounded:
600 samples/stage); the computation is O(n log n) outside the
step and its cost is itself reported in the snapshot metadata
so percentile queries cannot silently become a frame cost.

### 5.2 Structure counts

- Bodies: total / awake / sleeping / kinematic / static;
  per-region awake/sleeping split (Full level, s.10).
- Islands: count, largest island size, size histogram
  (buckets 1, 2–4, 5–16, 17–64, 65+), sleeping island count.
  Island membership detail stays available through the existing
  `IslandInfo` query; the observatory records aggregates only.
- Contacts: candidate pairs (raw/eligible/emitted),
  false-positive rate, manifolds, points, constraints,
  points solved, dormant skips, duplicate skips, warm-start
  hit rate.
- Solver: velocity/position iterations **actually used** per
  step (new counters in the solver metrics: the tolerance
  early-exit makes used < configured; ADR-0012 s.12 requires
  solver iterations exposed), substeps used, CCD substep
  clamps.
- Sleep/wake: wakes/sleeps per step and cumulative, split by
  cause where the cause is already distinguished (impulse,
  support loss/unload, surface revision, teleport).

### 5.3 Region lifecycle

- Region counts by state (StaticPending / Active / Quiescent /
  Unloading), homed body counts, budget headroom.
- **Activation wait**: time from partition demand (chunk
  demanded by ≥1 center) to region Active, sampled per
  activation; reported as mean/P95/max + sample count
  (mirroring `PartitionStats` load-wait conventions).
- Budget deferrals: count, currently-deferred set size,
  longest current deferral duration.
- StaticPending residency: time regions spend StaticPending
  (terrain derivation latency), Quiescent residency and wake
  trigger counts by named trigger.
- Capture/restore counts per sync (from `RegionSyncReport`),
  unload-blocked count.

### 5.4 Persistence cost (read-only)

- Save: duration, chunks written/kept, bytes written, dirty
  chunks at save start, snapshot-capture duration vs write
  duration (the 008 two-phase split), discarded pending
  teleport commits.
- Load: duration, chunks/bodies loaded, descriptor recook
  count and time, partial-recovery drops (when opted in).
- These are counters filled from the existing save/load
  reports after the operation completes. **No instrumentation
  inside the capture/serialization/hash path** (s.9): timing
  brackets sit outside the measured sections, so the S21
  peak composition is unchanged by construction — and O4
  re-runs S21 to prove it.

### 5.5 Anomalies (ADR-0012 s.13)

Counted per step and cumulative, each with a named event
emitted through the world's existing event queue (no new
callback interface; Q9):

- velocity clamps, CCD substep clamps (existing counters,
  surfaced);
- quarantine events (bodies quarantined for non-finite state);
- depenetration failures (bounded depenetration giving up);
- suspended constraints (constraints dropped by capacity or
  policy, with reason);
- surface fallback/invalid/stale samples (existing counters,
  surfaced);
- capacity events: broadphase `CapacityExceeded`, manifold
  capacity reached, region budget deferrals.

An anomaly counter increment without its event (or vice versa)
is a defect; O10 tests both sides on injected-anomaly scenes.

## 6. Memory accounting

The observatory reports physics memory by category, measured
from the owning structures (container capacities × element
sizes, allocator statistics where available), replacing the
current `cooked_bytes` estimate with accounted numbers:

| Category | Source of truth |
|---|---|
| Body records & body registry | body storage capacities |
| Broadphase trees (static/dynamic) + pair buffers | `BroadphaseMetrics.memory_bytes` lineage, per region |
| Manifolds & contact points (published + persistent) | manifold storage |
| Solver warm cache + constraint storage | solver cache sizes (incl. 008 warm state W) |
| Shape sources retained (canonical bytes) | registry entries + cache |
| Cooked geometry (hull/mesh/heightfield/BVH split) | cooked shape allocations by kind |
| Cooked-shape cache (evictable) | cache entries, split from in-use |
| Region runtime (captured store, terrain bodies) | region manager |
| Observatory itself | ring buffer + aggregates (self-reporting) |

Each category reports **in-use** vs **evictable/reclaimable**
bytes. "Evictable" means releasable without changing any
simulation outcome (cache entries with zero refcount beyond
the cache, reclaimable source copies under the s.7 policy);
anything whose release could change behavior is in-use.

Accounting accuracy is an acceptance item (O6): category sums
are cross-checked against a counting-allocator measurement in
tests, with a stated tolerance per category (exact for
container-accounted categories; allocator-overhead categories
declare their scope, following the S21 disclosure precedent).

## 7. TD-M5-002-01 re-review: cook source retention & memory

Registration (WF-M5-002 closing review): entries/cache retain
source descs for retry/recook; large meshes make this a major
memory cost. Requirements: record memory of source / cooked
geometry / BVH / cache separately; distinguish in-use vs
evictable; study source compression, re-readable asset
references, reclaimable source policy without breaking
retry/version/content-addressing semantics; define which
resources must retain source. Re-review at WF-M5-009 because
"Observatory must expose real memory first."

**Re-review conclusion: CONVERT to 009 implementation items;
debt remains OPEN until the policy lands.**

- 009 P1 implements the exposure requirement in full: source /
  cooked / BVH / cache byte split, in-use vs evictable
  classification (s.6). This is the precondition the 002
  verdict named, and it is squarely 009 scope.
- The retention **policy** (which sources must be retained;
  compression; re-readable references; reclaim rules) is a
  decision that needs the exposure data: reclaiming sources
  breaks retry-after-failure and version recook unless a
  re-readable source exists, and 008 made canonical source
  bytes load-bearing for persistence (descriptors store them;
  hash-collision defense compares against registry-resident
  bytes). A policy chosen without measured source-vs-cooked
  ratios per shape kind would be guesswork.
- 009 P3 therefore carries: (a) a measured retention report
  (per-kind source/cooked/BVH ratios on the benchmark corpus);
  (b) a policy decision with evidence — retain-all (close as
  accepted cost with numbers), compress-retained, or
  reclaim-with-rereadable-reference — implemented if the
  decision is reclaim/compress and the semantics (retry,
  recook, content addressing, 008 descriptor defense) are
  preserved under test; (c) TD-M5-002-01 closes only when the
  chosen policy is implemented and measured, or is explicitly
  carried past 009 by GPT ruling at the 009 closing review
  with the exposure data attached (Q3).

Closing TD-M5-002-01 at design time is rejected: the exposure
does not exist yet, and the 002 verdict conditioned closure on
real benchmarks.

## 8. TD-M5-002-04 re-review: cook single-job

Registration: measure cook time by mesh scale and shape kind
(hull/BVH/heightfield/compound); evaluate parallel build
effects on cancellation/determinism/memory/scheduling;
parallelize only if benchmarks show cook as bottleneck, without
breaking cancel/finalize contracts. Re-review at WF-M5-009/010.

**Re-review conclusion: CONVERT the measurement half to a 009
P1 implementation item; parallelization stays conditional;
debt remains OPEN until the decision executes.**

- 009 P1 instruments the cook pipeline: per-kind cook duration
  bucketed by input scale (hull points, mesh triangles,
  heightfield cells, compound children), queue wait vs cook
  time, cancellation latency (request → observed), finalize
  latency, concurrent-cook count over time. Instrumentation
  is timing/counters around existing cook jobs; cook internals
  and the cancel/finalize contracts are untouched.
- 009 P1/P3 benchmark corpus (s.11) produces the scale table
  the verdict requires, including the load-time recook storm
  case (008 load recooks every referenced descriptor; S17's
  64-chunk load is the reference scenario).
- Decision rule (proposed, Q4): if P95 cook latency or
  load-time recook time exceeds the stated budget on the
  benchmark corpus, intra-cook parallelism (or cross-cook
  scheduling changes) becomes an implementation item — in 009
  P3 if the change is scheduling-only, otherwise a new task
  gated like other physics changes, because parallel cook
  touches determinism (bit-identical cooked output required,
  S24), cancellation semantics, and peak memory (S21
  adjacency). If benchmarks show cook is not the bottleneck,
  TD-M5-002-04 closes at the 009 closing review with the
  scale table as evidence.

## 9. WF-M5-008 interface compatibility (admission conditions)

The 008 closing review requires 009 to re-examine, not inherit.
Point by point:

1. **Persistence interfaces**: the observatory adds no fields
   to `PhysicsBodyRecord`, `PhysicsChunkState`, WFPH sections,
   or descriptors; golden files must remain byte-identical
   (O5). Observatory state is derived and ephemeral — it is
   never persisted, and loading a save starts observation from
   zero. (Contrast the warm amendment: warm state persists
   because S5 evidence demanded it; no such evidence exists
   for observatory state, and none is claimed.)
2. **Authority**: s.3 rules 1–2. The observatory cannot mark
   chunks dirty: it holds no version counters and touches no
   `physics_version`/`saved_version` path. Saving with the
   observatory at Full produces byte-identical files to saving
   with it Off (O5).
3. **Lifecycle/release**: s.4.4 — no BodyId/pointer-keyed
   retention; aggregates keyed by `ChunkCoord`; region unload
   drops that region's aggregates with the region. World
   shutdown releases all observatory storage.
4. **Cross-chunk determinism**: counts are sums over published
   per-step metrics in canonical order; per-region splits use
   the same home-region attribution as capture (exactly-once),
   so cross-region scenes attribute identically at any worker
   count (O1 includes a cross-region scene).
5. **S21 budget**: baseline peak 443,859 B, budget 451,072 B,
   margin 1.6% (7,213 B). Observatory allocations are (a)
   allocated at world creation (baseline, not save-window
   delta), (b) bounded and self-reported (s.6), and (c)
   forbidden inside capture/serialization/hash/contact/
   bookkeeping paths. Regardless of (a)–(c), acceptance O4
   re-runs the S21 measurement with the observatory at Full
   and requires peak ≤ 451,072 B. Any future 009 change
   touching those paths re-runs S21 (standing rule from the
   008 closure).
6. **Regression continuity**: the full `[persistence]` suite
   (43 cases) and S1–S26 matrix run unchanged in 009's
   regression (O5/O14); 009 adds tests, it does not modify
   persistence expectations.

## 10. Overhead boundary and levels

`ObservatoryLevel` (world config, fixed at creation; changing
level mid-run is not supported in 009 — Q2):

- **Off**: no ring buffer, no aggregation. Stage metrics keep
  their existing behavior (they predate 009 and are part of
  the step's published output). Snapshot calls return
  `Unavailable` naming the level.
- **Counters**: ring buffer + cumulative counters + snapshot/
  percentile queries. No per-region detail beyond region
  counts. Development default. (GPT Q2 amendment: **Shipping
  defaults to Off**; Shipping diagnostic builds may explicitly
  select Counters/Full.)
- **Full**: Counters + per-region splits, island histograms,
  activation-wait sampling, memory accounting refresh on
  demand. Editor/development default.

Quantified bounds (acceptance O3/O4):

- Memory: ring buffer ≤ 600 × sizeof(`PhysicsStepRecord`)
  (record ≤ 512 B by design → ≤ 300 KiB), aggregates ≤ 64 KiB
  plus ≤ 128 B per resident region at Full. Self-reported in
  the memory table; exceeding the bound is a budget violation
  of the observatory against itself.
- Step overhead: recording is O(1) writes into preallocated
  slots. Acceptance: dense257 awake scene, Full vs Off, P50
  step-time overhead ≤ 1% and zero allocations inside the step
  after warmup (counting-allocator proof). If 1% proves
  unattainable on the shared VM, the measured bound is
  reported and the gate is re-set by evidence at P3 review —
  the bound is not silently dropped.
- Shipping: `WF_SHIPPING` builds default to Off (GPT Q2
  amendment); Counters/Full remain selectable explicitly for
  diagnostic builds (runtime libraries only; the editor panel
  is editor-side and excluded by the existing
  no-editor-symbols audit). Shipping smoke must show the
  observatory functioning at the selected level with the
  overhead bound holding (O11).

## 11. Benchmark harness

009 formalizes physics benchmarking on the existing
`weftforge_bench` binary (BENCH-line output, measured numbers
only, never extrapolated):

- **Scene registry** (fixed seeds, scripted setup, stated
  body/pair/contact counts per ADR-0012 R-M5-02): dense257
  awake, dense257 sleeping steady-state, tower10, pyramid55,
  cross-region stack + migration, character slope/step course,
  64×500 save/load (S17 reference), cook scale corpus
  (hull/mesh/heightfield/compound × scale buckets).
- **Reporting**: per scene — P50/P95/P99 step time, per-stage
  shares, body/pair/contact counts, memory categories, cook
  table where applicable. Counts are reproducible bit-exactly
  across runs (same seed → same counts); timings are reported
  with machine description and never compared across machines
  as absolutes.
- **Governance boundary**: benchmark output is evidence for
  M5-PERF-005 (which owns optimization) and for TD-M5-002-04's
  decision (s.8). 009 does not itself optimize; a benchmark
  regression in 009 (observatory overhead) is a 009 defect, a
  solver-speed result is PERF-005 input.
- Benchmark scenes run in CTest as smoke (counts asserted,
  timings recorded not gated) so scene rot is caught; timing
  gates live in the acceptance evidence, not in CI thresholds
  the shared VM cannot honor.

## 12. Editor integration

- **Physics panel** (editor-side, `src/editor/`): stage timing
  (current + P50/P95), structure counts, island/sleep summary,
  region table (state, bodies, activation wait, deferrals),
  memory table (categories, in-use/evictable, budget
  violations), cook table (queue, per-kind latency), anomaly
  counters with recent events, persistence last-save/load
  summary. Data comes exclusively from `PhysicsSnapshot` via
  the public API; the panel holds no physics pointers.
- **Debug data buffers**: shapes/AABBs/contacts/island
  coloring exposed as plain buffers from the physics layer
  (ADR-0012 s.12), refreshed on demand at step boundaries,
  bounded by config caps with named truncation reporting.
  Viewport drawing of these buffers uses existing editor
  rendering; whether drawing ships in 009 P2 or waits for M6
  is Q7 — the data contract is P2 either way.
- **World Observatory bridge**: `PhysicsStatsView` fills the
  world snapshot's physics section; world budgets gain
  optional physics limits evaluated through the same
  violation mechanism.
- Editor absence in Shipping is already enforced
  (`check_no_editor_symbols.py`); 009 adds no editor symbols
  to runtime libraries.

## 13. Acceptance matrix

All items are quantified; "works" without a number is not a
pass. O-items run under `[observatory]` test tags plus the
full suite.

| ID | Item | Gate |
|---|---|---|
| O1 | Determinism under observation | 600-step capture SHA-256 identical for Off/Counters/Full at 1/2/4/8 workers, incl. cross-region scene; timings excluded from hash |
| O2 | Metric correctness vs independent reference | Snapshot counts equal independent recounts from public state (body iteration, published manifolds, island query) exactly; percentiles equal sorted-reference computation on the same window |
| O3 | Overhead bound | dense257 awake: Full vs Off P50 step overhead ≤ 1%; zero in-step allocations after warmup (counting allocator); memory self-report ≤ s.10 bounds |
| O4 | S21 re-run | S21 measurement with observatory Full: peak ≤ 451,072 B (baseline 443,859 B); scope disclosure unchanged |
| O5 | Persistence non-interference | Save files byte-identical Off vs Full; golden files unchanged; `[persistence]` 43 cases + S1–S26 matrix green |
| O6 | Memory accounting accuracy | Category sums vs counting-allocator live bytes within declared per-category tolerance; source/cooked/BVH/cache split present; in-use vs evictable correct on scripted eviction scenario |
| O7 | Cook observability (TD-04 evidence) | Per-kind × scale cook table produced on corpus; queue/cancel/finalize latencies measured; load-recook (S17 scenario) timed |
| O8 | Budget violations | Scripted over-budget scenes produce exactly the named violations; in-budget scenes produce none (no false positives) |
| O9 | Region observability | Activation-wait/deferral/StaticPending durations match scripted streaming scenario expectations within stated tolerance |
| O10 | Anomaly accounting | Injected clamp/quarantine/depenetration/capacity scenes increment counters and emit events 1:1 |
| O11 | Editor + Shipping | Editor smoke renders live panel from snapshot; Shipping build passes no-editor-symbols audit and Counters-level smoke |
| O12 | Lifecycle | Body churn + world destroy/recreate + shutdown: no stale aggregates, named `ShutDown` errors, ASan-clean |
| O13 | Export & reproducibility | JSON/text snapshot parses back to equal values; benchmark counts bit-reproducible across runs |
| O14 | Full regression | Full suite + CTest green; clean build zero warnings; TD-M5-002-01 retention report + policy decision recorded (s.7) |

## 14. Phases

- **P1 — Metrics core.** `PhysicsObservatory` + step records +
  ring/percentiles + snapshot/export + budgets; stage timing
  completion (region-sync/character split, iterations used);
  memory accounting (s.6, TD-01 exposure); cook instrumentation
  (s.8 measurement); benchmark scene registry + reporting;
  determinism/overhead/S21 gates O1–O8 (O4/O5 included from
  P1 — non-interference is proven when the core lands, not
  deferred).
- **P2 — Editor integration.** Physics panel, debug data
  buffers, world Observatory physics view; O9/O11/O13.
- **P3 — Hardening.** Anomaly event completeness (O10),
  lifecycle/ASan (O12), TD-01 retention report + policy
  decision/implementation, TD-04 decision execution,
  overhead bound final evidence, O14 full acceptance.

Rationale: measurement before policy (both TD verdicts demand
data first); the snapshot API stabilizes in P1 before the
editor consumes it in P2; non-interference gates (O1/O4/O5)
sit in P1 because retrofitting them after editor work would
put the 008 guarantees at risk for the whole task.

## 15. Questions for GPT ruling

- **Q1 (placement)**: physics-layer `PhysicsObservatory` with a
  plain-view bridge into the world Observatory (proposed,
  s.4.1), or extend the world Observatory directly? The
  proposal keeps physics metrics owned by physics and mirrors
  the `GpuStatsView` precedent.
- **Q2 (levels)**: Shipping default = Counters, level fixed at
  world creation (proposed, s.10)? Is the ≤1% P50 overhead
  gate the right bound, or should Shipping default to Off with
  Counters opt-in?
- **Q3 (TD-M5-002-01)**: policy implementation inside 009 P3
  (proposed, evidence-gated), or exposure-only in 009 with the
  policy as a follow-on task? Either way the debt closes only
  on implemented policy or explicit carry-over ruling.
- **Q4 (TD-M5-002-04)**: if benchmarks show cook as
  bottleneck, is scheduling-only parallelism acceptable inside
  009 P3, with intra-cook parallelism as a separately gated
  task (proposed)? What latency budget defines "bottleneck"
  (proposed: P95 single-cook > 50 ms on corpus mid-scale, or
  S17 load recook > 25% of load time)?
- **Q5 (history)**: ring depth 600 steps (~10 s at 60 Hz)
  with on-demand percentiles (proposed)? Longer windows
  (e.g. 3600) cost ≤ 1.8 MiB — acceptable?
- **Q6 (persistence metrics)**: save/load cost counters in
  scope as designed (s.5.4, outside the capture path)?
- **Q7 (debug drawing)**: P2 delivers data buffers; viewport
  drawing in P2 via existing editor rendering, or data-only
  with drawing at M6 per ADR-0012 s.12's "M6 renders them"?
- **Q8 (benchmark corpus)**: scene set in s.11 sufficient as
  the PERF-005 evidence base, or are additional scenes
  required (e.g. 10^4-body scene per R-M5-02's trigger)?
- **Q9 (anomaly events)**: reuse the world event queue
  (proposed) vs a dedicated observatory callback?
- **Q10 (accounting tolerance)**: O6 tolerance standard —
  exact for container-accounted categories, declared-scope
  for allocator categories (proposed, S21 precedent)?

## 16. GPT design-review amendments (2026-12-09, binding)

Verdict: `docs/reviews/M5_009_DESIGN_REVIEW.md`. Q1–Q10
approved; P1 APPROVED FOR IMPLEMENTATION. Amendments:

1. **Shipping default is Off** (supersedes s.10's proposed
   Counters default). Editor Full, development Counters,
   Shipping diagnostic builds may explicitly select
   Counters/Full. Full vs Off P50 overhead ≤ 1% with
   P50/P95/P99 each measured; Off performs zero
   observatory-specific allocation; the Full ring is
   hard-capped at 300 KiB (record ≤ 512 B × 600).
2. **Memory accounting precision** (TD-M5-002-01, P1):
   Body/Broadphase/Manifold/Warm categories track known
   allocations exactly; Source/Cooked/BVH account actual held
   capacity; containers account by capacity; shared
   allocations are never double-counted; estimates and exact
   figures are kept separate; untrackable third-party bytes
   are never disguised as zero (the physics runtime has no
   third-party allocations; allocator-internal overhead is
   excluded and disclosed under the 008 S21 scope); in-use
   and evictable are separated; exact categories sum with
   zero difference and unclassifiable bytes land in
   Unclassified.
3. **Cook measurement** (TD-M5-002-04, P1): per-kind ×
   per-scale cook benchmarks plus queue/cancel/finalize
   latencies. 009 only measures — no physics-algorithm
   optimization and no intra-cook parallelism are authorized.
4. **Benchmark corpus B1–B12** (supersedes s.11's scene list):
   B1 empty, B2 static, B3 dynamic, B4 high-density contact,
   B5 sleep/wake, B6 cross-chunk, B7 character, B8 region
   sync/activation, B9 cook, B10 persistence, B11 64×500,
   B12 anomaly/cancel/recovery. Every benchmark records
   scale, environment, build, observatory level, warmup,
   rounds, P50/P95/P99, memory peak, determinism hash, and
   result.
5. **Anomaly dual channel**: counters plus structured events
   (kind, step, entity/resource ID, stage), bounded with
   overflow exposed, never modifying state, never written to
   disk synchronously on the physics thread, callbacks
   non-reentrant, recording failure itself diagnosable. Full
   per-occurrence 1:1 emission may complete in P3; P1 keeps
   counters exact and the event interface in place.
6. **Versioned diagnostic export**: Schema Version, Build ID,
   Physics Config Hash, Benchmark ID, level, and step range
   on every export. Diagnostic exports are separate from
   saves and reproducible (same snapshot + metadata → same
   bytes; no wall-clock fields).
7. **Lifecycle isolation**: world destroy/recreate, region
   unload, and editor close must not pollute the observatory,
   leave dangling references, cross-contaminate worlds, or
   leak storage. The observatory is owned per world and holds
   no BodyId/pointer-keyed state.
8. **Performance/determinism separation**: timings are
   reporting-only and never enter hashes or decisions.
9. **P1 gates**: O1 determinism invariant; O4 overhead; O5
   memory budget + Off zero allocation + zero in-step
   observatory allocation; 008 saves byte-identical on/off;
   S21 re-run at Full ≤ 451,072 B; `[persistence]` regression
   continuity; TD-01 classified accounting complete; TD-04
   cook benchmarks + latencies complete.
10. **Percentile definition (unified)**: nearest-rank over
    ascending-sorted samples, rank = ceil(p/100 · n) clamped
    to [1, n]. All observatory and benchmark percentiles use
    this definition so independent recomputation matches.
