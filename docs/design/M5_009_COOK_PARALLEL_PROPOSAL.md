# WF-M5-009 TD-M5-002-04 Cook Parallelism — Decision & Internal-Parallelism Proposal

Status: DECISION RECORD + PROPOSAL (WF-M5-009 P3-03, GPT P2
verdict 2026-12-09, `docs/reviews/M5_009_P2_REVIEW.md`).
Scheduling-level parallelism is implemented and verified
in P3. Cook-internal parallelism is **proposed, not
implemented**: it requires its own design review per the
verdict. TD-M5-002-04 remains OPEN until GPT rules on
this package at the P3 closing review.

## 1. Bottleneck thresholds (binding)

- Single-cook P95 > 50 ms, or
- Load-time recook > 25% of load time.

## 2. Measured evidence (P3)

Repeated-sample cook latencies per kind × scale, async
queue/cancel/finalize latencies, and load-recook shares
(serial vs scheduling-parallel), measured by
`tests/test_physics_observatory_p3.cpp`; full numbers in
`docs/evidence/m5_009p3_evidence.md`.

Environment: Ubuntu 24.04.5 VM, 4 visible vCPUs at 1.5
shared-CPU allocation, loadavg ≈1.1–1.4 during
measurement. Hull corpus points lie on the sphere
surface (worst case: nearly every point is a hull
vertex). Percentiles are nearest-rank (unified
definition).

Single-cook latency, repeated samples (synchronous
registry, request → Ready):

| Corpus | n | P50 (ms) | P95 (ms) | P99 (ms) |
|---|---|---|---|---|
| hull100 | 12 | 2.12 | 2.34 | 2.34 |
| hull500 | 12 | 47.62 | 52.48 | 52.48 |
| hull1000 | 12 | 194.38 | 258.92 | 258.92 |
| hull2000 | 12 | 889.38 | 1006.26 | 1006.26 |
| mesh8192tri | 8 | 4.92 | 5.22 | 5.22 |
| mesh131072tri | 6 | 119.16 | 136.72 | 136.72 |

Async burst (24 × hull500, 2 workers): wall 941.8 ms;
queue mean 432.7 ms; cook mean 76.7 ms, max 98.9 ms;
finalize mean 0.0004 ms; cooking peak 2. Cancellation
(4 × hull2000): cancel→terminal P95 273.4 ms, registry
cancel-latency mean 137.0 ms, 4/4 cancelled (cooks
observe the flag between hull insertions; latency is
bounded by the insertion quantum, not by job scheduling).

Load recook (16 unique hull700 descriptors, min of 3):

| Schedule | Cook wait (ms) | Load total (ms) | Recook share |
|---|---|---|---|
| Serial (pre-P3) | 1510.4 | 1552.8 | 97.3% |
| Parallel (P3, 4 workers) | 1129.1 | 1190.9 | 94.8% |

A bare registry burst of the same 16 cooks on 4 workers
takes 1184.3 ms, so the load path itself adds no
serialization beyond cook scheduling; the modest 1.34×
speedup is bounded by this VM's 1.5 shared-CPU
allocation (per-cook time inflates under concurrency:
burst cook mean 76.7 ms vs 47.6 ms serial P50 at
hull500). Scaling on unshared hardware is NOT VERIFIED.
For contrast, the S17/B11 dedup-dominated load recooks
1 unique shape (P1 B10: shapes_cooked=1), so its
recook share is negligible; the 25% threshold binds
only for unique-shape-heavy saves like the stress case
above.

## 3. Decision

**Bottleneck confirmed.** Single-cook P95 crosses the
50 ms threshold at hull500 (52.5 ms, worst-case surface
distribution) and grows superlinearly (hull2000:
1006 ms); mesh131072tri crosses at 136.7 ms. Load
recook exceeds 25% of load time for unique-shape-heavy
saves (97% serial in the stress case). Both thresholds
bind, so "not a bottleneck" is not available.

Scheduling-level parallelism (s.4) is implemented: it
cuts load cook wait by 25% on this CPU-capped VM and
removes the artificial serialization for any worker
count, but it cannot reduce a single hull2000 cook's
~1 s latency. That remainder is cook-internal and is
addressed by the s.5 proposal, submitted for its own
design review per the verdict. No cook-internal
parallelism is implemented in P3.

## 4. Scheduling-level parallelism (implemented in P3)

Load-time descriptor recook previously registered and
waited one hash at a time, serializing async cooks that
the JobSystem could have run concurrently.
`stage_physics_load` (`src/physics/physics_save.cpp`)
now registers every needed descriptor first (submitting
all cooks), then waits under the shared load deadline.

Gates, verified in P3 tests:

- **Bit-identical output:** cooked geometry per shape is
  schedule-independent (deterministic cook, S24); loaded
  worlds hash identically serial vs parallel.
- **Failure semantics unchanged:** all-or-nothing returns
  the first error in sorted-hash order; partial recovery
  drops exactly the referencing chunks per failed hash;
  the injected-cook-failure path behaves identically.
- **Cancellation/timeout:** the shared deadline bounds
  the whole recook phase; outstanding cooks are owned by
  registry entries (shared ownership), so a timed-out
  load cannot dangle a running cook.
- **S21 adjacency:** save path untouched; load peak
  grows only by concurrent cooks' working sets, bounded
  by the JobSystem worker count. S21 (save peak) re-runs
  green at Full.
- **Synchronous registries** degenerate to the previous
  serial behavior (registration cooks inline).

Burst registration was already scheduling-parallel
(request_shape submits to the JobSystem); P3 measured
its queue/cancel/finalize latencies rather than changing
it.

## 5. Cook-internal parallelism proposal (for GPT review)

### 5.1 Where the time goes

The convex-hull cook dominates single-cook latency at
large point counts (s.2). The hull builder is an
incremental single-threaded algorithm: each inserted
point scans visible faces and rebuilds the horizon.
Mesh BVH construction (binned SAH, TD-M5-002-03) is the
second candidate at very large triangle counts.

### 5.2 Proposed design (hull first)

1. **Deterministic partitioned hull.** Partition input
   points by a fixed spatial rule (octant by sign of
   coordinates relative to the centroid, ties broken by
   input index — a pure function of the canonical input,
   so partitioning is schedule-independent). Build
   sub-hulls in parallel (JobSystem jobs), then merge
   sub-hulls with the existing incremental merger in a
   fixed partition order. Merging convex hulls of a
   partition yields the hull of the union; the merge
   order is fixed, so the final face set is a pure
   function of the input.
2. **Bit-identity requirement.** The merged hull must
   match the serial hull's accounted output exactly
   (vertex set, face set, mass properties) on the S24
   corpus, or the parallel path stays disabled. Face
   ordering is canonicalized (existing canonicalization
   sorts hull output) before comparison.
3. **Cancellation.** Partition jobs observe the entry
   cancel flag between point insertions (same polling
   discipline as the serial cook); a cancelled cook
   publishes nothing (existing finalize contract).
4. **Memory bound.** Partition sub-hulls hold at most
   the serial peak plus one merge frontier per active
   partition; concurrency is bounded by the JobSystem
   worker count and a per-cook partition cap (8).
   Peak is measured against the serial peak in the
   acceptance tests (S21-adjacent disclosure).
5. **Threshold gating.** Internal parallelism engages
   only above a measured point-count threshold (from
   s.2 data, where serial P95 crosses 50 ms); below it
   the serial path runs unchanged.
6. **Fallback.** Any partition/merge inconsistency
   (non-manifold intermediate, degenerate partition)
   falls back to the serial cook for that shape, counted
   in cook observability — never a silent approximate
   hull.

### 5.3 Mesh BVH (second phase, only if data demands)

Binned-SAH BVH build parallelizes by subtree with the
same determinism discipline (fixed binning, fixed split
order, canonical node ordering). Proposed only if the
s.2 table shows mesh cooks crossing the threshold at
corpus scales after the hull work.

### 5.4 Acceptance gates for the future task

- S24 bit-identity corpus (serial vs parallel cooked
  bytes equal) across hull scales and degenerate inputs.
- Cancel/finalize latency no worse than serial bounds.
- Peak-memory measurement vs serial, disclosed.
- P95 improvement at hull2000 demonstrated on repeated
  samples; no regression below the engagement threshold.
- Full `[shapes]` + `[persistence]` + `[observatory]`
  regression.

### 5.5 Risks

- Merge correctness for coplanar/degenerate partitions
  (mitigated by serial fallback + S24 corpus).
- Determinism drift if partition assignment ever reads
  scheduling state (forbidden by construction: pure
  function of canonical input).
- Worker contention with broadphase/narrowphase jobs
  during load (bounded by JobSystem priorities; load
  recook already shares the pool).

## 6. Debt disposition proposal

The measurement half of TD-M5-002-04 is complete, and
the scheduling-level half is implemented and verified.
The remaining single-cook latency at large hull scales
is addressed by the s.5 proposal. Closure of the debt
is proposed only for the scheduling scope; the
internal-parallelism scope should be carried as its own
gated task if GPT accepts the proposal, with
TD-M5-002-04 staying OPEN until that task lands or GPT
rules the measured latency acceptable.
