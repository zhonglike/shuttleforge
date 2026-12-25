# ADR-0006: Persistence and Serialization

Status: ACCEPTED (M4, WF-M4-003) — supersedes the M0 PROPOSED draft
Date: 2026-12-08 (proposed 2026-12-08 at M0; decided at M4)

## Context

M0 provides `core/serialization`: explicit little-endian binary encoding,
magic+version headers and CRC-32 integrity. That covers config-adjacent
data, test fixtures and early save prototypes.

World persistence (M4: chunk state, world saves, crash recovery, version
migration) needs indexed, transactional storage. Candidates considered
at M0:

- **SQLite** (public domain): embedded, transactional, battle-tested;
  natural fit for chunk/world state with WAL crash recovery.
- Custom chunk files on the M0 serializer: full control, but re-implements
  transactions and indexing.
- LMDB (OpenLDAP license): fast KV store; fewer query features.

The M0 draft required benchmarking SQLite against custom chunk files on
chunk save/load and crash-recovery criteria before adoption.

## Decision: custom per-chunk files with a manifest header

World saves are a directory:

```text
<save>/
  world.wfsave.json                  # header: identity, time, chunk manifest
  chunks/
    chunk_<cx>_<cz>_<sha8>.json      # per-chunk object state (content-named)
```

- The header carries `format`, `schema_version`, world name/seed/salt,
  the never-reused ID counter, the full WEFT TIME snapshot, and a chunk
  manifest: `{cx, cz, file, sha256, object_count}` per chunk.
- Chunk files hold only that chunk's persistent object state (stable
  ID, world position, flags, generic key/value runtime state). Static
  authored data is never duplicated into saves; assets are referenced
  by ADR-0009 content-addressed IDs in chunk content manifests (M4-004).
- Chunk file names embed the first 8 hex of their SHA-256. A save
  writes new/changed chunk files first, then atomically replaces the
  header (`fs::write_text_file_atomic`: tmp + fsync + rename + dir
  fsync), then garbage-collects unreferenced chunk files. A crash at
  any point leaves either the old header with its old chunk files or
  the new header with all its chunk files — never a torn mix.
- **Incremental saves**: only dirty chunks (tracked by WorldInstance)
  are rewritten; untouched chunks keep their files byte-for-byte.
  Chunks present in the manifest but not resident in the instance keep
  their entries untouched — saving never requires loading the whole
  world, and unloaded chunks retain their persistent state.
- **All-or-nothing load**: header parse, schema-version check
  (newer-than-supported rejected by name; older versions run registered
  migrations), per-chunk SHA-256 verification, duplicate-ID and
  finiteness validation. Any failure aborts the load with a named
  error; no partial world is produced. `.tmp` leftovers from
  interrupted saves are reported, never adopted.
- **Single-chunk save/load** (`save_chunk` / `load_chunk`) supports
  streaming: a dirty chunk is persisted before unload and restored on
  load without touching the rest of the save.

### Why not SQLite

The dominant access pattern is per-chunk whole-state replace and
per-chunk load during streaming, plus whole-manifest reads at world
open. That maps directly onto files; SQLite's strengths (ad-hoc
queries, multi-row transactions across tables) buy little here, while
costing a large vendored dependency (~250k-line amalgamation), a SQL
schema/migration surface, and opaque binary saves that are harder to
inspect, diff, and repair by hand. The transactional guarantee SQLite
would provide is reproduced by content-named chunk files + atomic
header replacement. Measured basis (M4 phase 1 tests, lavapipe VM):
per-chunk save/load of test chunks completes in single-digit
milliseconds, and incremental saves rewrite only dirty chunks — the
criteria the M0 draft set (chunk save/load latency, crash recovery)
are met without the dependency. If a future milestone needs
cross-chunk queries (e.g. global object search in saves), this ADR can
be revisited with the manifest as the migration source.

### Relationship to ADR-0009

ADR-0009 covers *editor scene documents* (authoring data). This ADR
covers *runtime world state*. The two formats are deliberately
separate; games never load `.wfscene` files, and editors never load
world saves as documents. Both share the same discipline: versioned
JSON, 128-bit never-reused IDs, content-addressed assets, atomic
writes, named errors, no silent substitution.

## Consequences

- `weftforge_world` gains `world_save` (header/chunk IO, SHA-256,
  migration chain). JSON via vendored nlohmann/json behind the world
  library's private include, same adapter discipline as M2/M3.
- The ID counter and salt persist in the header, so object identity is
  stable across save/load and IDs are never reused in a save lineage.
- M5 physics state extends the per-object key/value state and the
  schema migration chain; it does not need a new container.
