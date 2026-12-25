# ADR-0008: Native Editor UI Framework

Status: ACCEPTED (M3, WF-M3-001) — Dear ImGui adopted
Date: 2026-12-08

## Context

The M3 editor needs a native UI: dockable panels, hierarchy tree,
inspector fields, asset grid, gizmo overlays. Verdict #3 forbids
WebView/HTML as the editor core and requires a researched choice covering
license, rendering integration, DPI, input, layout, accessibility, and
maintenance cost. The verification environment is headless (no display,
lavapipe software Vulkan), so the UI must be testable without a window:
logic produces draw data that tests can inspect, and rendering goes
through the engine RHI so offscreen readback can assert pixels.

## Options considered

### A. Dear ImGui (immediate mode, MIT)

- License: MIT; vendoring official release sources is permitted with the
  license notice retained.
- Rendering integration: ImGui emits indexed triangle draw lists with a
  font atlas texture. Rendering them needs one small RHI pipeline
  (vertex color + texture, alpha blend, scissor) — fully inside our RHI,
  no platform window dependency. The official Vulkan backend is not used;
  we write our own thin RHI renderer so no Vulkan types leak upward.
- Input: consumes mouse/keyboard state we feed from `wf::InputState`;
  works identically with the headless injected-event path used by tests.
- Layout: immediate-mode layout plus docking (in the docking branch);
  the core release provides windows, trees, tables, drag-drop, and
  multi-viewport hooks. We adopt the core release now; docking is
  available in the same library family if M3-005 needs it.
- DPI: font scaling and style scaling are explicit API calls
  (`io.FontGlobalScale`, `style.ScaleAllSizes`), driven by our window
  DPI reporting.
- Accessibility: keyboard navigation is built in (`ImGuiConfigFlags_
  NavEnableKeyboard`); screen-reader support is limited (no native
  accessibility tree). Recorded as a known limitation; the editor core
  logic is UI-independent so an accessible front-end remains possible.
- Maintenance: single-author, very widely deployed in game tooling;
  amalgamated core is ~9 files. Update cost is a re-vendor + re-test.
- Headless testing: `ImGui::NewFrame`/`Render` produce `ImDrawData`
  without any GPU; tests can assert vertex/command counts and, once the
  RHI renderer lands (M3-005/006), offscreen pixels.

### B. Custom immediate-mode UI (in-house)

- Full control, zero dependency, perfect RHI fit.
- Cost: text editing, tree views, tables, docking, drag-drop, IME,
  clipboard, and keyboard navigation are each substantial; realistically
  several thousand lines before parity with option A, with ongoing
  maintenance. M3's acceptance gates are about editor capability, not UI
  framework research; spending the milestone on widgets risks the
  viewport/persistence/undo gates.

### C. Qt 6 (retained mode)

- Mature widgets and accessibility, but LGPL-3.0/commercial dual
  licensing complicates static linking into a proprietary editor binary,
  the runtime footprint is large, and its rendering does not go through
  our RHI (viewport integration would need texture sharing hacks).
  Rejected on license + integration grounds.

## Decision

Adopt **Dear ImGui 1.91.9b** (official GitHub release tag `v1.91.9b`,
tarball SHA-256
`8e1bbc76c71d74fef2fb85db7e7ca8eba13d6a86623c54992b60162db554ffdb`),
vendored at `third_party/imgui/` (core sources only, no backends),
compiled as `weftforge_imgui` with third-party warning suppression, and
used only through an editor-side adapter (`wf::editor::UiContext` in
M3-005) that feeds `wf::InputState` in and renders `ImDrawData` through
the RHI. Per-file SHA-256 values are recorded in
`docs/DEPENDENCIES.md`.

Editor logic (document, commands, serialization) never includes ImGui
headers; only the editor application and its UI adapter do. This keeps
the accessibility limitation contained and the document core testable
without any UI.

## Consequences

- M3-005 builds the editor frame on ImGui windows/panels; M3-006 renders
  the scene viewport as an RHI image displayed inside an ImGui window.
- Known limitation: no native screen-reader tree. Mitigation: full
  keyboard navigation enabled; document core remains UI-independent.
- Font: ImGui's embedded default font is used initially (no external
  font assets to license). CJK font loading is deferred until the editor
  UI text needs it; MiSans is the project-standard candidate (license
  already reviewed for game use) and will be recorded in the ledger when
  adopted.
