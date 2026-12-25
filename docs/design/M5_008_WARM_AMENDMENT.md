# WF-M5-008 Warm-Start Persistence Amendment (P3, APPROVED)

Status: **APPROVED** — ratified by GPT at the WF-M5-008 P3 &
overall closing review (2026-12-09,
`docs/reviews/M5_008_CLOSING_REVIEW.md`). Implemented in P3
(Build `wf-0.6.0-26ec2af`). This amendment is the
evidence-driven format change anticipated by design s.13.1
("if S5 fails, warm-cache persistence becomes a format-v2
amendment, not a threshold relaxation"); the S5 gate was not
relaxed.

## Supersession record

This amendment **supersedes** the original design-review Q1
ruling (warm-start cache exclusion in format v1, recorded in
`docs/reviews/M5_008_DESIGN_REVIEW.md` Q1 and design
s.4.2/s.13.1 of `docs/design/M5_008_PERSISTENCE_DESIGN.md`).
The original Q1 record is retained unchanged as history; this
amendment is the governing ruling from the 008 closing review
onward.

## Binding constraints (ratification conditions)

- `WarmStart` / `PersistentPoints` are **recovery-aid state
  only**: after full validation they may seed the solver cache,
  but they are never an authoritative source of world state.
  Body records remain the sole authority; restored poses are
  bit-equal with or without warm sections.
- Validation discipline is unchanged (checked arithmetic before
  allocation, finiteness, canonical pair ids, state-v3-only);
  corrupt warm data rejects the load under the default
  all-or-nothing policy. No silent drop, no geometry
  substitution.
- This amendment does **not** authorize persisting other
  derived state (islands, manifolds as authority, broadphase
  generations, region runtime state). Further derived-state
  persistence requires its own amendment with its own evidence
  gate.
- Cross-chunk warm entries belong to the pair.a home chunk;
  contacts whose pair.a chunk is not yet activated start cold
  and self-heal on activation (bounded; S12 regression
  retained in continuous regression).

## Evidence that triggered it

S5 (awake stack saved mid-settle, first step after disk
round-trip vs the uninterrupted reference's first step,
identical persistent ground BodyId on both sides):

- Cold-cache restore (format v1 as approved): max first-step
  divergence **2.81 mm** > 2 mm gate. FAIL.
- With this amendment: max first-step divergence
  **0.027 mm** (2.7e-5 m), 74x under the gate. PASS.

The divergence is the warm-start/manifold-persistence loss
the design identified, not a solver defect: restored poses
are bit-equal, and the 10 s / sleep outcomes matched in both
variants.

## What persists

Two new optional WFPH chunk sections (state v3 files only):

- `WarmStart` (type 5): solver warm-cache entries
  `{key u64, normal f64, tangent1 f64, tangent2 f64,
  surface_revision_a u64, surface_revision_b u64}` (48 B),
  in solver cache order (sorted by key; duplicate keys in
  original order, matching find_cached first-match behavior).
- `PersistentPoints` (type 6): manifold persistence points
  (200 B): key, canonical pair ids, sub-shape ids, feature
  id, normal, shape-local anchors, separation, world
  anchors, surface revisions. These are required because
  warm-cache keys are anchor-distinguished: without the
  persistent anchors, fresh narrowphase anchors differ from
  the reference run's and warm entries miss (measured:
  warm-only persistence left divergence unchanged at
  2.81 mm; warm + points gives 0.027 mm).

Partitioning: entries/points belong to the chunk of the
contact pair's first-body home (pair.a, canonical a < b).
Capture is home-only, exactly-once, like bodies. Restore
installs them into the solver cache/persistent-point list
after the chunk's bodies restore successfully; entries whose
contact never rebuilds are dropped by the next cache
rebuild. They are derived solver state: never a substitute
for body records, and body-record validation is unchanged.

## Validation discipline (unchanged error standard)

- Sections are optional for readers without support (skipped
  under the existing unknown-optional rule); readers with
  support validate fully: exact length vs count (checked
  arithmetic before allocation), count bound
  `64 * max(1, bodies) + 4096` per section (dense piles
  reach tens of points per body; the checked section length
  also caps allocation), finite impulses/anchors/separation,
  canonical pair ids (a < b, both valid), state-v3-only
  (presence in a v1/v2 file is a named ParseError).
- `validate_physics_chunk_state` applies the same bounds and
  finiteness checks to in-memory states before restore.
- Corrupt warm data rejects the load under the default
  all-or-nothing policy (no silent drop, no geometry
  substitution). Partial recovery remains explicit opt-in.

## S21 budget amendment

Warm state is resident during capture (vectors) and
serialization (section bytes). The peak budget becomes:

```
Peak <= B_max*640 B + 64 KiB + 32 B*S + W*(48+200)*2
```

where `W` = warm entries + persistent points in the largest
chunk (each entry counted once in capture vectors and once
in the serialized buffer). Measured (P3 evidence):

- Contact-free 64x500 save (W=0): peak 443,859 B vs original
  budget 451,072 B (margin 1.6%, disclosed as thin). Standing
  monitoring rule (008 closing review): any change to
  `PhysicsBodyRecord`, serialized record size, or the
  capture/serialization/hash/contact/bookkeeping paths must
  re-run S21.
- Contact-rich 500-box stacks (W=20,851): peak 5,651,295 B
  vs amended budget 10,793,168 B (48% margin).

Dirty-tracking note: warm entries change only when bodies
move, and body fingerprints cover positions/velocities, so
an awake chunk is dirty whenever its warm state changed; a
sleeping chunk's warm state is static. A kept (unrewritten)
chunk file therefore never carries stale warm state for a
chunk whose bodies are unchanged.

## Compatibility

- Golden files unchanged (empty warm state omits both
  sections; byte-identical output for contact-free states).
- State v1/v2 files load as before (no warm sections;
  migration unchanged).
- Region unload capture uses the same capture path, so
  warm state also survives unload/reload within a session.
