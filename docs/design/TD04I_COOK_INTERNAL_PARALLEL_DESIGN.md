# TD-M5-002-04I Deterministic Cook Internal Parallelism — Design

Status: **DRAFT — pending GPT independent design review.**
Implementation is NOT approved (GPT verdict 2026-12-10,
`docs/reviews/M5_009_CLOSING_REVIEW.md`: TD-M5-002-04 split;
scheduling-level parallelism CLOSED; TD-M5-002-04I OPEN /
admitted to independent design review only). This document
answers the eight design-review questions. It proposes;
the review decides. No implementation conclusion is taken
here, and nothing in this design may be implemented during
WF-M5-010 (010 prohibition: no cook-internal parallelism).

Basis documents:

- `docs/design/M5_009_COOK_PARALLEL_PROPOSAL.md` §5 (P3
  proposal: deterministic partitioned hull).
- `docs/evidence/m5_009p3_evidence.md` §3 (cook
  measurements; cancel P95 273.4 ms retained in the record).
- Current implementation (read-only reference):
  `src/physics/convex_hull.cpp` (incremental hull builder),
  `src/physics/shape_registry.cpp` (async cook, cancel flag,
  finalize contract), M5-008 descriptor semantics
  (canonical source bytes + SHA-256 hash defense).

## 0. Problem restatement (measured)

Single-cook latency (synchronous registry, request → Ready;
sphere-surface corpus = worst case, nearly every point is a
hull vertex; nearest-rank percentiles):

| Corpus | n | P50 (ms) | P95 (ms) |
|---|---|---|---|
| hull100 | 12 | 2.12 | 2.34 |
| hull500 | 12 | 47.62 | 52.48 |
| hull1000 | 12 | 194.38 | 258.92 |
| hull2000 | 12 | 889.38 | 1006.26 |
| mesh8192tri | 8 | 4.92 | 5.22 |
| mesh131072tri | 6 | 119.16 | 136.72 |

Cancellation (4 × hull2000): cancel→terminal P95
**273.4 ms**, mean 137.0 ms. Root cause identified in code:
the builder polls the cancel flag every 1024 insertions
(`(i & 1023) == 0` in `convex_hull.cpp`); at hull2000
late-stage insertion cost the 1024-insertion quantum is
≈273 ms. The latency is a polling-quantum artifact, not a
scheduling limit.

The serial builder's relevant properties (all load-bearing
for this design):

1. Input is canonicalized first: lexicographic sort, exact
   duplicate removal, −0.0 normalized. Construction order is
   therefore a pure function of the input point set
   (ADR-0012 §4).
2. Incremental insertion with a visibility epsilon: first
   pass inserts with `eps`, a second pass re-inserts
   coplanar extensions with strict `0.0`. Final output is
   canonicalized (sorted) before accounting.
3. Degenerate inputs (<4 unique points, no-horizon) fail
   with named errors; nothing is silently substituted.
4. The registry finalize contract publishes nothing for a
   cancelled or failed cook.

## 1. Deterministic partitioning (Q1)

### 1.1 Partition rule

Partitioning operates on the **canonical point array**
(after the existing sort + dedup + −0.0 normalization), so
the partition assignment is a pure function of the input
point set and the partition-count function — never of
scheduling state, worker identity, or timing.

- Partition count `P(n)` is a deterministic function of the
  unique-point count `n` only:
  `P = clamp(ceil(n / 256), 1, 8)`. `P` does not depend on
  the worker count (see §3).
- Assignment: octant by the sign bits of
  `(p − centroid)`, where `centroid` is computed in double
  precision by summation over the canonical array in index
  order (fixed summation order ⇒ bit-stable). Ties
  (coordinate exactly equal to the centroid component) go to
  the non-negative side; remaining ambiguity is impossible
  because assignment uses only the sign bits and the point
  itself.
- Empty or degenerate octants (<4 points, or all points
  coplanar within the builder epsilon) are merged into the
  lowest-index non-degenerate octant by a fixed rule
  (ascending octant index), reducing the effective partition
  count deterministically. If fewer than 2 effective
  partitions remain, the cook falls back to serial (§6).

Octants are chosen over contiguous sorted-order slabs
because spatial locality minimizes sub-hull overlap: a
slab of the lexicographic order spans the full y/z extent,
so slab sub-hulls share most of their boundary; octant
sub-hulls meet only near the centroid planes. The cost of
octant assignment is O(n) with a tiny constant.

### 1.2 Merge order

Sub-hull results are merged in **fixed partition-index
order** (0, 1, …, P−1), regardless of completion order.
Workers may finish partitions in any order; results are
buffered per partition index and consumed in index order.
Two merge strategies are proposed (§2.2); both consume
partitions in index order.

### 1.3 Determinism argument

Every stage is a pure function of the canonical input:
canonicalization (existing), centroid (fixed-order double
sum), octant assignment (sign bits), degenerate-octant
folding (fixed rule), sub-hull builds (existing builder on
a deterministic subset — the subset itself is presented to
the builder as a canonical sorted array, so sub-builds are
bit-stable), merge (fixed order). No stage reads clocks,
thread ids, completion order, or memory addresses. The
output is therefore a pure function of `(input point set,
P(n), cook configuration)` — the same determinism class as
the serial cook.

Verification: §3.2 worker-matrix test plus a
partition-assignment unit test asserting identical
assignment vectors across repeated runs and worker counts.

## 2. Bit-identity with the serial cook (Q2)

### 2.1 Where bit-identity holds by construction

For inputs in **general position** (no four coplanar
points within the builder epsilon, no three collinear on a
hull edge), the convex hull's face set is mathematically
unique. Any correct builder produces the same vertex set
and the same (simplicial) face set; existing output
canonicalization (sorting) then yields identical accounted
output. Bit-identity on such inputs follows from hull
uniqueness, not from replicating the serial insertion
history.

A second exactness fact makes partitioned construction
sound: **every vertex of conv(S) is a vertex of
conv(S_p) for its partition p** (a point that is not a
convex combination of other points of S is not a convex
combination of the subset S_p). Hence the union of
sub-hull vertex sets is a superset of the true hull vertex
set, and building the hull of that union yields the hull
of S.

### 2.2 Where bit-identity can break, and the two merge strategies

Bit-identity risk concentrates in **degenerate
configurations**: coplanar point sets on a hull face,
collinear points on hull edges, and epsilon-visibility
borderline cases. The serial builder resolves these
through its specific insertion history (eps pass, then
strict coplanar pass). A partitioned build sees different
intermediate hulls, so a coplanar point that the serial
builder absorbs into a face may appear as a sub-hull
vertex and, if inserted during merge, split that face
differently — same geometry, different triangulation,
different accounted bytes, and potentially different
last-bit mass-property sums (summation over a different
face decomposition).

Two merge strategies are proposed; they differ exactly in
how they treat this risk:

- **M1 — Rebuild from vertex union.** Merge = run the
  existing serial builder on the canonical sorted union of
  sub-hull vertex sets. The merge therefore reuses the
  serial eps/coplanar passes verbatim. Residual risk: the
  merge builder's input omits points that were interior to
  their sub-hull but coplanar with a final face; the serial
  builder would have inserted such a point in its strict
  pass. M1 alone does not guarantee bit-identity on
  coplanar corpora.
- **M2 — Incremental pair-merge.** Merge = start from
  partition 0's sub-hull, then insert each subsequent
  partition's sub-hull vertices with the existing
  `insert_point` machinery in fixed partition order
  (vertices within a partition in canonical order). M2
  preserves sub-hull face structure where possible and is
  faster when the vertex union is large (§9.1), but its
  intermediate states diverge further from serial history,
  so its degenerate-case surface is larger than M1's.

### 2.3 Proposed identity mechanism: shared canonicalization + degeneracy fallback

To make bit-identity a **proved property of the output**
rather than a hope about insertion history, the design
proposes a canonicalization step applied **identically in
both paths** (serial and parallel), after hull construction
and before accounting:

1. Merge coplanar adjacent faces (normal agreement within
   the builder epsilon and shared edge) into polygonal
   faces.
2. Remove vertices that lie on a merged face's plane
   (within epsilon) and inside its polygon — they carry no
   geometry.
3. Re-triangulate each polygonal face by a deterministic
   fan from its lowest canonical vertex index.
4. Sort faces/vertices canonically (existing step).

If both paths pass through the same canonicalization, the
accounted output depends only on the hull **geometry**
(vertex set + face planes), which §2.1 shows is unique.
Bit-identity then reduces to: both paths produce the same
geometry. Geometry equality is checkable in tests by
comparing canonicalized bytes (the acceptance gate, §10).

Cases canonicalization cannot prove — epsilon-borderline
coplanarity where face merging itself is ambiguous — are
detected (a face pair whose normal agreement falls inside
a guard band around the epsilon) and routed to **serial
fallback** (§6), counted with a named reason. The fallback
rate on degenerate corpora is a reported acceptance
metric; a fallback is a correct outcome, never an
approximate hull.

**Decision required from GPT (Q2 fork):**

- **Path A (recommended):** shared canonicalization +
  degeneracy fallback, bit-identity as the acceptance gate.
  Cost: canonicalization also changes serial-path output
  bytes versus pre-04I builds on coplanar inputs (geometry
  unchanged). This requires a cook-version bump (§8) and
  re-validation of S24 recook equality under the new
  version. Same-build determinism (the ADR-0012 contract)
  is preserved; cross-build cooked-byte stability is not
  part of the contract (descriptors store source bytes).
- **Path B:** no canonicalization change; parallel path
  enabled only when a pre-check proves the input is in
  general position (no coplanar quadruples within epsilon
  among candidate hull vertices), serial otherwise.
  Bit-identity then holds by §2.1 uniqueness, but the
  pre-check is O(v²)-ish on candidate vertices and the
  parallel path silently never engages on the scanned-mesh
  corpora that need it most (coplanarity is common there).
- **Path C:** equivalence instead of bit-identity
  (geometry-equivalent hulls accepted; mass properties
  within stated tolerance). This weakens S24's bit-equality
  posture and changes restored-world physics in last bits
  versus serial recooks of the same save. Not recommended;
  listed for completeness with its cost stated.

The design proceeds on Path A pending the review's
decision; §10's gates are written so Path B can be
substituted without restructuring.

## 3. Worker-count behavior (Q3)

### 3.1 Design target: worker-count independence

Output must be a pure function of `(input, configuration)`
only. This is achieved by construction:

- `P(n)` depends on `n`, never on worker count (§1.1).
- Partition assignment and merge order are fixed (§1).
- Workers only affect **which** partition runs where and
  **when**; results are consumed by partition index.
- The concurrency degree (§9.2) may vary with load; it
  changes scheduling only, never partition count or order.

### 3.2 Proof path and test design

- **Worker-matrix test:** for each corpus input (hull
  scales 100/500/1000/2000, coplanar/degenerate corpora,
  duplicate-heavy, collinear-edge cases), cook with
  1/2/4/8 workers and with forced completion-order
  permutation (test hook delaying partition jobs by index);
  assert cooked-byte hash equality across all runs and
  against the serial reference.
- **Assignment stability test:** partition assignment
  vector hashed per corpus; asserted identical across
  runs.
- **Load-path test:** scheduling-parallel recook (closed
  scope) with internal parallelism enabled: loaded-world
  hash equals serial-load hash (extends the P3 gate).

## 4. Cancellation response (Q4)

### 4.1 Target

Current measured bound: cancel→terminal P95 **273.4 ms**
(hull2000), set by the 1024-insertion poll quantum.

Proposed target: **cancel→terminal P95 ≤ 50 ms** at
hull2000, with P50 ≤ 16 ms. Rationale: 50 ms keeps a
cancelled cook inside one interactive frame budget at
20 Hz UI responsiveness and is achievable by quantum
reduction alone (below) without restructuring the builder;
16 ms P95 would require preemption inside a single
insertion's face scan at extreme face counts, which the
chunked scan (below) bounds but the merge tail may still
exceed on contended hardware — 50 ms P95 is the honest
gate, 16 ms is tracked as a stretch metric.

### 4.2 Polling design

- Insertion quantum: poll every **64 insertions** in
  sub-builds and in the merge rebuild (M1) / merge
  insertions (M2). At hull2000 late-stage cost
  (~0.27 ms/insertion average implied by the 273.4 ms
  measurement), 64 insertions ≈ 17 ms worst-case quantum.
- Face-scan chunking: `insert_point` scans all faces;
  chunk the visibility scan to poll at least every 4096
  faces so a single insertion into a very large hull
  cannot exceed the quantum by itself.
- Time-based backstop: every 256 insertions, compare
  `steady_clock` against the last poll; if >8 ms elapsed,
  poll immediately. Clock reads are amortized (1 per 256
  insertions) and do not affect determinism (polling reads
  the cancel flag only; it never alters construction).
- Partition jobs poll the same entry cancel flag; on
  cancel, in-flight partitions abort at their next poll,
  unstarted partitions never start, and the merge never
  runs. Finalize publishes nothing (existing contract).
- The finer quantum applies to the **serial path as well**
  (same builder code): serial cancel P95 improves by the
  same mechanism. Polling cost: one relaxed atomic load per
  64 insertions is below measurement noise; the acceptance
  suite re-measures serial P95 latency to prove no
  regression (§10).

### 4.3 Validation

Cancel-injection matrix: for hull500/1000/2000 and
mesh131072, inject cancel at randomized times (≥100
samples per scale, seeded), record cancel→terminal
P50/P95/P99 for serial and parallel paths; assert P95 ≤
50 ms and no published output for any cancelled cook;
assert registry counters (`cooks_cancelled`, cancel
latency stats) reconcile. Include cancel-during-merge and
cancel-before-start cases explicitly.

## 5. Memory temporary peak (Q5)

### 5.1 Bound

Let `n` = unique points, `P` = partitions, `v_p` =
sub-hull vertices of partition p, `V = Σ v_p ≤ n`,
`F_p ≤ 2·v_p` sub-hull faces. Temporary allocations of the
parallel path, beyond the serial path's own working set:

- Partition index arrays: `4·n` bytes (uint32 per point).
- Sub-hull results held until merge: `Σ (v_p·12 + F_p·12)`
  bytes ≈ `36·V ≤ 36·n` bytes (Vec3 vertices + 3×uint32
  faces).
- Concurrent sub-build working sets: at most `W` (worker
  count) builders alive, each bounded by its partition's
  serial working set; summed ≤ serial working set of the
  full input in the worst case (partitions are disjoint).
- Merge frontier (M2) or merge input array (M1): `≤ 12·V`
  bytes.

Formula bound:

```
Peak_parallel ≤ Peak_serial + 4n + 48·V + 12·V
              ≤ Peak_serial + 64·n   (bytes, V ≤ n)
```

At n=2000 that is ≤128 KB above the serial peak; at
n=100,000 (extreme hull corpus) ≤6.4 MB. The bound is
linear and small because sub-hull storage replaces, rather
than duplicates, the serial face storage.

### 5.2 Budget interaction

- **S21 (451,072 B)** bounds the **save** peak. Cook does
  not run inside save capture; the parallel path adds
  nothing to the save path. S21 is re-run as a regression
  gate (§10) to prove the negative.
- **Cook memory ledger (009):** temporary buffers are
  charged to the cook transient category while alive and
  released at finalize; cooked+BVH+source accounting is
  unchanged. The TD-M5-002-01 cache byte budget (256 MiB)
  governs retained entries, not transients; transients are
  bounded by §5.1 and by the per-cook cap below.
- **Per-cook transient cap:** configurable, default
  64 MiB estimated by the §5.1 formula before starting.
  Estimate above cap ⇒ reduce `P` (recompute assignment
  with fewer partitions — still deterministic) or fall
  back to serial (§6). A global concurrent-transient
  budget across cooks is enforced by the degree control
  in §9.2.

### 5.3 Validation

Counting-allocator measurement (009 methodology) of
parallel vs serial peak per corpus; assert measured peak
≤ formula bound and ≤ serial + 64n; assert ledger
transient returns to zero after finalize, cancel, and
fallback.

## 6. Serial fallback (Q6)

Fallback = discard all partial parallel work and run the
existing serial cook on the original canonical source,
inside the same registry entry and cancel flag.

Triggers (each counted with a named reason in cook
observability):

1. Fewer than 2 effective partitions after degenerate
   folding (§1.1).
2. Degenerate sub-hull: a partition whose points are
   coplanar/collinear such that its sub-build fails with a
   named degenerate error **while the full set is not
   degenerate** (if the full set is degenerate, the serial
   error is the correct result and surfaces directly).
3. Canonicalization guard-band hit (§2.3): coplanarity
   ambiguity that canonicalization cannot prove.
4. Non-manifold or no-horizon intermediate during merge.
5. Transient estimate above cap after partition reduction
   (§5.2).
6. Internal inconsistency detected by merge validation
   (e.g., merged vertex count exceeding union count —
   impossible by §2.1, asserted as a guard).

Semantics:

- The fallback result is exactly the serial cook's result
  (same code path, same canonical source): bit-identity
  with a serial-only run holds trivially for fallback
  cooks.
- Partial results are never published; the finalize
  contract is unchanged. A fallback is not an error and
  does not surface to callers except through observability
  counters (fallback count + reason histogram).
- If the serial fallback itself fails (genuinely
  degenerate input, allocation failure), the named serial
  error surfaces, preserving existing cook failure
  semantics: load all-or-nothing returns the first error
  in sorted-hash order; partial recovery drops exactly the
  referencing chunks. Fallback does not reorder errors
  because it completes inside the single cook before
  finalize.
- Cancellation during fallback behaves as serial
  cancellation (§4 quantum applies).

## 7. Enable threshold (Q7)

Engagement is decided by **unique-point count after
dedup** (deterministic, known before building):

- Hull: enable when `n ≥ 512`. Basis: hull500 P95
  52.48 ms crosses the 50 ms bottleneck threshold;
  hull100 P95 is 2.34 ms, where partition overhead
  (assignment O(n), job submission, merge) would dominate.
  512 sits at the measured crossing; the prototype phase
  (§11) re-measures the crossover on the acceptance
  corpora and may adjust the constant with data.
- Below threshold the serial path runs **unchanged**
  (same code, same output, no partition allocation):
  zero regression risk for small shapes, which are the
  overwhelming majority of cooks.
- Configurability: `CookSettings.internal_parallel_min_points`
  (default 512; `0` disables internal parallelism
  entirely; values below 64 are clamped to 64 to avoid
  pathological job overhead). The threshold is part of
  cook configuration identity for observability but does
  not affect output (§3: output is threshold-independent
  by bit-identity).
- Mesh BVH (second phase, §11): candidate threshold
  ≥65,536 triangles (mesh131072 P95 136.72 ms vs
  mesh8192 5.22 ms), gated on post-hull data.

## 8. S21 and persistence semantics (Q8)

- **Descriptors:** M5-008 stores canonical **source**
  bytes verbatim with SHA-256 hash defense (full-byte
  collision compare). Internal parallelism changes only
  how cooked geometry is computed from the source; source
  bytes, descriptor bytes, and save bytes are **unchanged**
  (format impact: zero).
- **Content addressing:** shape identity is the source
  hash; unchanged.
- **Cooked output:** under Path A (§2.3), canonicalization
  is shared by both paths, so for any given build the
  cooked output is unique. Versus pre-04I builds, cooked
  bytes may differ on coplanar inputs (geometry identical,
  triangulation canonicalized). Handling: **cook-version
  bump**; S24 recook bit-equality is re-validated under
  the new version (recook of a stored descriptor with the
  new builder must reproduce the new canonical output
  deterministically). Restored worlds recook from source,
  so no save migration is needed; physics equivalence
  across the bump rests on geometry identity, and mass
  properties are recomputed from canonical faces in both
  paths.
- **S21:** save peak untouched (§5.2); S21 re-run is a
  mandatory gate.
- **Determinism contract:** same-build determinism
  (ADR-0012) preserved; the parallel path introduces no
  new nondeterminism source (§1.3, §3.1).

## 9. Composition with scheduling-level parallelism

Scheduling-level parallelism (closed scope) runs multiple
cooks concurrently; internal parallelism splits one cook.
Composed naively they oversubscribe the JobSystem pool.

### 9.1 The merge-cost caveat (measured-data honesty)

On the sphere-surface worst case, `V ≈ n` (nearly every
point is a sub-hull vertex), so M1's merge rebuild costs
nearly a full serial build and end-to-end speedup tends
toward ~1.3–1.6× (sub-builds parallelize, merge does
not). M2's pair-merge inserts only boundary-crossing
vertices effectively, but worst-case remains
`O(V · F)`-ish. On realistic scanned-mesh corpora
(interior points abundant), `V ≪ n` and both strategies
speed up substantially. The prototype (§11) must measure
the `V/n` ratio and end-to-end P95 on both corpus classes
before the implementation review chooses M1 vs M2. The
performance gate (§10) is therefore stated per corpus
class, not as a single number.

### 9.2 Thread budget

- One JobSystem pool; partition jobs are submitted as
  ordinary jobs at cook priority.
- **Degree control:** a cook's partition concurrency
  degree `D = min(P, max(1, floor(workers / active_cooks)))`,
  sampled at cook start. `D` affects scheduling only
  (§3.1). Under load recook with many active cooks, `D→1`
  and scheduling parallelism dominates (the closed-scope
  behavior); a single large cook gets `D = min(P, workers)`.
- Global transient budget (§5.2) caps summed partition
  temporaries across cooks; excess cooks queue partitions
  rather than allocating.
- No nested blocking: partition jobs never wait on other
  jobs; the merge runs on the cook's owning job after
  partition completion is signaled through the existing
  job completion mechanism (no worker ever blocks a pool
  thread waiting for pool work).

## 10. Acceptance gates (draft)

All gates on repeated samples with environment recorded
(009 methodology); bounds are not relaxed to pass.

1. **Bit-identity gate:** cooked bytes (canonicalized
   output + mass properties) equal serial reference on the
   full corpus: hull 100/500/1000/2000, sphere-surface,
   scanned-style (interior-heavy), coplanar-face,
   collinear-edge, duplicate-heavy, near-degenerate
   epsilon-borderline, random-seeded sets. Fallback cases
   (§6) must be enumerated with reasons; bit-identity via
   fallback counts as pass but the fallback rate per corpus
   is reported.
2. **Worker-matrix gate:** §3.2 (1/2/4/8 workers +
   completion permutation) hash-equal.
3. **Cancel gate:** §4.3 matrix; P95 ≤ 50 ms at hull2000
   both paths; zero published outputs on cancel.
4. **Memory gate:** §5.3; measured peak ≤ serial + 64n
   and ≤ formula bound; ledger transient zero after
   finalize/cancel/fallback; S21 ≤ 451,072 B re-run green.
5. **Performance gate:** hull2000 P95 improvement ≥2× vs
   serial on the interior-heavy corpus and ≥1.3× on the
   sphere-surface corpus (per §9.1 honesty), repeated
   samples (n≥12), same environment record; no regression
   >5% at hull500; below-threshold path byte- and
   timing-identical to serial (it is the serial path).
   Exclusive-hardware scaling remains NOT VERIFIED until
   measured on uncontended hardware (standing label).
6. **Persistence gate:** [persistence] full green; S24
   recook bit-equality under the bumped cook version;
   save bytes for a fixed world identical before/after
   (descriptor invariance, §8); scheduling-parallel load
   hash equality re-run with internal parallelism on.
7. **Regression gate:** [shapes] + [narrowphase] +
   [observatory] + full suite + CTest; clean build zero
   warnings; ASan clean on cook paths (third-party leak
   attribution per standing practice).

## 11. Phasing (proposal)

- **Phase 0 — Prototype (evidence only):** partition +
  M1 merge + shared canonicalization behind a default-off
  flag in a test harness; measure `V/n`, bit-identity
  corpus results, fallback rates, cancel quantum effect,
  P95 deltas. No registry integration. Prototype evidence
  returns to GPT for the M1/M2 and Path A/B decision.
- **Phase 1 — Implementation:** chosen merge strategy,
  degree control, observability counters (fallback
  reasons, partition stats, transient peak), cook-version
  bump, threshold config.
- **Phase 2 — Acceptance:** §10 gates, evidence package,
  TD-M5-002-04I closing review.
- **Phase 3 (conditional):** mesh BVH internal parallelism
  (subtree-parallel binned SAH, same determinism
  discipline), only if post-hull data still crosses the
  50 ms threshold at corpus scales; separate review.

## 12. Risks and open questions

| # | Risk / question | Proposed handling (for review) |
|---|---|---|
| R1 | Coplanar canonicalization changes serial output bytes vs pre-04I builds | Cook-version bump + S24 re-validation (§8); geometry identity proved by canonical-byte comparison in tests. Alternative Path B avoids the change at the cost of engagement coverage — GPT to choose. |
| R2 | Sphere-surface worst case limits speedup (V≈n) | Per-corpus performance gates (§10.5); M2 pair-merge evaluated in prototype; no speedup claim beyond measured corpora. |
| R3 | Epsilon-borderline inputs flip canonicalization decisions across paths | Guard-band detection → serial fallback (§6.3); borderline corpus in bit-identity gate. |
| R4 | Oversubscription with scheduling parallelism + physics jobs during load | Degree control + single pool + priority (§9.2); load-path hash gate. |
| R5 | Finer cancel polling regresses serial latency | Poll cost measured in acceptance (serial P95 before/after); quantum 64 is 1 atomic load per 64 insertions — expected negligible, but gated. |
| R6 | Partition assignment sensitivity to centroid summation | Fixed-order double sum over canonical array; assignment stability test (§3.2). |
| Q-A | M1 vs M2 merge? | Prototype measures both on corpora; recommendation follows data. |
| Q-B | Cancel target 50 ms P95 sufficient, or require 16 ms? | 50 ms proposed as gate, 16 ms tracked; GPT to set. |
| Q-C | Threshold 512 points, or scale-aware (points × expected vertex ratio)? | 512 proposed; prototype may propose a refined predictor. |
| Q-D | Should mesh BVH parallelism be in 04I scope or its own debt? | Proposed Phase 3 conditional, separate review. |
| Q-E | Cook-version bump acceptable, or must cooked bytes stay stable across the change? | Bump proposed (§8); Path B is the no-bump alternative. |

## 13. Summary for the review

The design answers the eight questions as follows:
deterministic octant partitioning over the canonical array
with fixed merge order (§1); bit-identity via hull
uniqueness plus shared canonicalization with a
degeneracy fallback, with Paths A/B/C and their costs
stated for decision (§2); worker-count independence by
construction with a matrix test (§3); cancel target
P95 ≤ 50 ms via 64-insertion quantum + chunked face scan,
against the retained 273.4 ms record (§4); memory bound
`Peak_serial + 64n` with budget interaction and caps
(§5); serial fallback with named triggers preserving
existing failure semantics (§6); enable threshold
n ≥ 512 from measured P95 data (§7); zero descriptor/save
format impact, cook-version bump for canonicalization,
S21 re-run gate (§8). Composition with scheduling
parallelism, per-corpus performance honesty, acceptance
gates, phasing, and open questions are in §9–§12.
Implementation remains unapproved pending this review.
