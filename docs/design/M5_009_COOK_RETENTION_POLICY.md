# WF-M5-009 TD-M5-002-01 Cook Source Retention Policy

Status: POLICY DECISION (WF-M5-009 P3-02, GPT P2 verdict
2026-12-09, `docs/reviews/M5_009_P2_REVIEW.md`). Debt
TD-M5-002-01 remains OPEN until GPT closes it at the P3
closing review; this document is the decision + evidence
package, not a self-certified closure.

## 1. Question

The shape registry retains every live entry's source
description (canonical bytes) for the entry's lifetime, and
the bounded cooked-shape cache retains source + cooked
geometry for freed shapes. For large meshes this retention
is a major memory cost (TD-M5-002-01 registration,
WF-M5-002 closing review). The debt requires: measured
source/cooked/BVH/cache split (P1, done), then a retention
policy — retain, compress, re-read from assets, or reclaim
— that preserves retry, recook, content-addressing, and
the WF-M5-008 descriptor hash-collision defense.

## 2. Measured retention cost (P3)

Per-kind resident bytes for one live shape (canonical
source bytes vs accounted cooked geometry vs BVH), measured
by `tests/test_physics_observatory_p3.cpp` ("p3 TD-01
retention measurement per kind") through
`ShapeRegistry::memory_accounting()`; full numbers in
`docs/evidence/m5_009p3_evidence.md`.

| Kind | Source (B) | Cooked (B) | BVH (B) | Total (B) | Source share | LZ77 est. of source |
|---|---|---|---|---|---|---|
| sphere | 24 | 376 | 0 | 400 | 6.0% | 62.5% |
| box | 32 | 376 | 0 | 408 | 7.8% | 71.9% |
| hull100 | 1,224 | 7,064 | 0 | 8,288 | 14.8% | 99.1% |
| hull2000 | 24,024 | 136,264 | 0 | 160,288 | 15.0% | 98.1% |
| mesh128tri | 2,537 | 2,884 | 1,792 | 7,213 | 35.2% | 70.7% |
| mesh8192tri | 149,033 | 149,380 | 114,688 | 413,101 | 36.1% | 61.7% |
| mesh131072tri | 2,365,481 | 2,365,828 | 1,835,008 | 6,566,317 | 36.0% | 60.3% |
| heightfield129 | 66,596 | 70,180 | 0 | 136,776 | 48.7% | 1.2%* |
| compound32 | 1,944 | 13,944 | 0 | 15,888 | 12.2% | 11.1% |

\* The heightfield corpus uses constant heights; real
terrain heightfields compress worse. The LZ77 estimate is
a conservative greedy proxy measured in the P3 test, not
a shipped codec. Cooked bytes are container-accounted
(`accounted_bytes`), the P1 TD-01 exposure basis.

Reading: retained source is 6–15% of resident bytes for
primitives/hulls/compounds, ~36% for meshes, and up to
~49% for heightfields. The cache entry for mesh8192tri
charges 413,101 B (source + cooked + BVH) against the
byte budget.

## 3. What the retained source is load-bearing for

1. **Retry.** `retry_cook` resubmits a Failed/Cancelled
   cook from the retained source. Without it, a transient
   cook failure or cancellation would be unrecoverable
   without caller involvement.
2. **Recook on version bump.** `recook_shape` rebuilds a
   stale-version handle from the retained source
   (ADR-0012 s.6; WF-M5-008 S26 migration recooks persisted
   descriptors the same way at load).
3. **Content addressing.** The handle is the content hash
   of the canonical bytes; dedup and cache lookup are keyed
   by it. The registry must be able to prove a handle's
   canonical bytes on demand.
4. **WF-M5-008 hash-collision defense.** Descriptor
   registration full-byte-compares persisted descriptors
   against `canonical_bytes()` of the resident shape
   (008 design s.16.4). Reclaiming a live entry's source
   would silently disable that defense for live shapes.
5. **Persistence.** Save writes descriptors from resident
   canonical bytes; the bytes must exist at save time for
   every referenced shape.

All five are live-entry requirements. None applies to
cache entries: a cached shape has refcount zero, no body
references it, and its only value is avoiding a recook.

## 4. Options evaluated

### 4.1 Reclaim live-entry sources (rejected)

Dropping a Ready live entry's source saves the source
share (s.2) but breaks retry-after-failure (the entry
would need the source precisely when its cook failed),
version recook, `canonical_bytes()`, and therefore the
008 collision defense and save-time descriptor emission.
Every break is a correctness/semantics loss traded for a
memory saving that s.2 shows is the minority share for
the large kinds. Rejected.

### 4.2 Re-readable asset references (deferred, no path exists)

Reclaim-with-reread requires a runtime path that can
re-read a shape's source from an asset identity. M5 has
no such path: shape sources enter through the
`request_shape` API as descriptions, and physics shapes
have no asset-identity layer yet (asset
import/identity/metadata foundations are M6/M7 scope per
the roadmap addendum). WF-M5-008 saves embed canonical
bytes precisely so persistence does not depend on a
reread path. Inventing a reread path inside 009 would
expand scope into the asset system. Deferred to the
asset-identity work; the policy below keeps the door
open (cache eviction already proves recook-from-caller
works when a source is re-supplied).

### 4.3 Compress retained sources (rejected on data)

Canonical source bytes are dominated by float arrays
(points, vertices, heights). Measured compressibility
(s.2, LZ77 proxy): hull sources are incompressible
(98–99% — raw float point arrays); mesh sources reach
~60% (index data compresses, vertices do not);
compounds reach ~11% (repeated child descriptions);
heightfields vary with terrain smoothness. Priced
against resident totals, compression would save roughly
0% (hull), ~14% of total resident bytes (mesh:
36% share × ~40% saving), and a terrain-dependent
amount for heightfields. Against that stand the costs:
a codec dependency (vendoring + license ledger), decode
work inside `canonical_bytes()` (the 008 collision
defense compares resident bytes on the load path) and
save-time descriptor emission, plus a new failure mode
(decode error) in identity-critical paths. The cache —
where retention is optional and unbounded-by-bytes was
the real exposure — is bounded directly by s.5.2
without a codec. Compression is therefore rejected for
live entries and for the cache at this time; revisit
only if a future corpus shows source bytes dominating
resident totals (the P1 accounting makes that
detectable) or the asset system (s.4.2) brings a codec
with it.

### 4.4 Byte-bounded cache + explicit reclaim (adopted)

The cache is where retention is optional, and it was
bounded by entry count only (256 entries): 256 cached
large meshes could retain gigabytes. The policy bounds
the cache by accounted bytes as well, and makes
reclamation explicit and observable.

## 5. Policy (implemented in P3)

1. **Live entries retain their canonical source bytes for
   the entry's lifetime.** Release happens only through
   the existing refcount/step-boundary lifecycle. This is
   a formal policy conclusion, not an accident of
   implementation: s.3 lists the semantics that depend
   on it.
2. **The cooked-shape cache is bounded by entries AND
   bytes.** `ShapeRegistryConfig::cache_byte_budget`
   (world config `shape_cache_byte_budget`, default
   256 MiB, aligned with the 008 whole-save descriptor
   budget) charges each cache entry its retained source +
   cooked geometry + BVH by standalone accounting.
   Eviction is oldest-first until both bounds hold; a
   single entry larger than the budget is not retained.
3. **Eviction is observable.** `cache_evictions` and
   `cache_bytes_reclaimed` are reported in
   `ShapeRegistryStats` and `ShapeMemoryAccounting`;
   cache promotion (re-request) is not an eviction.
4. **Explicit reclaim.** `ShapeRegistry::clear_cache()`
   / `PhysicsWorld::clear_shape_cache()` release all
   evictable cache bytes on demand (memory-pressure
   response for hosts), returning charged bytes
   reclaimed. Live entries are untouched.
5. **Cook-version invalidation reclaims** old-version
   cache bytes through the same counted path.
6. **Semantics preserved under test:** retry after
   cancel, version recook, `canonical_bytes()` byte
   equality, content-addressed dedup, and the full
   `[persistence]` suite (008 descriptor defense) all
   pass with the budget active
   (`tests/test_physics_observatory_p3.cpp`).

## 6. Cost/benefit

- Benefit: cache retention is now hard-bounded in bytes
  (previously unbounded in bytes); hosts can reclaim on
  demand; eviction pressure is measurable instead of
  silent.
- Cost: an evicted shape recooks on re-request (cook
  cost table in the TD-M5-002-04 evidence); per-entry
  standalone accounting charges shared compound children
  per entry, so the budget is conservative (never
  under-counts).
- No change to live-entry memory: the measured live
  source share (s.2) is accepted as the price of the
  s.3 semantics.

## 7. Debt disposition proposal

TD-M5-002-01's requirements — record source/cooked/BVH/
cache separately (P1), distinguish in-use vs evictable
(P1), study compression/reread/reclaim without breaking
retry/version/content-addressing (s.4), define which
resources must retain source (s.5.1) — are met by the
implemented policy. Closure is proposed to GPT at the
P3 closing review; until then the debt stays OPEN.
