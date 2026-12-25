# WF-M5-008 Physics Persistence & Recovery — Design

Status: DESIGN PHASE — CONDITIONALLY APPROVED at the WF-M5-008
design review 2026-12-09 (`docs/reviews/M5_008_DESIGN_REVIEW.md`):
Q1, Q2, Q3 approved; Q6 approved in principle with a mandatory
commit order; three-phase order approved. Implementation admission
is gated on supplementary review of the Q4/Q5 supplement (§15, §16,
added 2026-12-09). No implementation code is authorized until that
review passes.

Module name (formal, per M4 verdict sequence): **WF-M5-008 Physics
Persistence & Recovery**.

## 1. Goals, non-goals, boundary

### 1.1 Goals

1. **Disk persistence of physics state**: serialize the in-memory
   capture unit (`PhysicsChunkState`, state v3) to disk inside the
   ADR-0006 world save, and load it back, so a saved world resumes
   with its physics state intact — bodies, velocities, sleep state,
   character controller state, region captured states.
2. **Crash-safe, atomic saves**: a crash at any point during a save
   leaves either the complete old save or the complete new save
   loadable — never a torn mix of world and physics data.
3. **Versioned format with explicit migration**: old saves load via
   registered migrations; newer-than-supported formats are rejected
   by name; nothing is silently substituted or fabricated.
4. **Integrity with named corruption handling**: every physics file
   is SHA-256-verified; corruption produces named errors, and an
   explicit opt-in partial-recovery mode reports exactly what was
   dropped.
5. **Quantified restore stability**: the ADR-0012 §11 stack-restore
   gates (first-step displacement ≤2 mm, 10 s displacement ≤1 cm,
   no causeless wake) hold through a real disk round-trip, for
   stacks asleep *and* awake at save time.
6. **Deterministic resume**: loading the same save twice and
   applying the same inputs produces bit-identical trajectories
   (same-build determinism, ADR-0012 §9 boundary unchanged).

### 1.2 Non-goals

- **Observatory presentation and benchmark reporting**: WF-M5-009.
  008 defines and emits save/load metrics (bytes, latency, dirty
  counts, recovery outcomes) that 009 consumes; it does not build
  dashboards.
- **Cook-cache retention policy**: TD-M5-002-01 (cook source
  retention/memory) and TD-M5-002-04 (cook single-job) are re-reviewed
  at 009. 008 defines only the shape-descriptor persistence
  interface (§5.3) those policies will operate on; it does not
  decide cache eviction or cook parallelism.
- **Integrated acceptance**: WF-M5-010.
- **Save-game UX** (slots, autosave policy, cloud sync): host/game
  layer. 008 provides the mechanism and its guarantees.
- **Cross-build / cross-platform save compatibility**: saves are
  same-build artifacts under the ADR-0012 determinism boundary. The
  format is endian-explicit and versioned so a future cross-platform
  effort has a defined starting point, but 008 does not claim
  cross-platform bit-identical resume.
- **Networking replication**: unchanged non-goal (server-authoritative
  route per ADR-0012).

### 1.3 Boundary against WF-M5-001..007 (what 008 may and may not change)

008 is a serialization layer under seams 001–007 already froze. It
changes no physics semantics.

| Module | 008 relationship |
|---|---|
| 001 architecture | Implements ADR-0012 §11 persistence records on disk; record layout changes require an ADR-0012 amendment before code, per ADR consequences |
| 002 shapes | Consumes content-addressed shape identity; persists shape *descriptors* for re-cook (§5.3); no shape-contract change; cook failure on load is a named load failure (no silent substitution, 002 rule) |
| 003 broadphase | No contract change; loaded state enters through registration + generation publish exactly like restored state does today |
| 004 narrowphase | No contract change; manifolds are derived state and are rebuilt, never persisted (§4.2) |
| 005 solver | Sleep state/timers persist (already in records); warm-start cache does **not** persist in format v1 (§4.2 decision); solver settings snapshot persists so resume runs the saved configuration |
| 006 WEFT BODY | Character controller record (v3) persists verbatim; no controller-contract change |
| 007 regions | Capture/restore call points, unload disposition, budget, Quiescent, and Y-rebase contracts are reused unchanged; 008 wires the partition dirty-unload hooks 007 §12 reserved; loaded chunk states enter the captured-state store and restore through 007's restore-on-activation path |
| WORLD teleport | Queued step-boundary teleport commits are transient and are **not** persisted (§7.3); E-004/E-005/E-006 contracts unchanged |
| M4 world persistence (ADR-0006) | Physics files live in the same save directory under the same atomic header commit (§3); world schema v1→v2 migration is additive |

## 2. Current-state audit (what exists, what is missing)

Read-only audit of the tree at design time:

**Exists and is relied on:**

- `PhysicsChunkState` (state v3, `kPhysicsStateVersion = 3`,
  min supported 1): per-chunk persistent body records sorted by
  BodyId — type, double world position, orientation, shape handle,
  material, filter, linear/angular velocity, sleep state + timer,
  declared collider bounds, character flag + interaction policy, and
  the v3 `PhysicsCharacterRecord` (controller config, pending input,
  own/actual/carry velocity, ground state, counters, teleport audit
  state). Records store **world** positions (double), so region
  Y-anchors and render floating origin never enter the format.
- In-memory capture/restore: `capture_chunk_state`,
  `restore_chunk_state` (whole-block validation, explicit v1/v2
  migration, unknown version = `ParseError`), `take_captured_state`,
  the `captured_` store, and 007's restore-on-activation with
  all-or-nothing rollback and the restored-asleep vs dormant-wake
  origin rule. The 007 R9/R14 round-trip tests already prove the
  in-memory path against the ADR-0012 §11 drift bounds.
- Capture-failure contract: 007 defined the blocking seam
  (`FailNextCapture` fault injection returns through the same
  `Status` channel a serializer error will use) — a failed capture
  blocks region unload and, by extension, chunk content release.
- ADR-0006 world save: directory layout, content-named chunk files,
  atomic header replacement (tmp + fsync + rename + dir fsync),
  incremental dirty-chunk saves, all-or-nothing load with per-chunk
  SHA-256 verification, single-chunk save/load, `.tmp` leftovers
  reported never adopted, world salt + never-reused ID counter in
  the header, partition dirty-unload hooks (`is_dirty` /
  `on_before_unload`) already present in `WorldPartition`.
- Content-addressed shapes (002): a shape's identity is its content
  hash; `ShapeHandle` is a runtime registry handle. Terrain bodies
  are derived from chunk `height_grid` at activation with bijective
  ChunkCoord+salt BodyIds (007 P1) and are `persistent=false`.
- M0 `core/serialization`: explicit little-endian binary encoding
  with magic+version headers and CRC-32 (per ADR-0006 context).

**Missing (the 008 work):**

1. No disk serialization of `PhysicsChunkState` at all: capture
   states live only in memory (`captured_`); process exit loses all
   physics state. `physics_types.h` already notes "the ADR-0006
   chunk file section that stores these records lands in WF-M5-008".
2. `ShapeHandle` is meaningless across processes: records must carry
   shape content identity, and load must re-register/re-cook shapes
   and remap handles before any body restore.
3. No physics dirty tracking: `PhysicsWorld` cannot currently answer
   "which chunks' physics state changed since the last save", which
   incremental save requires.
4. No save-point discipline: nothing defines when physics state may
   be captured for disk (step-boundary rule), how a save interleaves
   with queued teleport commits, cooking shapes, or region sync.
5. The partition dirty-unload hooks are not wired to physics:
   today a chunk can unload its content while its physics capture
   has not been persisted (007 §12 defined the ordering contract;
   008 wires it).
6. No corruption/migration surface for physics data: no physics
   file format version, no golden-file migration tests, no partial
   recovery semantics.

## 3. Save layout and atomicity (ADR-0006 extension)

### 3.1 Layout

Physics state extends the ADR-0006 save directory; no new container:

```text
<save>/
  world.wfsave.json                  # header (schema v2: manifest gains physics entries)
  chunks/
    chunk_<cx>_<cz>_<sha8>.json      # world object state (ADR-0006, unchanged)
  physics/
    phys_<cx>_<cz>_<sha8>.wfphys     # per-chunk physics state (content-named)
    phys_header_<sha8>.wfphys        # physics save header (world-level physics state)
```

- The world header manifest entry per chunk gains two optional
  fields: `physics_file` (relative to `<save>/physics/`) and
  `physics_sha256`. Absent fields = chunk has no saved physics
  state (fresh/generation fallback, reported — never an error by
  itself).
- The header gains a `physics` object: `{file, sha256}` naming the
  physics save header file (world-level physics state, §5.2), or
  absent when the save predates physics persistence.
- World schema version bumps 1 → 2. Schema v1 saves load unchanged:
  physics fields absent ⇒ physics starts fresh, `LoadReport.migrated`
  records the upgrade, and the next save writes schema v2. A schema
  version newer than supported is rejected by name (ADR-0006 rule,
  unchanged).

### 3.2 Atomic commit protocol

One commit point covers world + physics data — the ADR-0006 header
replacement. The step order is mandatory (design review Q6):

1. Capture physics state at a step boundary (§7.1, §15.1) for
   every dirty resident chunk plus every captured-store entry
   changed since the last save (§6).
2. Write new/changed physics chunk files and the physics header
   file (content-named; existing files with the same name are
   identical by construction and are not rewritten), then write
   new/changed world chunk files (existing ADR-0006 path).
3. Verify persistence: fsync every written file.
4. Write the new manifest into a temporary header file; fsync the
   temporary header.
5. Atomically replace `world.wfsave.json` (rename). **This rename
   is the single commit point** for the combined world+physics
   save.
6. Persist the directory entry (fsync the save directory).
7. Garbage-collect unreferenced world and physics chunk files.
   Reclamation runs only after step 6 and deletes only files
   referenced by neither the surviving header nor any in-flight
   save transaction; a crash during reclamation leaves orphans,
   never a dangling reference.

Crash analysis: before step 4, the old header references only old
files (new files are unreferenced garbage, collected next save;
`.tmp` leftovers reported, never adopted). After step 4, every file
the new header references was fully written and fsynced in steps
2–3. There is no interleaving in which the header references a
physics file from save N and a world chunk file from save N+1 for
the same chunk commit — both are named by the same header version.
This preserves ADR-0006's crash-safety argument verbatim and extends
it to physics data.

Single-chunk physics save (streaming unload path) mirrors
`save_chunk`: write the chunk's physics file, then atomically
replace the header with that chunk's physics entry updated. A crash
leaves the old or new entry, never a torn one.

### 3.3 What is *not* atomic, stated plainly

- A save is a step-boundary snapshot, not a transactional cut across
  asynchronous shape cooks: a shape still cooking at save time is
  persisted by descriptor (§5.3) and re-cooked on load; its cook
  *progress* is not saved.
- Saves do not span multiple save directories; cross-directory
  consistency (e.g. cloud sync) is a host concern.

## 4. Physics file format

### 4.1 Encoding decision: binary sections

Physics chunk files use the M0 binary serializer discipline
(explicit little-endian, magic + version header, per-section CRC-32),
with the whole-file SHA-256 recorded in the manifest (ADR-0006
integrity rule). Rationale:

- **Exactness**: body records are float/double-dense. Binary encoding
  round-trips IEEE values bit-exactly by construction; JSON text
  round-trip depends on decimal formatting guarantees for every
  field width and is one formatting change away from silent drift —
  unacceptable under the §11 drift gates.
- **Volume**: a dense chunk holds thousands of body records; binary
  sections are compact and parse without a DOM.
- **Inspectability** (ADR-0006's JSON argument) is preserved by a
  `wfphys_dump` tool requirement (§10): any physics file can be
  dumped to JSON for inspection/diff/repair. The dump is a tool
  output, never the storage format.

Rejected alternative — JSON physics sections inside world chunk
files: couples physics writes to world chunk writes (two independent
dirty domains forced into one file rewrite), inflates parse cost,
and inherits the float-formatting risk. Rejected alternative —
SQLite: ADR-0006's reasoning stands; access pattern remains
per-chunk whole-state replace.

### 4.2 What is persisted, what is derived

Persisted (per chunk file):

- Format header: magic `WFPH`, `format_version` (=1), `state_version`
  (record version, currently 3), chunk coord, world salt check value,
  body count, section table.
- Body records: exactly `PhysicsBodyRecord` (state v3), with
  `ShapeHandle` replaced by the shape's content hash (§5.3).
  Persistent bodies homed in the chunk only — the same set
  `capture_chunk_state` returns today.
- Character records: `PhysicsCharacterRecord` verbatim (v3).

Persisted (physics header file, world-level):

- `format_version`, `state_version`, world salt check value.
- `step_index` at capture, fixed-step `dt`, and the applied
  `SolverSettings` snapshot + gravity/configuration needed to resume
  the identical simulation configuration. Resume with different
  settings than saved is a host decision that must be explicit
  (§7.4); the saved snapshot is the default.
- Shape descriptor table (§5.3): content hash → descriptor needed to
  re-register and re-cook every shape referenced by any saved body.
- Counters for observability continuity (steps executed, captures,
  restores) — informational; simulation never reads them.

**Not persisted (derived state, rebuilt on load)** — each exclusion
is a deliberate decision with its acceptance consequence:

- **Contact manifolds**: rebuilt by narrowphase on the first step
  from restored poses (004 contract; manifolds are a published
  step product, never authoritative state).
- **Solver warm-start cache**: not persisted in format v1. The
  ADR-0012 §11 restore bounds (first-step ≤2 mm / ≤0.02 m/s; 10 s
  ≤1 cm / ≤5 mm stack height; no causeless wake) are the acceptance
  contract and were designed to hold from poses+velocities+sleep
  state; 007 R9 already proves them for the in-memory path, which
  also drops the warm cache. If the disk-path stack gates (S4/S5)
  fail for awake-at-save stacks, persisting warm-start impulses
  becomes a format-v2 candidate — decided by evidence, not assumed.
- **Broadphase generations / pair sets**: rebuilt at first publish.
- **Island decomposition**: recomputed globally (007 §6.3 analysis:
  islands are a derived union-find, never stored).
- **Region runtime state** (StaticPending/Active/Quiescent, Y
  anchors, budget deferrals): regions re-derive from residency via
  `sync_regions` after load. Quiescent is a scheduling property and
  is never persisted; a loaded world starts regions Active and
  re-earns quiescence. Y anchors re-derive from chunk content;
  body positions are world doubles, so anchors cannot perturb
  restored state (007 R12 proof carries over).
- **Terrain bodies**: derived from `height_grid` at activation
  (007 P1), `persistent=false`, never captured. Their BodyIds are
  deterministic (ChunkCoord + salt), so a saved character record
  whose `ground_body` is a terrain body rebinds correctly after
  re-derivation — provided the salt matches (§5.4).
- **Queued teleport commits, pending shape-cook jobs, event
  queues**: transient (§7.3).
- **Non-persistent bodies**: excluded by the existing capture rule;
  a save/load cycle destroys them exactly as a region unload does
  (observable, counted — §8).

### 4.3 Versioning and migration

- `format_version` (file layout) and `state_version` (record
  semantics) version independently. Format v1 carries state v3
  records.
- Loader accepts `state_version` in [1, 3] and migrates through the
  existing `restore_chunk_state` migration chain (v1: velocities
  zero/awake/no bounds/not-a-character; v2: character restores
  unattached). The disk layer parses records at their stored version
  into the in-memory record types and lets restore perform semantic
  migration — one migration implementation, not two.
- `format_version` or `state_version` newer than supported ⇒
  `ParseError` naming the found and supported versions. Unknown
  section types are `ParseError` (no skip-unknown forward
  compatibility in v1; a future format version may add it
  deliberately).
- Golden files: the test suite carries committed golden physics
  files for each supported (format, state) version pair; every
  migration is tested against its golden file (S10). Golden files
  are generated once, reviewed, and never regenerated silently —
  a diff in a golden file is a format change requiring review.

## 5. Identity: bodies, shapes, salt

### 5.1 Body identity

BodyIds persist verbatim (records already carry them). The physics
header records the BodyId allocation high-water mark so post-load
registrations never reuse an ID present in the save lineage
(mirroring ADR-0006's never-reused object ID rule). Duplicate BodyId
within a chunk file, or the same BodyId in two chunk files, is a
named load error (`AlreadyExists`/`ParseError` per §9 table) —
restore's whole-block validation already enforces per-chunk
uniqueness; the loader adds the cross-chunk check before any
restore runs.

A body record whose world position homes it in a different chunk
than the file's coord is a named load error (capture guarantees
home-only records; a mismatch means corruption or a hand-edited
file — never silently re-homed).

### 5.2 World-level physics header

One per save (§4.2). Its SHA-256 sits in the world header's
`physics` object, so the atomic commit covers it. A save whose
manifest references physics chunk files but lacks a physics header
(or vice versa) is corrupt by definition ⇒ named load error, except
under explicit partial recovery (§9.2), where the inconsistency is
reported and physics falls back per-chunk.

### 5.3 Shape descriptors

Bodies reference shapes by **content hash** (002 identity), never by
runtime handle. The physics header's descriptor table maps each
referenced content hash to the shape's **canonical source bytes**
(the exact byte string `canonical_shape_bytes` produces and the
content hash is computed over), embedded in the save so every
referenced shape is re-cookable from the save alone. Byte layout,
hash input scope, deduplication, budgets, collision handling, and
cook-version migration are specified in §16 (Q5 supplement). On
load:

1. Parse + validate the descriptor table (hash recomputed from
   descriptor content must equal the table key — mismatch is a named
   error; the table cannot lie about identity).
2. Register every descriptor with the shape registry (deduplication
   by content hash makes already-registered shapes free).
3. Await cook completion for all shapes referenced by chunks being
   restored (bounded wait through the JobSystem; cook is async per
   002). Cook failure/cancellation ⇒ named load failure for the
   affected chunk(s); no substitute geometry, ever (002 rule).
4. Remap record shape hashes → live `ShapeHandle`s during restore
   staging; a record referencing a hash absent from the table is a
   named error.

Heightfield shapes derived from chunk `height_grid` (terrain) are
**not** in the descriptor table: they re-derive from chunk content
at activation (007 P1), and no saved body references them (terrain
bodies are non-persistent). Host-registered heightfield shapes used
by persistent bodies *are* in the table, with their grid data
embedded in the canonical bytes (§16.4); TD-M5-002-01 governs
retention cost, re-reviewed at 009 — 008 reports descriptor byte
cost in `PhysicsSaveReport` and enforces the §16.5 budgets.

### 5.4 Salt

Terrain BodyIds and the reserved registration namespace derive from
the world salt (007 P1 Q6). The world salt already persists in the
ADR-0006 header. Physics files carry a salt check value; loading
physics state into a world whose salt differs is a named error
(`InvalidArgument`), never a silent rebind — character ground
references and reserved-namespace guarantees depend on it.

## 6. Dirty tracking and incremental save

`PhysicsWorld` gains per-chunk physics-dirty tracking. The
mechanism is a **monotonic per-chunk version counter**, not a
boolean flag (design review Q4: an unversioned dirty boolean is
not approved, because it cannot distinguish "dirtied before the
snapshot" from "dirtied after it"). This deliberately differs from
`WorldInstance`'s boolean dirty set, which predates the
concurrent-write-phase save design in §15.

- Each chunk carries `physics_version` (uint64, starts at 1,
  incremented on every physics-state mutation homed in the chunk)
  and `saved_version` (the version last committed to disk, 0 =
  never saved). A chunk is physics-dirty iff
  `physics_version != saved_version`.
- `physics_version` increments when: a persistent body homed in
  the chunk is registered/destroyed; a homed body's pose,
  velocity, sleep state, material, filter, or character state
  changes during a step (any solver/character write-back — one
  increment per chunk per step in which any write-back occurred,
  not per body); a body migrates into or out of it (both chunks
  increment); a teleport commit applies to a homed body; its
  captured state is created, replaced, taken, or restored.
  Captured-store entries carry their own version, incremented on
  create/replace/take; a store entry is save-dirty iff its version
  differs from its saved version.
- Dirty is a *save-optimization* signal only: a clean chunk's saved
  physics file is byte-identical to what a fresh capture would
  produce. The acceptance test (S7) proves this by hashing: save →
  step with no changes in chunk A, changes in chunk B → save → A's
  physics file hash unchanged and not rewritten (mtime + report
  counts), B's rewritten.
- Save writes: resident dirty chunks (fresh capture), plus
  captured-store entries whose version advanced since the last
  save (unload captures), minus chunks whose physics state was
  taken and restored-then-recaptured identically (hash comparison
  decides — content naming makes "unchanged" free to detect).
- On successful save commit, each written chunk's `saved_version`
  is set to the snapshot version captured for it (§15.2) — never
  to the chunk's current version. A chunk mutated after its
  snapshot therefore remains dirty by construction; there is no
  code path that clears dirty state unconditionally (§15.5 proves
  the invariant; S22 tests it).
- Non-resident chunks with no store change keep their manifest
  physics entries untouched — saving never requires loading the
  whole world (ADR-0006 rule).

Memory bound: the captured-state store is the in-memory cache of
unloaded chunks' physics state. 008 does not add disk spilling of
the store in v1; store size is reported in metrics (§10) and its
budget policy is a 009 observatory concern fed by those metrics.
The save path itself streams chunk-by-chunk (capture → serialize →
write → release), so save peak memory is O(largest chunk capture),
not O(world) — derived and bounded in §15.4, measured by S21.

## 7. Save/load sequencing and interleavings

### 7.1 Save points are step boundaries

Physics capture for disk happens only between steps (the same points
where `sync_regions` and `capture_chunk_state` are legal today).
The save API checks the world is not mid-step and not reentrant;
violations return `Unavailable` (nested) / `ShutDown` (after
shutdown), following existing discipline. A save therefore captures
a state that actually existed at a step boundary — never a torn
mid-solve state. Step index in the physics header is the capture
step.

### 7.2 Region sync ordering (007 §12 contract, wired)

Host-sequenced per frame, unchanged from 007: `partition.update()` →
`sync_regions` → partition releases departed content only for chunks
physics reports deactivated or absent. 008 wires the partition
hooks to persistence:

- `is_dirty(coord)`: true when the chunk is world-dirty **or**
  physics-dirty **or** holds an unsaved captured physics state.
- `on_before_unload(coord)`: persists the chunk (world `save_chunk`
  + physics single-chunk save, one header commit). Failure blocks
  the unload: chunk stays resident, failure named in stats/report,
  retried next update. This closes the 007 gap where content could
  release before physics capture persisted.
- Activation load: when `sync_regions` activates a region whose
  chunk has saved physics state and the captured store misses, the
  host-sequenced binding loads that chunk's physics file into the
  store *before* the sync call that activates it (load is staged
  and validated first, §8.2); restore-on-activation then proceeds
  exactly as 007 defined. PhysicsWorld itself never reads disk
  inside `sync_regions` — file IO stays at host-sequenced points,
  keeping step/sync determinism free of IO timing.

### 7.3 Teleport interleave

- Queued step-boundary teleport commits are transient: a save
  captures pre-commit state; the queue is not persisted. After load,
  the teleport service sees no queued commits (its own requests are
  equally transient; a teleport interrupted by save/load must be
  re-issued by the host/game). This is documented behavior, tested
  (S13), and counted in the load report (`teleport_commits_dropped`
  is always 0 by construction — the field exists so the drop is
  observable if the contract ever changes; the *save* report records
  `pending_teleport_commits_at_save` so the host knows a save
  discarded them).
- A commit that applied before the save point persists normally
  (teleported pose/velocity/audit state are ordinary body state).
- Source-region unload blocking (`PendingTeleportCommit`, 007)
  is unaffected: save does not force unload; the block resolves at
  the next step boundary as today.

### 7.4 Configuration on resume

Load applies the saved `dt` + `SolverSettings` snapshot by default
(through the existing staged step-boundary application path, so the
first post-load step already runs the saved configuration). A host
may explicitly override after load; the override is an ordinary
staged settings change, recorded like any other. Loading into a
PhysicsWorld attached to a Simulation clock with a mismatched step
follows the ADR-0012 ownership rule (`AlreadyExists` named failure)
— 008 adds no exception.

### 7.5 Shapes cooking at save time

A body whose shape is still cooking at the save point persists by
descriptor (§5.3); its record is saved normally (the body exists in
the registry with a not-Ready shape today, dormant per 002/007
rules). On load the shape re-cooks; the body participates when Ready,
exactly as if the cook had completed after a region activation.
Save never blocks waiting for cooks.

## 8. Load path

### 8.1 Whole-world load

`load_world` (ADR-0006) remains all-or-nothing for world data.
Physics load composes with it in stages, all-or-nothing as a unit
unless partial recovery is explicitly requested (§9.2):

1. Load world (existing path; any failure aborts everything).
2. Read physics header (if present): verify SHA-256, parse, check
   versions + salt.
3. Read manifest physics entries; verify each file's SHA-256
   before parsing any of them (integrity before interpretation).
4. Parse + validate all physics chunk files into staged records
   (per-file CRC, record validation mirroring restore's whole-block
   validation, cross-chunk BodyId uniqueness, home-chunk match).
5. Register shape descriptors; await cooks for shapes referenced by
   chunks that will restore at initial residency (§5.3).
6. Populate the captured-state store with validated chunk states;
   set BodyId high-water mark, step index, saved configuration.
7. Host runs the normal residency flow (`partition.update()` →
   `sync_regions`): regions activate and restore from the store via
   007's path. Bodies in chunks that never become resident stay in
   the store (and on disk) untouched.

Any failure in stages 2–6 aborts the physics load with a named
error and leaves the constructed PhysicsWorld unmodified (staging
discarded). The world instance from stage 1 is produced only when
the combined load succeeds — a world whose physics failed to load
is not silently delivered as a physics-less world (partial recovery
excepted, §9.2, and always reported).

### 8.2 Single-chunk load (streaming)

`load_chunk_physics(save_dir, coord)` mirrors `load_chunk`:
`NotFound` when the chunk has no saved physics state (caller falls
back to generation — statics derive, no bodies restore). On success
the validated state enters the captured store; restore happens at
activation. SHA/parse/validation failures are named and leave the
store untouched for that chunk.

### 8.3 Restore semantics (inherited, not redefined)

Everything after the store is 007's machinery, unchanged:
restore-on-activation atomicity, restored-asleep vs dormant-wake
origin rule, budget deferral of over-limit restores (whole batch
deferred, state retained), character re-attach atomic with its
body, ground-reference invalidation guards. 008's disk round-trip
must preserve these bit-for-bit at the record level (S1), after
which 007's guarantees apply as already verified.

## 9. Failure semantics and fault injection

### 9.1 Named outcomes

| Failure | Behavior |
|---|---|
| Physics file SHA-256 mismatch | Load aborts named (`ParseError` with file + expected/actual); save on disk untouched; partial recovery may drop the chunk (§9.2) |
| Truncated file / bad magic / CRC mismatch | Named `ParseError` (file, section); same handling as SHA mismatch |
| `format_version`/`state_version` newer than supported | Named `ParseError` (found vs supported); never partial-parse |
| Record validation failure (non-finite, bad enum, oversize bounds) | Named `ParseError`/`InvalidArgument` per restore's existing mapping; whole chunk rejected, nothing registered |
| Duplicate BodyId (in-file or cross-chunk) | Named error; load aborts (or chunk dropped under partial recovery) |
| Body homed in wrong chunk | Named error; chunk rejected |
| Shape hash absent from descriptor table | Named `NotFound`; chunk rejected |
| Descriptor hash mismatch (table lies) | Named `ParseError`; load aborts (identity integrity is not chunk-local) |
| Shape cook failure on load | Named error naming shape hash + cook status; affected chunk(s) not restored; region stays StaticPending if activation was attempted |
| Salt mismatch | Named `InvalidArgument`; load aborts |
| Save: disk write failure / allocation failure mid-save | Save aborts named; header untouched (old save intact); already-written content-named files are unreferenced garbage collected next save; `saved_version`s **not** advanced (§15.6) |
| Save called mid-step / reentrant | `Unavailable`; no partial capture |
| Save after shutdown | `ShutDown` |
| Load into non-empty PhysicsWorld (bodies registered) | Named `AlreadyExists` unless the host explicitly requests merge-load into an empty store region set — v1 defines load-into-fresh-world only; merge-load is a future design question, not a silent behavior |
| Physics header present but manifest physics entries inconsistent | Named `ParseError` (corrupt by definition, §5.2) |

Hard failures (any one blocks 008 VERIFIED): a crash during save
produces an unloadable or mixed save; a corrupted physics file loads
silently or partially without report; restored sleeping stack wakes
without cause or exceeds §11 drift bounds through the disk path;
load registers a body with substituted geometry; a save advances
`saved_version` for a chunk it failed to write, or clears
post-snapshot dirtiness (§15.5); duplicate BodyIds survive
load; non-persistent bodies reappear after load; terrain bodies
persisted as records (double-derivation); a descriptor whose
canonical bytes do not recompute to its key is registered (§16.4).

### 9.2 Partial recovery (explicit opt-in)

`PhysicsLoadOptions::allow_partial_recovery` (default **false**).
When true, per-chunk physics failures (SHA/parse/validation/cook)
drop that chunk's physics state instead of aborting: the chunk
falls back to generation (statics derive from content; no bodies
restore), every drop is listed in `PhysicsLoadReport` with coord +
named error, and counters record dropped bodies. World-level
failures (header corruption, salt mismatch, descriptor-table
integrity) still abort — partial recovery is per-chunk, never
per-identity. Partial recovery never fabricates replacement bodies.

### 9.3 Fault-injection seams

Following the E-004/007 precedent, test-only seams on real code
paths: `set_physics_save_fault_injection` with flags
`FailNextFileWrite`, `FailAfterNFiles(n)` (crash-point simulation:
stop mid-save without header commit), `CorruptNextWrittenFile`
(bit-flip before fsync), `FailNextCookOnLoad`. Crash-safety tests
(S8) additionally kill a child process at instrumented save points
and verify the surviving save loads (old or new, never torn).

## 10. API surface and metrics (009 reservations)

New module: `physics/physics_save.h` (serializer + save/load API),
implemented over the M0 binary serializer; world-side glue in
`world_save` (manifest physics fields, schema v2).

```cpp
struct PhysicsSaveReport {
  std::size_t chunks_written = 0;      // physics files written
  std::size_t chunks_kept = 0;         // unchanged (hash-identical)
  std::size_t bodies_saved = 0;
  std::uint64_t bytes_written = 0;
  std::uint64_t shape_descriptor_bytes = 0;
  std::size_t pending_teleport_commits_at_save = 0;
  std::size_t nonpersistent_bodies_excluded = 0;
  double capture_ms = 0.0, write_ms = 0.0;
};

struct PhysicsLoadReport {
  std::size_t chunks_loaded = 0;       // states placed in store
  std::size_t bodies_loaded = 0;
  std::size_t shapes_registered = 0, shapes_cooked = 0;
  int format_version_found = 0, state_version_found = 0;
  bool migrated = false;
  std::vector<PhysicsChunkDrop> dropped;  // partial recovery only
  std::vector<std::string> tmp_leftovers;
  double parse_ms = 0.0, cook_wait_ms = 0.0;
};

Result<PhysicsSaveReport> save_physics(PhysicsWorld& world,
                                       const std::string& save_dir);
Result<PhysicsSaveReport> save_chunk_physics(PhysicsWorld& world,
                                             const std::string& save_dir,
                                             ChunkCoord coord);
Status load_physics(PhysicsWorld& world, const std::string& save_dir,
                    const PhysicsLoadOptions& options,
                    PhysicsLoadReport* report);
Status load_chunk_physics(PhysicsWorld& world,
                          const std::string& save_dir, ChunkCoord coord);
```

`PhysicsStats` gains a persistence block (saves/loads, bytes,
dirty-chunk count, store entries/bytes, drops by reason) for 009.
`wfphys_dump` tool: physics file → JSON dump (inspection only).

Performance/correctness separation: correctness gates are §11's
S-matrix. Performance is *measured and disclosed* in M5-PERF-005
format (save/load latency P50/P95/P99 on standard scenes: dense257
awake/sleeping, ordinary multi-chunk world; bytes/body; cook-wait
share) and does not gate 008 VERIFIED — real-time performance claims
remain with M5-PERF-005's separate acceptance. Two performance
*correctness-adjacent* bounds do gate: save peak memory O(largest
chunk) (S17, measured) and load never blocks the step loop (load is
host-sequenced outside steps by construction, §7.2).

## 11. Acceptance matrix

All tests automated and deterministic (`[persistence]` tag) plus
full-suite/CTest/clean-build gates. "Reference" means an independent
computation not sharing the production path (uninterrupted-run
trajectories, analytic expectations, byte-level file inspection).

| ID | Scenario | Pass threshold |
|---|---|---|
| S1 | Record round-trip: capture → serialize → parse → restore into fresh world (mixed bodies incl. character, compound, hull, sleeping) | Restored records bit-equal to captured (field-wise, incl. character record + teleport audit); positions/velocities/sleep bit-equal pre-step |
| S2 | Deterministic resume: save mid-simulation → load twice → same scripted inputs 600 steps | State hashes bit-identical between the two loads at 1/2/4/8 workers; load-vs-uninterrupted drift within S4 bounds |
| S3 | Shape identity: bodies referencing primitive/hull/compound/host-heightfield shapes; tampered descriptor table | All shapes re-cook and restore; tampered table (hash mismatch) named-rejected; missing descriptor named `NotFound` |
| S4 | Stack gate, asleep at save: 10-box tower + 5×5 pyramid asleep → save → load → step | First-step displacement ≤2 mm, speed change ≤0.02 m/s; 10 s displacement ≤1 cm, stack height change ≤5 mm; no causeless wake (ADR-0012 §11) |
| S5 | Stack gate, awake at save: tower/pyramid saved mid-settle (awake, nonzero velocities) | Same §11 bounds as S4 vs uninterrupted reference; sleep eventually reached in both runs |
| S6 | Character round-trip: character mid-jump + grounded-on-platform + snow states → save → load | Trajectory deviation ≤1e-4 m vs uninterrupted reference; config/counters/audit restored exactly; ground rebinds (incl. terrain ground body via deterministic ID) |
| S7 | Incremental save: two chunks, change one, save twice | Unchanged chunk physics file hash + mtime untouched, report counts exact; changed chunk rewritten; dirty flags cleared only for written chunks |
| S8 | Crash safety: kill/fault-inject at every save stage (after file writes, before/after header rename, during GC) | Surviving save always loads (old or new); header never references missing/torn files; `.tmp` leftovers reported, never adopted |
| S9 | Corruption injection: bit-flip, truncate, bad magic, CRC break, NaN record, duplicate BodyId, wrong-chunk body, unknown shape hash | Each named-rejected with file+cause; default load aborts all-or-nothing; disk save untouched; zero bodies registered from corrupt chunk |
| S10 | Version migration: golden files (state v1, v2, v3; world schema v1 save) + future-version file | v1/v2 migrate per §4.3 semantics (v1 awake/zero-velocity; v2 character unattached); schema v1 world loads with physics-fresh report; future versions named-rejected |
| S11 | Partial recovery: 3 chunks, corrupt 1; load with and without opt-in | Without: abort named. With: 2 chunks restore, corrupt chunk falls back to generation, report lists coord+error+dropped body count; no fabricated bodies |
| S12 | Cross-region save: stack spanning border, body mid-migration, large multi-region body → save → load | Home-only capture preserved (no double-save); restored pair set exactly-once (missed=0/duplicates=0); migration completes post-load identically to reference |
| S13 | Teleport interleave: (a) save with queued commit, (b) save after commit applied | (a) save report records pending commit; loaded world has pre-commit state, empty queue; (b) teleported pose/velocity/audit persist exactly |
| S14 | Region lifecycle interleave: save with StaticPending region, Quiescent region, budget-deferred region, captured-but-unloaded chunk | Load restores captured store; regions re-derive states via sync; deferred chunk activates after budget raise + load; no state lost vs pre-save reference |
| S15 | Non-persistent & terrain exclusion: non-persistent bodies + derived terrain present at save | Neither appears in physics files (byte-inspection); post-load queries find no non-persistent bodies; terrain re-derives, character ground ref valid |
| S16 | Salt & identity: load with mismatched salt; post-load registration ID allocation | Salt mismatch named-rejected; new BodyIds never collide with loaded IDs (high-water mark honored) |
| S17 | Large-world budget: 64 chunks × 500 bodies synthetic world, save + load | Completes; save peak memory ≤ 2× largest-chunk serialized size + fixed overhead (measured); latency/bytes disclosed in M5-PERF-005 format (disclosure, not a correctness gate) |
| S18 | Streaming path: partition unload with physics-dirty chunk (save blocks unload on injected write failure); reload on re-demand | Failed save ⇒ chunk stays resident, named in stats; successful save ⇒ unload proceeds; re-demand loads physics and restores via activation |
| S19 | Cook-on-load failure: descriptor whose cook fails (degenerate hull source) | Named load failure for affected chunk; no substitute geometry; region StaticPending if activation attempted; other chunks unaffected under partial recovery |
| S20 | Full regression: entire suite + CTest + clean build zero warnings; 001–007 matrices re-run unchanged (incl. R4 thin-margin regression) | All pass; no earlier acceptance threshold weakened |
| S21 | Save peak memory: S17 world (64 chunks × 500 bodies) saved with allocator accounting (§15.4) | Measured save-phase peak ≤ B_max × 640 B + 128 KiB (B_max = persistent bodies in largest dirty chunk); peak independent of chunk count (64-chunk peak ≤ 2-chunk peak + 5%) |
| S22 | Post-snapshot dirty protection: fault-injection hook pauses the write phase after chunk A's snapshot; mutate A (step + teleport commit + migration); release write; commit; save again; load | After commit, A is still dirty (`physics_version > saved_version`); second save rewrites A; loaded state equals the post-snapshot mutation, never the snapshot |
| S23 | Cancel/fail/retry: cancel mid-write-phase; injected write failure mid-save; then retry to success | Old save loads after cancel/failure; dirty versions unchanged; snapshot allocations return to baseline (no leak); retry succeeds and reuses already-written content-named files (report counts prove no rewrite) |
| S24 | Descriptor round-trip per kind (§16): primitive/hull (registered from unsorted, duplicated points)/mesh/host-heightfield/compound shapes → save → load into fresh world | Recooked geometry bit-equal to pre-save cooked geometry (hull vertices/faces, BVH node layout, bounds, mass properties); descriptor table hash recomputation matches every key |
| S25 | Descriptor budgets (§16.5): save a world whose descriptor table exceeds per-descriptor / per-chunk / whole-save caps; load a hand-crafted over-budget table | Save aborts named `CapacityExceeded` with the exceeded budget identified, dirty state preserved, old save intact; load rejects over-budget table named `ParseError` before any registration |
| S26 | Cook-version migration (§16.6): golden save written at cook_version N−1; hand-crafted save at N+1 | N−1 loads: shapes recooked at current version, `PhysicsLoadReport` lists migrated shapes with from/to versions, S4 stack bounds hold; N+1 named-rejected before registration |

## 12. Implementation plan (post-approval)

Phases, each independently test-gated and separately reviewable:

- **P1 — Format & serializer**: binary format v1, record
  serialize/parse with validation, shape descriptor table +
  re-cook/remap, golden files, `wfphys_dump`. Tests S1, S3, S9
  (parse-level), S10 (record migration).
- **P2 — Save/load integration**: world schema v2 + manifest physics
  entries, atomic commit protocol, dirty tracking + incremental
  save, whole-world and single-chunk load, partition hook wiring,
  configuration resume. Tests S2, S6, S7, S8, S12–S16, S18.
- **P3 — Hardening & gates**: stack gates S4/S5, partial recovery
  S11, cook-failure S19, large-world S17 + performance disclosure,
  fault-injection suite completion, joint regression S20.

## 13. Risks and open questions for the design review

1. **Warm-start cache exclusion (§4.2)**: format v1 does not persist
   solver warm-start impulses; S5 (awake-at-save stack) is the gate
   that could refute this. Recommendation: accept the exclusion with
   S5 as the evidence point; if S5 fails, warm-cache persistence
   becomes a format-v2 amendment, not a threshold relaxation.
2. **Binary vs JSON (§4.1)**: binary chosen for exactness/volume,
   with `wfphys_dump` for inspectability. Alternative — JSON physics
   sections — trades exactness risk for direct inspectability.
   Recommendation: binary + dump tool.
3. **Load-into-fresh-world only (§9.1)**: merge-load (physics load
   into a world with live bodies) is undefined in v1 and named-
   rejected. Recommendation: accept; merge-load semantics (ID
   remapping, region merge) deserve their own design if a host
   needs them.
4. **Captured-store memory (§6)**: the store is RAM-resident in v1;
   disk is written at save points. A world with very many unloaded
   physics chunks grows the store unboundedly within a session.
   Recommendation: accept for 008 with metrics (§10); eviction/
   spilling policy decided at 009 with data. (Design review Q4:
   save-transaction snapshot memory, cancellation, and dirty-state
   versioning are specified in §15; the store's own budget policy
   remains a 009 decision.)
5. **Shape descriptor byte cost (§5.3, §16)**: hull/heightfield/
   mesh source data in the descriptor table can dominate save
   size; TD-M5-002-01 (retention) re-reviews at 009. 008 embeds
   canonical source bytes under explicit budgets (§16.5) and
   reports bytes; compression is a format-v2 candidate if S17
   data demands it.
6. **Physics header vs per-chunk headers**: world-level physics
   state (settings, descriptors, high-water mark) lives in one
   header file referenced by the world header. Alternative —
   replicate settings per chunk file — avoids a second file but
   invites inconsistency. Recommendation: single physics header
   under the same atomic commit.

## 14. Interface reservations for 009 and 010

**009 (observatory):** 008 emits `PhysicsSaveReport`/
`PhysicsLoadReport` fields and the `PhysicsStats` persistence block
(§10): save/load counts, bytes written/read, dirty-chunk counts,
store entries/bytes, cook-wait share, drops by reason, migration
events. TD-M5-002-01/04 re-review consumes descriptor byte costs and
cook-on-load latency from these metrics. 008 builds no presentation.

**010 (integrated acceptance):** 008's S-matrix is written to compose
with the 010 end-to-end scenarios (multi-chunk world, save → process
restart → resume → Shipping run). The save/load APIs are host-
sequenced and Shipping-safe (no editor-only paths); 010 inherits the
crash-safety and determinism guarantees as testable preconditions.

## 15. Q4 supplement — snapshot consistency, streaming write, dirty versioning

This section answers design-review Q4 (`docs/reviews/
M5_008_DESIGN_REVIEW.md`). It refines §3.2 step 1, §6, and §7.1;
where this section is more specific, it governs.

### 15.1 Two-phase save transaction

A save is one transaction with two phases:

- **Capture phase** (synchronous, at a step boundary). The save
  API first verifies the §7.1 legality conditions (not mid-step,
  not reentrant, not shut down). It records
  `snapshot_step = step_index`, then captures every dirty resident
  chunk and every dirty captured-store entry (§6) into immutable
  snapshots (§15.2). No simulation step runs during the capture
  phase: the host-sequenced call happens between steps, exactly
  where `capture_chunk_state` is legal today, so every snapshot
  describes the same step boundary. The capture phase is the only
  part of a save that pauses simulation; its cost is bounded by
  total dirty capture size and is reported as
  `PhysicsSaveReport::capture_ms`.
- **Write phase** (may overlap simulation). Snapshots are
  serialized and written chunk-by-chunk (§15.3), followed by the
  §3.2 commit steps 3–7. The host may resume stepping as soon as
  the capture phase returns; the write phase reads only immutable
  snapshots, never live body state, so concurrent steps cannot
  tear a file. Whether the write phase runs on the calling thread
  or a worker is an implementation choice behind the same API;
  the guarantees below hold either way.

Consistency claim: every physics file in one save derives from
snapshots taken at the single step boundary `snapshot_step`. A
save is therefore a state that actually existed — never a mix of
chunk states from different steps. (The world-object side of the
same save follows ADR-0006's existing discipline; §3.2's single
header commit binds the two.)

### 15.2 Snapshots: data structure, immutability, lifetime

```cpp
struct PhysicsSaveSnapshot {
  world::ChunkCoord coord;
  std::uint64_t snapshot_version;  // chunk physics_version at capture
  std::shared_ptr<const PhysicsChunkState> state;  // immutable
};
```

- `PhysicsChunkState` is already a pure value type (records hold
  values and content hashes, never pointers into live bodies;
  `capture_locked` copies out of the body table). A snapshot is
  that value wrapped in `shared_ptr<const …>`: after capture,
  nothing can mutate it, and the write phase holds the only
  references.
- Captured-store entries are snapshotted the same way: the store
  entry's state is shared (not copied) into the snapshot when the
  store adopts shared ownership, or copied once at capture when
  it does not; either way the snapshot's `snapshot_version` is the
  store entry's version at capture. A later unload-capture
  replacing the store entry bumps the entry version and cannot
  mutate the snapshot.
- Lifetime: a snapshot lives from capture until its chunk file is
  written and fsynced, or until the transaction aborts. The write
  pipeline holds **at most one** chunk snapshot at a time (§15.3):
  snapshots are captured lazily in chunk order during the capture
  phase into a bounded queue of depth 1 by default (capture chunk
  → hand to writer → capture next), so capture-phase memory is
  also O(largest chunk), not O(dirty world). The depth-1 queue
  preserves the single-step-boundary claim because capture of all
  chunks still completes before any step runs: the queue handoff
  is inside the capture phase's no-step window; the writer's
  *serialization* of chunk *k* may proceed while chunk *k+1* is
  captured, but no simulation step interleaves. (If a future
  implementation wants deeper pipelining, the bound in §15.4
  scales by the queue depth and must be re-derived.)
- On every exit path — success, named failure, cancellation —
  all snapshots are released before `save_physics` returns.
  S23 verifies allocation counts return to baseline.

### 15.3 Streaming write pipeline

Per chunk, in deterministic `ChunkCoord` order:

1. Serialize the snapshot through a buffered writer with a fixed
   64 KiB buffer: file header, then body records one at a time,
   then character records. No whole-file byte vector is built.
   Per-section CRC-32 and the whole-file SHA-256 are updated
   incrementally over the same bytes as they are written.
2. The content-named file name needs the SHA-256, which is known
   only after the last byte: write to `<save>/physics/.tmp_<n>`,
   fsync, then rename to `phys_<cx>_<cz>_<sha8>.wfphys`. If a
   file with the final name already exists, its content is
   identical by construction (same hash): the temp file is
   deleted instead and the chunk counts as kept, not written.
   `.tmp` files are never referenced by any header and are
   reported as leftovers if a crash strands them (ADR-0006 rule).
3. Release the snapshot; proceed to the next chunk.

The physics header file (settings, descriptor table §16) is
written the same way, after all chunk files: its descriptor table
is assembled from the union of shape hashes referenced by the
snapshots (collected during capture as a hash set — 32 B per
distinct shape, bounded by §16.5's whole-save budget), then
streamed entry-by-entry from registry-retained canonical bytes
(§16.4), never materializing the whole table in memory.

### 15.4 Peak-memory bound (derivation)

Serialized record sizes (format v1 field layout, §4.2 fields at
their stored widths):

| Record | Bytes |
|---|---|
| Body record, no character state | 176 (16 id + 4 type + 24 position + 16 orientation + 32 shape hash + 16 material + 8 filter + 12 + 12 velocities + 1 sleeping + 7 pad + 8 sleep timer + 12 bounds + 1 character + 1 policy-present + 14 policy/pad) |
| Character record (when present) | ≤ 416 |
| Body record worst case | ≤ 592 |

The in-memory `PhysicsBodyRecord` is the same fields at C++ layout
widths; its size is bounded by 640 B per body including the
optional character record's inline storage (the implementation
must `static_assert` the bound or the S21 measurement is
meaningless). A chunk snapshot therefore occupies at most
`B × 640 B`, where `B` is the number of persistent bodies homed
in the chunk.

Save-transaction peak memory:

```text
Peak ≤ B_max × 640 B        (one snapshot, §15.2 depth-1 queue)
     + 64 KiB               (write buffer)
     + 32 B × S             (referenced-shape hash set, S distinct shapes)
     + O(1)                 (manifest staging, report vectors)
```

`S` is bounded by the §16.5 whole-save descriptor budget
(256 MiB of descriptor bytes implies at most ~8.4 M hash entries
in the pathological limit; in practice `S` ≤ total saved bodies,
and the hash set is absorbed into the 128 KiB fixed term of the
S21 bound by capping the set's contribution: the implementation
collects hashes per chunk and merges them into the header staging
set, whose size is reported; S21's world keeps `S` small and the
bound is stated with the `32 B × S` term explicit).

With the 007 region budget `max_bodies_per_region = N` configured,
`B_max ≤ N`, so **Peak ≤ N × 640 B + 64 KiB + 32 B × S**. At the
recommended default cap N = 8192: Peak ≤ ~5.3 MB + 32 B × S.
Without a configured cap the bound is still O(largest chunk
capture) — the formula, not a constant, is the guarantee; S21
measures against the formula. The captured-state store's own
resident size is pre-existing session state, not save-transaction
allocation, and is excluded from the peak (reported separately,
§10).

### 15.5 Dirty-version protection (correctness argument)

Invariant: **a chunk's on-disk state is current iff
`saved_version == physics_version`.** The save transaction
maintains it as follows:

1. Capture reads `snapshot_version = physics_version` at the
   step boundary and captures exactly the state of that version
   (no step runs during capture, §15.1, so version and state
   cannot diverge mid-capture).
2. The write phase may overlap steps. Any mutation after capture
   increments `physics_version` (§6), making
   `physics_version > snapshot_version`.
3. Commit (§3.2 step 5) is the only point where `saved_version`
   changes, and it changes to `snapshot_version` — the version
   whose bytes are now on disk — never to the live
   `physics_version`.
4. Therefore after commit, dirty ⟺ `physics_version !=
   snapshot_version` ⟺ the chunk mutated after its snapshot.
   Post-snapshot mutations are dirty by construction; no
   unconditional clear exists to lose them. A failed or cancelled
   transaction never reaches step 3, so `saved_version` is
   untouched and every chunk keeps its pre-save dirtiness.

The same argument applies to captured-store entries with their
entry versions. Version counters are uint64 and never wrap in
practice (one increment per chunk per mutating step; 2^64 steps
is unreachable); the implementation treats counter overflow as
`Internal` rather than wrapping silently.

Interleavings with region lifecycle during the write phase:

- **Region unload** of a chunk whose snapshot is in flight: the
  unload capture creates/replaces the store entry and bumps its
  version. The in-flight save still commits the older snapshot
  (a valid step-boundary state); the store entry's newer version
  keeps the chunk dirty for the next save. No state is lost; the
  save simply does not include post-snapshot changes, which is
  the definition of a snapshot.
- **Single-chunk save** (`save_chunk_physics`, the
  `on_before_unload` path) during a whole-world save's write
  phase: save transactions are mutually exclusive. The
  single-chunk save returns `Unavailable`; §7.2's unload blocking
  keeps the chunk resident and retries on the next partition
  update. Two transactions never interleave header commits.
- **Restore-on-activation** during the write phase mutates live
  state and bumps versions; snapshots are unaffected (§15.2).

### 15.6 Cancel, failure, retry, resource release

- **Cancellation**: `save_physics` accepts a cooperative
  cancellation token (host-owned atomic flag), checked between
  chunks and between record batches within a chunk. On cancel:
  the transaction aborts before the §3.2 commit point; the old
  save is untouched; `saved_version`s are unchanged; snapshots
  are released; already-written content-named files remain as
  unreferenced garbage (collected by the next successful save's
  step 7, or immediately if the host requests cleanup — either
  way they are never referenced by the surviving header). The
  result is `Unavailable` naming cancellation, with a partial
  `PhysicsSaveReport` (chunks written so far) so the host can see
  how far the save got.
- **Failure** (write error, allocation failure, disk full): same
  abort shape as cancel, with the named error from §9.1. A chunk
  file torn by a crash mid-write is a `.tmp` file (§15.3) and is
  never adopted.
- **Retry**: a retry is a fresh transaction. Content-named files
  written by the failed attempt are reused by hash (§15.3 step
  2), so retry cost is proportional to what changed since.
  Versions were never advanced by the failed attempt, so the
  retry captures the same dirty set (plus any mutations since).
  Retry is idempotent: any number of failed attempts followed by
  one success produce exactly the save a single successful
  attempt at the final snapshot would have produced.
- **Resource release**: snapshots (§15.2), temp files (deleted on
  abort paths that run to completion; stranded only by process
  death, where they are reported leftovers), file handles, and
  the transaction lock are all released before return on every
  path. S23 covers cancel + failure + retry with allocation
  accounting.

## 16. Q5 supplement — shape descriptors: layout, identity, budgets

This section answers design-review Q5. It specifies the
descriptor table §5.3 introduced. The governing fact, verified
against the 002 implementation: a shape's content hash is
`SHA-256(canonical_shape_bytes(desc))`, and the canonical bytes
are a complete, deterministic serialization of the shape source.
The descriptor therefore stores **the canonical bytes themselves**
— the hash input is the recovery data, so identity and geometry
can never disagree about what was saved.

### 16.1 Descriptor entry layout

The descriptor table is one section of the physics header file
(§4.2). Entries are sorted by content hash (deterministic file
bytes for identical saves). Each entry:

| Field | Bytes | Meaning |
|---|---|---|
| `content_hash` | 32 | SHA-256 of `canonical_bytes`; must recompute equal on load |
| `cook_version_at_save` | 4 (u32) | `kCollisionCookVersion` of the saving build |
| `flags` | 4 (u32) | bit 0: geometry embedded (always 1 in format v1); other bits reserved, must be 0 |
| `canonical_length` | 4 (u32) | length of `canonical_bytes`; checked against §16.5 budgets and remaining section bytes before allocation |
| `canonical_bytes` | `canonical_length` | verbatim `canonical_shape_bytes` output |

Entry overhead is 44 B. Duplicate `content_hash` keys in one
table are a `ParseError` (a conforming writer emits each shape
once, §16.3).

### 16.2 Canonical byte layout and hash input scope

Canonical bytes (existing 002 format, little-endian throughout,
f32 values as IEEE bit patterns with −0.0 normalized to +0.0):

| Bytes | Field |
|---|---|
| 4 | magic `WFSH` |
| 4 | `kind` (u32) |
| 12 | `scale` (3 × f32) |
| kind-specific | see below |

| Kind | Kind-specific bytes | Total canonical size |
|---|---|---|
| Sphere | `radius` f32 (4) | 24 |
| Box | `half_extents` 3 × f32 (12) | 32 |
| Capsule | `radius` f32 + `half_height` f32 (8) | 28 |
| Plane | `plane_normal` 3 × f32 + `plane_offset` f32 (16) | 32 |
| ConvexHull | u32 point count N + N × 12 (points sorted lexicographically, exact duplicates removed) | 24 + 12N, N ≤ 65 536 ⇒ ≤ 786 456 |
| TriangleMesh | u32 vertex count V + V × 12 + u32 triangle count T + T × 12 + u8 `dynamic_mesh` | 29 + 12V + 12T, V,T ≤ 2^20 ⇒ ≤ 25 165 853 |
| HeightField | u32 `grid_nx` + u32 `grid_nz` + f32 `cell_size` + nx·nz × f32 heights | 32 + 4·nx·nz, nx·nz ≤ 2^20 ⇒ ≤ 4 194 336 |
| Compound | u32 child count C + Σ (u32 child byte length + child canonical bytes + child position 12 + child orientation 16) | 24 + Σ (child + 32), C ≤ 256, children non-compound |

**Hash input scope** — the SHA-256 covers exactly the canonical
bytes above. In scope: shape kind; scale (baked at cook, so it
affects geometry); every geometry field of the kind; the mesh
`dynamic_mesh` flag (result-affecting: it changes registration
legality). Units are meters in shape-local space, Y-up, as f32
bit patterns — the hash is over the bit patterns, so two sources
differing only in −0.0 vs +0.0 hash identically (normalization),
and any other bit difference changes identity. Out of scope
(deliberately): cook version (carried beside the hash in the
handle and in the entry, §16.6 — versioning identity separately
from content is the 002 contract); BVH builder choice, mass
properties, bounds (all derived at cook); registry state.

The parser for canonical bytes (new in 008 P1) must bounds-check
every count against both the remaining bytes and the 002 input
caps (`kMaxHullInputPoints`, `kMaxMeshVertices`,
`kMaxMeshTriangles`, `kMaxHeightFieldCells`,
`kMaxCompoundChildren`) before allocating, and re-run
`validate_shape_desc` on the parsed descriptor. Truncation,
count overflow, non-finite values, or a `dynamic_mesh=1` mesh
(never registrable, so never legitimately saved) are `ParseError`.

**Cook-input normalization rule** (required for bit-identical
recook): canonical bytes store hull points sorted and
deduplicated, while a host may register a hull from unsorted
points. To make "recook from canonical bytes" produce
bit-identical cooked geometry to the original cook, shape
registration normalizes the descriptor before cooking (hull
points sorted + deduplicated, −0.0 → +0.0) — i.e. the registry
cooks exactly the canonical form. This is a same-build
determinism requirement, verified by S24 (unsorted registration →
save → load → cooked hull vertices/faces bit-equal). It changes
no 002 contract: identity was already canonical; cooking now
consumes the same canonical input identity is computed from.

### 16.3 Deduplication and cross-chunk sharing

- One table entry per distinct content hash per save, regardless
  of how many bodies or chunks reference it. Bodies reference
  shapes by hash (§5.3); cross-chunk sharing is therefore free
  and total: a shape used in 64 chunks is stored once.
- Compound children are embedded by value inside the compound's
  canonical bytes (existing canonical form). A child shape gets
  its own table entry only if some body references the child
  directly; the compound's recook cooks children from the
  embedded bytes. Child hashes are derivable from the embedded
  bytes and are not stored separately.
- At save time the table is the union of hashes referenced by
  saved body records (collected during capture, §15.3) — shapes
  registered but unreferenced by any saved body are not persisted.
- On load, registering an already-registered hash is a registry
  dedup hit (no recook), per 002. The load path additionally
  full-byte-compares the table's canonical bytes against the
  registry's retained canonical bytes for that hash (§16.4
  collision defense) before treating it as the same shape.

### 16.4 Geometry data source; collision and corruption handling

- **Source**: format v1 descriptors are self-contained — the
  canonical bytes *are* the raw geometry source (hull points,
  mesh vertices/triangles, heightfield grid are all in the byte
  string). A save never depends on external asset files to
  recover its shapes. An entry with flags bit 0 clear (geometry
  not embedded) is a `ParseError` in format v1; asset-referenced
  descriptors are a possible format-v2 extension requiring their
  own design (missing-asset semantics would need the named-
  rejection treatment §9 gives every other absence).
- **Hash verification**: on load, SHA-256 of each entry's
  canonical bytes must equal its `content_hash` key, verified
  before any registration. Mismatch ⇒ `ParseError` aborting the
  load (identity integrity is world-level, §9.2: partial recovery
  does not apply).
- **Collision defense**: SHA-256 collision is treated as
  cryptographically negligible but never as a correctness proof.
  Two distinct canonical byte strings under one key (duplicate
  key, §16.1) ⇒ `ParseError`. A table entry whose hash matches a
  shape already in the registry but whose canonical bytes differ
  from the registry's retained bytes ⇒ `ParseError` naming the
  hash; the load never silently reuses the resident geometry for
  a different byte string. Within one load, byte equality — not
  hash equality alone — is what makes two descriptors the same
  shape.
- **Corruption**: section CRC-32 + whole-file SHA-256 (§4.1)
  catch storage corruption before parsing; the per-entry hash
  check catches a table that is internally consistent at the
  file level but lies about identity (e.g. hand-edited). A body
  record referencing a hash absent from the table is `NotFound`
  (§5.3) — never a substitute shape.

### 16.5 Byte budgets

Format v1 budgets (enforced at save with named `CapacityExceeded`
identifying the exceeded budget; enforced at load as `ParseError`
— a conforming writer never produces an over-budget table):

| Budget | Limit | Derivation |
|---|---|---|
| Single descriptor (canonical bytes) | 32 MiB | Covers the largest legal single shape (max mesh 25 165 853 B ≈ 24 MiB) with headroom; a compound embedding many large children can exceed it and is rejected by name rather than written unbounded |
| Referenced descriptors per chunk | 64 MiB | Sum of canonical bytes of distinct shapes referenced by one chunk's saved bodies |
| Whole-save descriptor table | 256 MiB | Sum over all entries including 44 B entry overhead |

The budgets are format limits, not quality judgments: exceeding
one at save aborts the save with dirty state preserved (§15.6),
and the host's remedy is fewer/smaller distinct shapes (or a
future format version with compression — §13 item 5). Actual
usage is reported in `PhysicsSaveReport::shape_descriptor_bytes`
and per-budget headroom in the persistence stats (§10) for 009.
S25 tests all three budgets in both directions.

### 16.6 Cook-version migration and cook-failure semantics

- `cook_version_at_save == kCollisionCookVersion`: register and
  cook normally.
- **Older**: the descriptor's canonical bytes are parsed and
  registered at the *current* cook version (the 002 recook
  semantics: source retained, geometry rebuilt by the current
  cooker). Cooked output may differ from the saving build's —
  accepted because saves are same-build artifacts (§1.2); the
  migration is reported per shape in `PhysicsLoadReport`
  (`migrated` plus from/to versions), and the §11 drift gates
  (S4/S5) are acceptance-tested on same-version loads. S26
  verifies an N−1 golden save loads with correct reporting and
  S4 bounds intact.
- **Newer** than supported: `ParseError` naming found vs
  supported versions, before any registration (never partial-
  parse, §4.3 rule applied to cook versions).
- **Cook failure on load** (degenerate hull source, extent cap,
  cancellation): the default restore transaction **fails** for
  every chunk referencing the shape — named error with shape hash
  and cook status (§5.3 step 3, S19). No substitute geometry is
  ever registered. Under explicit partial recovery (§9.2) the
  affected chunks are dropped and reported; the shape itself is
  not partially registered. A cook failure is never converted
  into a successful load with different geometry, under any
  option.
