# ADR-0009: Scene Persistence Format

Status: ACCEPTED (M3, WF-M3-002)
Date: 2026-12-08

## Context

The editor needs scene save/reopen that survives crashes, format
evolution, missing resources, and city-scale projects (verdict #3:
"must not force all building, texture and mesh data into one giant scene
file"). ADR-0006 (PROPOSED) covers M4 runtime world persistence
(SQLite vs custom chunk files) and stays open for that decision; this
ADR covers *editor scene documents*, which are authoring data, not
runtime world state. The two formats are deliberately separate: games
load cooked runtime data, editors load documents.

## Decision: versioned scene document + asset manifest + binary resources

A project directory contains:

```text
project/
  project.wfproj            # project manifest (JSON)
  assets.manifest.json      # asset identity table (JSON)
  scenes/
    <scene-name>.wfscene    # scene document (JSON)
  assets/                   # source asset files (glb, png, ...)
  cooked/                   # derived binary resources (later milestones)
```

### Scene document (`.wfscene`, JSON)

```json
{
  "format": "weftforge-scene",
  "schema_version": 1,
  "scene_id": "9f2c…(32 hex)",
  "name": "harbor",
  "id_salt": "…(16 hex)",
  "next_id_counter": 1042,
  "objects": [
    {
      "id": "…(32 hex)",
      "name": "Warehouse",
      "parent": "…(32 hex) | null",
      "transform": {"position": [x,y,z], "rotation": [x,y,z,w], "scale": [x,y,z]},
      "hidden": false,
      "locked": false,
      "components": {
        "mesh":     {"asset": "…(asset id 32 hex)"},
        "material": {"asset": "…", "base_color": [r,g,b,a],
                     "metallic": 0.0, "roughness": 1.0, "emissive": [r,g,b]},
        "camera":   {"fov_y_degrees": 45.0, "near": 0.05, "far": 200.0}
      }
    }
  ],
  "lights": {"directional": {...}, "point": {...}}
}
```

Rules:

- The document stores references and parameters only — never vertex
  data, texture pixels, RHI handles, or Vulkan handles.
- Unknown fields are preserved on load/save round-trips within the same
  schema version (forward-compatible editing by newer tools is rejected
  by version check, see below; unknown-field preservation protects
  against data loss when the same version re-saves).
- Floats serialize with enough precision to round-trip exactly
  (shortest-round-trip formatting); load/save equality is tested
  field-by-field.

### Stable identity

- Every object and asset has a 128-bit ID rendered as 32 lowercase hex
  chars. Object IDs are `salt || counter`: a per-document random 64-bit
  salt (generated at document creation, stored in the document) and a
  monotonic 64-bit counter. `next_id_counter` is persisted, so IDs are
  **never reused**, even after deletion or undo of a creation.
- Asset IDs are content-derived at import: SHA-256 of the file bytes,
  truncated to 128 bits, with the full hash stored in the manifest.
  Re-importing identical content yields the same asset ID (dedupe);
  different content under the same path yields a new ID and a manifest
  update, never a silent identity swap.
- Collision handling: object ID generation checks the live ID set and
  advances the counter on collision (paranoia against hand-edited
  files); load validates global uniqueness and rejects duplicates with
  a named error listing the offending ID.

### Asset manifest (`assets.manifest.json`)

Maps asset ID -> {relative path, kind (mesh/texture/material/...),
sha256 (full), size, import settings}. Scene documents reference assets
by ID only. Moving a file updates the manifest path; scene documents do
not change. On load, every referenced asset is resolved through the
manifest and its file checksum is verified (size + SHA-256) before use.

### Versioning and migration

- `schema_version` is an integer; the loader accepts versions
  `<= kCurrentSchemaVersion` and runs registered migration steps
  (`migrate_vN_to_vN+1`) in order. A document with a newer version is
  rejected with `ParseError` naming both versions — never partially
  loaded.
- Migrations are pure document transforms, unit-tested with fixture
  documents of each historical version.
- The project manifest carries its own `schema_version` with the same
  policy.

### Atomic save and crash recovery

- Saves use `fs::write_text_file_atomic` (write sibling `.tmp`, fsync
  file, rename over target, fsync parent directory). A crash leaves
  either the old or the new complete document, never a torn one.
- A `.tmp` sibling found at load time is reported as an interrupted
  save; the loader ignores it (the renamed target is authoritative) and
  the editor offers cleanup. It is never auto-adopted.
- Save writes the manifest first, then scene documents, so a crash
  mid-save cannot leave a scene referencing unrecorded assets.

### Error policy (no silent substitution)

- Corrupt JSON, wrong `format`, duplicate IDs, dangling parent
  references, parent cycles, and non-finite transform values are load
  errors (`ParseError`/`InvalidArgument`) naming the object/field.
- A referenced asset missing from the manifest, missing on disk, or
  failing checksum verification is a `NotFound`/`ChecksumMismatch`
  error naming the asset ID and expected path. The loader never
  substitutes a placeholder asset silently; the editor UI (M3-010)
  decides how to present the failure.
- Load is all-or-nothing: on any error the target document is left
  untouched.

## Consequences

- M3-009 implements exactly this format in `weftforge_editor_core`;
  round-trip, corruption, missing-asset, and migration tests are part
  of this phase's editor-core test suite.
- Binary cooked resources (vertex/index buffers, compressed textures)
  belong to the asset pipeline (M3-010 and later); the manifest's
  `cooked` entries will reference them by the same asset IDs.
- Runtime world saves (M4) remain ADR-0006 territory; when M4 lands, a
  cooking step converts documents to runtime format — documents are
  never loaded by shipping games directly.
