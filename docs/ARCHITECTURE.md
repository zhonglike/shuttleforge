# WEFTFORGE Architecture

Status: M0 foundation (living document; update at every milestone).

WEFTFORGE is an independent native game engine. It is not a fork, upgrade or
repackaging of any other project, and HTML/H5/WebView are never the game
runtime core. The engine provides general infrastructure; game genres are
supported through templates, modules, plugins and gameplay frameworks.

## Layer model

Dependencies flow strictly downward. A lower layer never depends on a
higher layer.

```text
┌──────────────────────────────────────────────────────────────┐
│ Game projects & templates (RPG / FPS / survival / ...)       │
├──────────────────────────────────────────────────────────────┤
│ Gameplay frameworks & genre modules                          │
├──────────────────────────────────────────────────────────────┤
│ World runtime: streaming, time, physics, environment, AI     │
├──────────────────────────────────────────────────────────────┤
│ Scene runtime: entities, transforms, animation, audio        │
├──────────────────────────────────────────────────────────────┤
│ Graphics: RHI abstraction -> Vulkan (D3D12/Metal reserved)    │
├──────────────────────────────────────────────────────────────┤
│ Core foundation: platform, log, time, fs, config, events,    │
│ tasks, resources, serialization, modules, lifecycle          │
├──────────────────────────────────────────────────────────────┤
│ Platform abstraction: Ubuntu > Windows > macOS               │
└──────────────────────────────────────────────────────────────┘

Editor (separate native binary) links core+scene+world for authoring.
Editor code is never linked into a shipping game build.
```

## Core foundation (M0, implemented)

| Module | Responsibility | Key guarantee |
|---|---|---|
| `core/result` | Explicit `Result<T>`/`Status` errors | No silent failure across module boundaries |
| `core/platform` | OS/arch/compiler/CPU detection | All platform branching enters here |
| `core/log` | Timestamped leveled logging, console+file sinks | Auditable run records, thread-safe |
| `core/time` | Real/game/simulation clocks, civil date conversion | Default game rate 12x (5 min = 1 game hour), configurable |
| `core/filesystem` | File IO with atomic writes | Crash cannot leave torn files |
| `core/config` | `key = value` config with typed getters | Malformed values never silently become defaults |
| `core/event_bus` | Named events, exception-isolated handlers | Faulty handler cannot break delivery |
| `core/task_scheduler` | Thread pool with bounded waits | Every wait has a timeout; no silent hangs |
| `core/resource_handle` | Generational handles | Stale handles can never alias new resources |
| `core/serialization` | LE binary format + CRC-32 | Corruption/truncation detected, never misread |
| `core/memory` | Allocation accounting | Leaks and budgets are measurable |
| `core/module_registry` | Dependency-ordered init with rollback | Never half-initialized |
| `core/lifecycle` | Application init/tick/shutdown | Deterministic startup and clean exit |

## Planned layers (not yet implemented)

- **M1 Native Kernel**: hardened memory allocators, job system scaling,
  crash diagnostics, plugin permission foundation.
- **M2 Native Graphics**: Vulkan RHI, swapchain, render loop, PBR, shadows.
  Requires Vulkan device evidence; headless software rendering (lavapipe)
  counts as functional evidence only, never as GPU performance evidence.
- **M3 Native Editor**: viewport, hierarchy, inspector, asset browser.
- **M4 World Runtime**: WEFT WORLD TIME full multi-clock system, 500 m
  chunk streaming (straight-line distance, `ceil(dist/500)`, load/unload
  hysteresis, multiple load centers), WEFT FAR HORIZON LOD/HLOD.
- **M5 Physics**: rigid bodies, WEFT BODY physical humanoid
  (Animation/Physics/Hybrid), physical materials.
- **M6 Environment**: WEFT WATER, WEFT FOREST, WEFT ROAD, weather, wind
  field, ground response.
- **M7 Advanced World**: WEFT COSMOS astronomy, WEFT CAMERA + filters,
  ecology, vehicles, weathering.
- **M8 AI & Creator Tools**: WEFT INTELLIGENCE, MODEL FORGE, AUDIO LAB (separate, not included),
  UI aesthetic review.
- **M9 Advanced Systems**: networking, large-world simulation, ray/path
  tracing research, advanced profiling.

## World streaming distance rule (normative)

Near-field range is measured in chunk-distance units by straight-line
distance, never as a square ring:

```text
chunk_distance = ceil(euclidean_distance / 500 m)
```

Load radius and unload radius are separate (hysteresis). Supported
configuration: minimum 3, default range 3–32, above 32 allowed subject to
hardware/resource budgets. Multiple load centers (player, vehicle, drone,
remote camera, co-op teammates) are first-class.

## Cross-cutting rules

1. Every feature has verifiable input, output and tests; only tested
   features may be marked VERIFIED.
2. Third-party dependencies sit behind adapter layers and are recorded in
   `docs/DEPENDENCIES.md` with version, SHA-256 and license.
3. Editor builds and game builds are different build configurations;
   shipping builds pass `tools/content_audit.py`.
4. Development directives, prompts and internal tooling content never ship
   inside a game. Games provide a standard ESC menu per genre.
5. Performance claims require measurements on stated hardware; unmeasured
   areas are reported as unmeasured.
