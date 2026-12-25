# ADR-0007: Editor Architecture and Engine Boundaries

Status: ACCEPTED (M3, WF-M3-001)
Date: 2026-12-08

## Context

M3 builds the native editor. GPT verdict #3 sets hard constraints: the
editor must never become a runtime dependency, must never manage Vulkan
internals, must operate scenes and assets only through an Engine Public
API, and game artifacts must contain no editor code. This ADR fixes the
module boundaries, the public API surface, and the build isolation that
enforce those constraints mechanically rather than by convention.

## Decision

### Layering

```text
weftforge_editor (application, M3-005+)
  panels, viewport widget, gizmos, menus, shortcuts
        |  calls only
        v
weftforge_editor_core (document library, this phase)
  EditorDocument, command stack, scene serialization, asset manifest
        |  calls only
        v
Engine Public API (existing runtime libraries)
  scene (wf::Scene, wf::Camera), assets (glTF/image loaders),
  render (wf::Renderer), rhi (wf::rhi::Device), core (fs, log, math)
        |
        v
Vulkan backend (internal to weftforge_graphics)
```

Dependency direction is strictly downward and enforced by the CMake link
graph:

- `weftforge_editor_core` links `weftforge_graphics` (for `wf::Scene`
  conversion) and `weftforge_core`. Nothing in core/graphics links back.
- The runtime libraries (`weftforge_core`, `weftforge_graphics`) contain
  no editor types, headers, or symbols. A game build links only those
  libraries; the editor libraries are simply absent from its link line.
- The editor application links editor_core + graphics + UI (ADR-0008).

### Public API surface the editor may use

- Scene: `wf::Scene` construction and inspection, `wf::Camera`.
- Assets: `wf::assets` glTF/image loading entry points (returning runtime
  objects; the editor wraps them with asset identity, ADR-0009).
- Rendering: `wf::Renderer` and `wf::rhi::Device` handles. The editor
  creates RHI resources only through `rhi::Device` methods; Vulkan types
  remain confined to `src/rhi/vulkan_backend.cpp` (ADR-0002).
- Core: filesystem, logging, math, time, result types.

The editor must not reach into `VulkanDevice` internals, swapchain
entries, or descriptor pools; those types are not declared in any public
header.

### Document vs runtime separation

The editor's source of truth is `EditorDocument` (editor_core): stable
128-bit object IDs, hierarchy, transforms, component parameters, asset
references by asset ID (ADR-0009). The runtime `wf::Scene` is a derived
projection built from the document for viewport rendering and play
preview. Conversion is one-way (document -> runtime); runtime objects
(GPU buffers, descriptor sets) never flow back into the document, and
scene files serialize document data only — never RHI/Vulkan handles.

Editor-only state (selection, panel layout, camera bookmarks, undo
history) lives in editor_core/editor application objects and is excluded
from scene serialization by construction: the serializer reads only
`EditorDocument` scene fields.

### Editing model

All document mutations go through the command stack
(create/delete/rename/reparent/set_transform/set_component, with
transaction grouping). Undo/redo replays inverse commands against the
document. This gives M3-007/008/011 a single mutation path and keeps
save/undo consistency testable without any UI.

### Build isolation for game artifacts

- Editor code lives in `weftforge_editor_core` (and later
  `weftforge_editor`); game targets never link it.
- `tools/content_audit.py` continues to scan shipped artifacts for
  development content; M3-012 extends the audit to assert the absence of
  editor library symbols in game builds.
- The editor binary is a separate CMake target; there is no
  "editor mode" flag inside the runtime.

### Scale requirement (verdict #3 long-term rule)

Document objects, assets, and GPU resources carry stable identity and
lifecycle statistics from M3 onward: object IDs are never reused
(ADR-0009), asset identity is content-addressed in the manifest, and GPU
memory is accounted by the WF-M3-003 suballocator statistics API.

## Consequences

- Viewport rendering (M3-006) rebuilds or incrementally updates the
  runtime scene from the document; it never edits runtime objects
  directly.
- Persistence (ADR-0009) serializes the document, so save/reopen tests
  (M3-009) exercise editor_core without a window.
- Any future runtime feature needed by the editor must first appear as a
  public runtime API; editor-only shortcuts into backend internals are
  rejected in review.
